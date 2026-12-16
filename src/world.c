#include <string.h>
#include "world.h"
#include "gen_data.h"
#include "edits.h"

world_t        g_world;

enum { TREE_OAK, TREE_BIRCH, TREE_CHERRY, TREE_RED_CAP, TREE_BROWN_CAP, TREE_ICE,
       TREE_CRIMSON, TREE_WARPED, TREE_PALM, TREE_CRYSTAL, TREE_ANCIENT, TREE_ARCH,
       TREE_PILLAR, TREE_CLOUD };

// Salts so different features don't correlate.
#define SALT_NETHER 0x90153D24u
#define SALT_EDGE   0x1F3D5B79u
#define SALT_SPINE  0x2C4E6A8Cu
#define SALT_JAG    0x3B5D7F91u
#define SALT_ORE    0x4A6C8EA0u
#define SALT_DECOR  0x5B7D9FB1u
#define SALT_TREE   0x6C8EA0C2u
#define SALT_LEAF   0x7D9FB1D3u
#define SALT_DRIP   0x8EA0C2E4u

// ---------------- hashing & noise (integer only) ----------------
static inline uint32_t mix32(uint32_t h) {
    h ^= h >> 16; h *= 0x7FEB352Du;
    h ^= h >> 15; h *= 0x846CA68Bu;
    h ^= h >> 16;
    return h;
}
static inline uint32_t hash2(uint32_t s, int32_t x, int32_t z) {
    return mix32(s ^ mix32((uint32_t)x * 0x9E3779B1u ^ mix32((uint32_t)z + 0x632BE5ABu)));
}
static inline uint32_t hash3(uint32_t s, int32_t x, int32_t y, int32_t z) {
    return mix32(hash2(s, x, z) ^ ((uint32_t)y * 0x85EBCA77u));
}

// 2D value noise, result 0..255. Cell size = 1 << shift.
static int vnoise(uint32_t s, int32_t x, int32_t z, int shift) {
    int32_t gx = x >> shift, gz = z >> shift;           // arithmetic shift == floor
    int32_t mask = (1 << shift) - 1;
    int tx = (int)(((x & mask) << 8) >> shift);         // 0..255
    int tz = (int)(((z & mask) << 8) >> shift);
    tx = (tx * tx * (768 - 2 * tx)) >> 16;              // smoothstep
    tz = (tz * tz * (768 - 2 * tz)) >> 16;
    int v00 = (int)(hash2(s, gx,     gz)     & 255);
    int v10 = (int)(hash2(s, gx + 1, gz)     & 255);
    int v01 = (int)(hash2(s, gx,     gz + 1) & 255);
    int v11 = (int)(hash2(s, gx + 1, gz + 1) & 255);
    int a = v00 + (((v10 - v00) * tx) >> 8);
    int b = v01 + (((v11 - v01) * tx) >> 8);
    return a + (((b - a) * tz) >> 8);
}

static inline int iabs(int v) { return v < 0 ? -v : v; }
static inline int sq(int v) { return v * v; }
static inline int max(int a, int b) { return a > b ? a : b; }
static inline int min(int a, int b) { return a < b ? a : b; }

// ---------------- columns ----------------
enum { OVERWORLD, CRIMSON, WARPED, SOUL };
typedef struct {
    int16_t top, bot;
    uint8_t biome, edge, surface, cave, base, water;
} column_t;

// Three independent 6-bit value fields (x and z displacement and relief).
// Interpolate them in parallel: each lane has room for the 8x weighted sum.
#define LANES 0x03f0fc3fu
static uint32_t lattice(uint32_t s, int x, int z) {
    return mix32(s ^ (uint32_t)x * 0x9E3779B1u ^ (uint32_t)z * 0x85EBCA77u) & LANES;
}
static uint32_t blend(uint32_t a, uint32_t b, int t) {
    return ((a * (8 - t) + b * t) >> 3) & LANES;
}
static uint32_t field(uint32_t s, int x, int z) {
    int u = x >> 3, v = z >> 3;
    uint32_t a = blend(lattice(s,u,v), lattice(s,u+1,v), x & 7);
    uint32_t b = blend(lattice(s,u,v+1), lattice(s,u+1,v+1), x & 7);
    return blend(a, b, z & 7);
}

static int warp(int t) { return ((t & 63) * 5 >> 6) - 2; }

// Sample a signed coastline and an independent Q3 height field every four
// blocks. A chunk shares 25 knots; a point recomputes just its four corners.
typedef struct { int16_t coast, height; } knot_t;
static knot_t knot(const island_t *a, int x, int z) {
    int dx = x - a->x, dz = z - a->z;
    uint32_t f = field(g_world.seed + SALT_EDGE, x, z);
    uint32_t slow = field(g_world.seed + SALT_SPINE, x >> 1, z >> 1);
    int u = dx + warp(f) + warp(slow);
    int v = dz + warp(f >> 10) + warp(slow >> 10);
    int q = 512, second = 512, peak = 0;
    for (int j = 0; j < a->lobe_count; ++j) {
        const lobe_t *l = &a->lobes[j];
        int d = ((sq(u - l->dx) + sq(v - l->dz)) * l->inv_r2) >> 11;
        if (d < q) { second = q; q = d; }
        else if (d < second) second = d;
        if (j && d < 192)
            peak = max(peak, (192 - d) * (4 + (j & 3)));
    }
    // Polynomial smooth minimum rounds the saddle between the two nearest
    // lobes. Limit erosion near the centre so narrow islands keep a landing.
    int coast = q - (sq(max(0, 256 + q - second)) >> 10) + (int)(f >> 20) - 32;
    if (max(iabs(dx), iabs(dz)) <= 7) coast = min(coast, 144);
    // Skew the broad relief across the grid axes and fade into a small
    // landing. Keep non-cliff knots within two blocks of one another.
    int relief = field(g_world.seed, (2*x + z) >> 2, (2*z - x) >> 2) >> 20;
    int height = 16 + (relief >> 1);
    int dist = max(iabs(dx), iabs(dz));
    int fade = min(16, max(0, 2 * (dist - 5)));
    height = 32 + (((height - 32) * fade) >> 4);
    if (a->shape == PLATEAU)
        height = sq(dx - a->r / 2) + sq(dz) < sq(a->r / 4 + 9) ? 32 : max(32, height);
    if (a->shape == MESA && peak > 340) height = 128 + (peak / 300) * 32;
    if (a->shape == SPIRES) height += peak >> 2;
    if (dist <= 5) height = ISLAND_LANDING_RISE * 8;
    return (knot_t){coast, height};
}

// Keep the factor of eight until after both axes have been interpolated.
static int lerp8(int a, int b, int t) { return a * (8 - t) + b * t; }

static bool interpolate(const island_t *a, int x, int z, const knot_t *p,
                        int stride, column_t *c) {
    int dx = x - a->x, dz = z - a->z;
    if (max(iabs(dx), iabs(dz)) > a->reach) return false;
    const knot_t *b = p + stride;
    int u = (x & 3) * 2, v = (z & 3) * 2;
    int q = lerp8(lerp8(p[0].coast, p[1].coast, u), lerp8(b[0].coast, b[1].coast, u), v) >> 6;
    c->water = 0;
    if (a->shape == PLATEAU) {
        // Reserve a solid shore around the entire noisy footprint of the lake.
        int r = a->r / 4;
        int d = sq(dx - a->r / 2) + sq(dz);
        if (d <= sq(r + 3)) {
            q = min(q, 160);
            // Skew the basin and displace its banks independently of the coast.
            int u = dx - a->r / 2;
            d += (u * dz >> 1) + (int)(field(g_world.seed, x, z) & 63) / 3 - 10;
            if (d < sq(r)) c->water = 1 + (d < sq(r - 1)) + (d < sq(r - 3));
        }
    }
    if (q >= 256) return false;
    // Share each height knot between two samples. Each row and column is
    // monotone between knots, so even a local extremum has a level neighbour.
    static const uint8_t weight[] = {0, 3, 5, 8};
    u = weight[x & 3]; v = weight[z & 3];
    int h = lerp8(lerp8(p[0].height, p[1].height, u), lerp8(b[0].height, b[1].height, u), v);
    c->edge = max(0, q);
    c->biome = a->biome;
    c->base = a->top;
    c->top = a->top + (c->water ? 4 : (h + 256) >> 9);
    return true;
}

static bool surface_at(const island_t *a, int x, int z, column_t *c) {
    int u = x & ~3, v = z & ~3;
    knot_t p[] = {knot(a,u,v), knot(a,u+4,v), knot(a,u,v+4), knot(a,u+4,v+4)};
    return interpolate(a, x, z, p, 2, c);
}

static void finish_column(int i, int x, int z, column_t *c) {
    const island_t *a = &g_world.islands[i];
    uint32_t seed = g_world.seed;
    c->surface = OVERWORLD;
    if (g_world.phase[i] == 1) {
        int region = vnoise(seed + SALT_NETHER, x, z, 3);
        c->surface = region < 72 ? SOUL : region < 156 ? CRIMSON : WARPED;
    }
    int depth = 2 + (((256 - c->edge) * a->depth) >> 8)
                  + (hash2(seed + SALT_JAG, x, z) & 3);
    int dx = x - a->x - a->peak_x, dz = z - a->z - a->peak_z;
    c->cave = 0;
    if (c->surface == OVERWORLD && !c->water && iabs(dx) <= 12 && iabs(dz) <= 10) {
        // Two intersecting ellipsoids with a bent axis and a slowly varying
        // floor. Pack their union into one vertical interval per column.
        uint32_t f = field(seed + SALT_DRIP, x, z);
        int u = dx + warp(f), v = dz + warp(f >> 10);
        if (a->biome & 1) { int t = u; u = v; v = t; }
        int d = min(sq(u) + 2*sq(v), sq(u - 5) + 3*sq(v + 2) + 12);
        int radius = (d < 48) + (d < 37) + (d < 23) + (d < 9);
        int offset = f >> 24;
        if (d < 58) {
            depth = max(depth, 12 + radius);
            int geode = ((seed ^ a->biome) & 3) == 0 && c->edge < 130;
            c->cave = radius | (offset << 3) | (geode << 5);
        }
    }
    if (c->surface != OVERWORLD && vnoise(seed + SALT_DRIP, x, z, 2) > 190)
        depth += 3;
    c->bot = a->top - depth;
    if (iabs(x - a->x) <= 1 && iabs(z - a->z) <= 1) c->edge = 255;
}

// ---------------- island layout ----------------
static uint32_t next_random(uint32_t *rng) {
    return *rng = mix32(*rng + 0x9E3779B9u);
}

static void add_lobe(island_t *a, int dx, int dz, int r) {
    lobe_t *l = &a->lobes[a->lobe_count++];
    l->dx = dx;
    l->dz = dz;
    l->radius = r;
    l->inv_r2 = ((1 << 19) + r*r - 1) / (r*r);
    a->reach = max(a->reach, max(iabs(dx), iabs(dz)) + r + 6);
}

static const int8_t dir[16][2] = {
    {16,0},{15,6},{11,11},{6,15},{0,16},{-6,15},{-11,11},{-15,6},
    {-16,0},{-15,-6},{-11,-11},{-6,-15},{0,-16},{6,-15},{11,-11},{15,-6}
};

static void satellite(island_t *a, uint32_t seed, int x, int z, int r) {
    uint32_t f = field(seed, x >> 1, z >> 1);
    x += warp(f);
    z += warp(f >> 10);
    // Keep a neck even where displacement pushes adjacent discs apart.
    int j = a->lobe_count, parent = 0;
    if (a->shape == RIDGE || a->shape == CRESCENT) {
        int arm = a->shape == RIDGE ? 2 : 3;
        if ((j - 1) % arm) parent = j - 1;
    }
    const lobe_t *prev = &a->lobes[parent];
    while (sq(x - prev->dx) + sq(z - prev->dz) > sq(r + prev->radius - 4)) {
        x += (x < prev->dx) - (x > prev->dx);
        z += (z < prev->dz) - (z > prev->dz);
    }
    add_lobe(a, x, z, r);
}

static void shape(island_t *a, int size, uint32_t *rng, bool fallback) {
    uint32_t seed = next_random(rng) + SALT_SPINE;
    int d = next_random(rng) & 15;
    int r = size;
    if (a->shape == RIDGE || a->shape == CRESCENT) r = max(ISLAND_R_MIN, size / 2);
    if (fallback) r = 20;
    if (a->biome == BIOME_WORLD_TREE && !fallback) r = 18;
    a->r = r;
    a->reach = a->lobe_count = 0;
    add_lobe(a, 0, 0, r);
    if (fallback) {
        add_lobe(a, -13, 0, 15);
        add_lobe(a, 13, 0, 15);
        a->reach = 32;
    } else if (a->biome == BIOME_WORLD_TREE) {
        satellite(a, seed, 9, 8, 13);
        satellite(a, seed, 8, -11, 14);
    } else if (a->shape == RIDGE) {
        // Walk both ways along a bending spine, tapering at the ends.
        int bend = (int)(next_random(rng) % 3) - 1;
        for (int side = -1; side <= 1; side += 2) {
            int x = 0, z = 0;
            for (int k = 0; k < 2; ++k) {
                int angle = (d + side * bend * k) & 15;
                x += side * dir[angle][0] * r * 5 / 64;
                z += side * dir[angle][1] * r * 5 / 64;
                satellite(a, seed, x, z, r - k * (r / 5));
            }
        }
    } else if (a->shape == CRESCENT) {
        // The landing is on the back of a horseshoe surrounding open sky.
        for (int side = -1; side <= 1; side += 2) {
            for (int k = 1; k <= 3; ++k) {
                int angle = (d + side * k * 2) & 15;
                int x = (dir[angle][0] - dir[d][0]) * r / 8;
                int z = (dir[angle][1] - dir[d][1]) * r / 8;
                satellite(a, seed, x, z, r);
            }
        }
    } else {
        int n = a->shape == SPIRES ? 5 : 2 + (int)(seed % 3);
        int stride = a->shape == SPIRES ? 3 : 3 + ((seed >> 5) & 3);
        for (int k = 0; k < n; ++k) {
            int offset = (r * (12 + next_random(rng) % 10)) >> 4;
            int radius = (r * (9 + next_random(rng) % 5)) >> 4;
            satellite(a, seed, dir[d][0] * offset / 16, dir[d][1] * offset / 16, radius);
            d = (d + stride) & 15;
        }
    }
    a->depth = 6 + r / 4;
    if (!fallback && a->biome != BIOME_WORLD_TREE && (a->shape == RIDGE || a->shape == CRESCENT)) {
        int other = a->shape == RIDGE ? 3 : 4;
        int west = a->lobes[1].dx < a->lobes[other].dx ? 1 : other;
        a->peak_x = a->lobes[west].dx;
        a->peak_z = a->lobes[west].dz;
    } else {
        a->peak_x = -r / 2;
        a->peak_z = 0;
    }
}

// Walk inward from outside so a satellite beyond a notch still counts.
static int facing_edge(const island_t *a, int dx, int dz, column_t *c) {
    int k = a->reach;
    while (!surface_at(a, a->x + dx*k, a->z + dz*k, c)) --k;
    return k;
}

static bool crosses(const island_t *a, const island_t *b, const island_t *other) {
    return other->x + other->reach >= min(a->x, b->x) &&
           other->x - other->reach <= max(a->x, b->x) &&
           other->z + other->reach >= min(a->z, b->z) &&
           other->z - other->reach <= max(a->z, b->z);
}

static bool place(int i, uint32_t *rng) {
    static const int8_t dirs[4][2] = {{1,0},{0,1},{-1,0},{0,-1}};
    island_t *a = &g_world.islands[i];
    a->parent = next_random(rng) % i;
    const island_t *p = &g_world.islands[a->parent];
    int d = next_random(rng) & 3;
    int dx = dirs[d][0], dz = dirs[d][1];
    int distance = p->reach + a->reach + 10 + next_random(rng) % 20;
    a->x = p->x + dx * distance;
    a->z = p->z + dz * distance;
    if (max(iabs(a->x), iabs(a->z)) + a->reach > WORLD_LIMIT) return false;
    for (int j = 0; j < i; ++j) {
        const island_t *b = &g_world.islands[j];
        if (max(iabs(a->x - b->x), iabs(a->z - b->z)) < a->reach + b->reach + 9)
            return false;
        // Reserve both the proposed corridor and all previously accepted ones.
        if (b != p && crosses(p, a, b)) return false;
        if (j && crosses(b, &g_world.islands[b->parent], a)) return false;
    }
    a->top = p->top + 16 * ((int)(next_random(rng) % 3) - 1);
    if (a->top < ISLAND_Y_MIN || a->top > ISLAND_Y_MAX) a->top = 128;
    column_t from, to;
    int gap = distance - facing_edge(p, dx, dz, &from) - facing_edge(a, -dx, -dz, &to) - 1;
    // Count empty columns. The edge block centres are one block farther apart.
    return gap >= 8 && gap <= 51 && iabs(from.top - to.top) <= 16;
}

static void init_layout(uint32_t seed, bool fallback) {
    _Static_assert(ISLAND_COUNT == MC_BIOME_COUNT, "one island per biome");
    memset(&g_world, 0, sizeof g_world);
    g_world.seed = seed;
    uint32_t rng = seed;
    uint8_t biomes[ISLAND_COUNT];
    for (int i = 0; i < ISLAND_COUNT; ++i) biomes[i] = i;
    biomes[0] = BIOME_FOREST;
    biomes[BIOME_FOREST] = BIOME_SKY_MEADOW;
    for (int i = ISLAND_COUNT - 1; i > 1; --i) {
        int j = 1 + next_random(&rng) % i;
        uint8_t tmp = biomes[i]; biomes[i] = biomes[j]; biomes[j] = tmp;
    }
    for (int i = 0; i < ISLAND_COUNT; ++i) {
        island_t *a = &g_world.islands[i];
        a->biome = biomes[i];
        a->top = 128;
        a->shape = next_random(&rng) & 1 ? RIDGE : CRESCENT;
        if (!i || a->biome == BIOME_SKY_RUINS || a->biome == BIOME_WORLD_TREE) a->shape = RIDGE;
        if (a->biome == BIOME_ICE_SPIKES) a->shape = SPIRES;
        if (a->biome == BIOME_BADLANDS || a->biome == BIOME_EMBER_ISLE) a->shape = MESA;
        if (a->biome == BIOME_LUSH_CAVES || a->biome == BIOME_SKY_MEADOW) a->shape = PLATEAU;
        int size = 16 + next_random(&rng) % 10;
        if (next_random(&rng) % 4 == 0) size = ISLAND_R_MAX - next_random(&rng) % 7;
        if (a->shape == PLATEAU) size = max(size, 21);
        shape(a, i ? size : 28, &rng, fallback);
        if (!i) continue;
        if (fallback) {
            // The fallback discs reach 14..32 blocks along either axis.
            // A 74-block grid leaves 9..45 empty columns even at the extremes.
            a->x = (i % 4) * 74;
            a->z = (i / 4) * 74;
            a->parent = i % 4 ? i - 1 : i - 4;
        } else {
            int tries = 0;
            while (!place(i, &rng)) {
                // Reorient asymmetric islands if their long side faces away
                // from all available corridors.
                if ((tries & 31) == 31) shape(a, size, &rng, false);
                if (++tries == 512) {
                    init_layout(seed, true);
                    return;
                }
            }
        }
    }
    g_world.island_count = ISLAND_COUNT;
    g_world.spawn_y = g_world.islands[0].top + ISLAND_LANDING_RISE + 1;
}

void world_init(uint32_t seed) { init_layout(seed, false); }
#ifdef PLATFORM_PC
void world_init_fallback(uint32_t seed) { init_layout(seed, true); }
#endif

static uint16_t terrain_block(int x, int y, int z, const column_t *c) {
    int top = c->top, bot = c->bot, biome = c->biome;
    int k = top - y;
    const uint32_t seed = g_world.seed;
    if (c->surface != OVERWORLD) {
        if (!k) {
            if (c->surface == CRIMSON) return B_CRIMSON_NYLIUM;
            if (c->surface == WARPED) return B_WARPED_NYLIUM;
            return hash2(seed + SALT_DECOR, x, z) & 1 ? B_SOUL_SAND : B_SOUL_SOIL;
        }
        if (c->surface == SOUL && k < 3) return B_SOUL_SOIL;
        uint32_t h = hash3(seed + SALT_ORE, x, y, z) % 1000;
        if (y == bot && h < 110) return B_GLOWSTONE;
        if (y - bot < 3) return h < 420 ? B_BASALT : B_BLACKSTONE;
        if (h < 38) return B_NETHER_QUARTZ_ORE;
        if (h < 53) return B_NETHER_GOLD_ORE;
        return B_NETHERRACK;
    }
    if (c->cave && k >= 4 && y > bot + 1) {
        int radius = c->cave & 7;
        int dy = iabs(y - (c->base - 7 + ((c->cave >> 3) & 3)));
        if (dy < radius) return B_AIR;
        if (c->cave & 32) {
            if (dy == radius) return B_AMETHYST;
            if (dy == radius + 1) return B_CALCITE;
        }
    }
    if (c->water) return k < c->water ? B_WATER : k <= 3 ? B_CLAY : B_STONE;
    if (biome == BIOME_BADLANDS) {
        static const uint16_t strata[] = {
            B_TERRACOTTA, B_TERRACOTTA, B_ORANGE_TERRACOTTA, B_ORANGE_TERRACOTTA,
            B_RED_TERRACOTTA, B_TERRACOTTA, B_WHITE_TERRACOTTA, B_TERRACOTTA,
            B_ORANGE_TERRACOTTA, B_ORANGE_TERRACOTTA, B_YELLOW_TERRACOTTA, B_TERRACOTTA
        };
        return k ? strata[y % 12] : B_RED_SAND;
    }
    if (biome == BIOME_CLOUD_SEA && k < 5) return k ? B_WHITE_WOOL : B_SNOW_BLOCK;
    if (biome == BIOME_EMBER_ISLE && k < 5) {
        if (!k && c->edge > 112 && c->edge < 140) return B_MAGMA_BLOCK;
        return c->edge < 96 ? B_BLACKSTONE : B_BASALT;
    }
    if (biome == BIOME_SKY_MEADOW && c->edge > 174 && c->edge != 255 && k < 4)
        return k < 2 ? B_SAND : B_SANDSTONE;
    if (!k) {
        switch (biome) {
        case BIOME_MUSHROOM_FIELDS: return B_MYCELIUM;
        case BIOME_SKY_RUINS: case BIOME_LUSH_CAVES: return B_MOSS_BLOCK;
        case BIOME_ICE_SPIKES: return B_SNOW_BLOCK;
        case BIOME_WORLD_TREE: return c->edge < 96 ? B_PODZOL : B_GRASS;
        default: return B_GRASS;
        }
    }
    if (biome == BIOME_ICE_SPIKES && k <= 4) return B_PACKED_ICE;
    if (biome == BIOME_SUNLIT_HIGHLANDS && k <= 5) return k == 4 ? B_QUARTZ_BLOCK : B_CALCITE;
    if (k <= 3) return B_DIRT;
    uint32_t h = hash3(seed + SALT_ORE, x, y, z) % 1000;
    if (h < 14) return B_COAL_ORE;
    if (h < 23) return B_IRON_ORE;
    if (h < 30) return B_COPPER_ORE;
    if (h < 33 && k > 10) return B_GOLD_ORE;
    if (h < 35 && k > 16) return B_DIAMOND_ORE;
    if (h < 90) return B_ANDESITE;
    if (h < 110 && y - bot < 3) return B_GRAVEL;
    return B_STONE;
}

// Single-block ground cover.
static uint16_t decor_block(int32_t x, int32_t z, const column_t *c) {
    if (c->edge > 235 || c->water) return B_AIR;
    uint32_t h = hash2(g_world.seed + SALT_DECOR, x, z);
    uint32_t r = h % 1000;
    if (c->surface != OVERWORLD) {
        if (r >= 155 || c->surface == SOUL) return B_AIR;
        if (c->surface == CRIMSON) return r < 38 ? B_CRIMSON_FUNGUS : B_CRIMSON_ROOTS;
        return r < 38 ? B_WARPED_FUNGUS : B_WARPED_ROOTS;
    }
    switch (c->biome) {
    case BIOME_SKY_MEADOW:
        if (c->edge > 174) return B_AIR;
        if (r < 130) return B_SHORT_GRASS;
        if (r < 160) return B_DANDELION;
        if (r < 180) return B_POPPY;
        if (r < 192) return B_AZURE_BLUET;
        if (r < 202) return B_CORNFLOWER;
        return B_AIR;
    case BIOME_FOREST:
        if (r < 170) return B_SHORT_GRASS;
        if (r < 230) return B_FERN;
        return B_AIR;
    case BIOME_CHERRY_GROVE:
        if (r < 300) return B_PINK_PETALS;
        if (r < 360) return B_SHORT_GRASS;
        return B_AIR;
    case BIOME_SUNLIT_HIGHLANDS:
        return r < 48 ? B_LILY_OF_THE_VALLEY : r < 196 ? B_SHORT_GRASS : B_AIR;
    case BIOME_WORLD_TREE:
    case BIOME_MUSHROOM_FIELDS:
        return r < 65 ? B_RED_MUSHROOM : r < 134 ? B_BROWN_MUSHROOM : B_AIR;
    case BIOME_LUSH_CAVES:
        return r < 62 ? B_FLOWERING_AZALEA : r < 145 ? B_AZALEA : r < 330 ? B_FERN : B_AIR;
    case BIOME_SKY_RUINS:
        return r < 140 ? B_FERN : B_AIR;
    case BIOME_CRYSTAL_GROVE:
        return r < 70 ? B_AZURE_BLUET : B_AIR;
    case BIOME_BADLANDS:
        return r < 58 ? B_DEAD_BUSH : B_AIR;
    case BIOME_ICE_SPIKES:
        return B_SNOW_LAYER;
    }
    return B_AIR;
}

static uint16_t tree_block(const tree_t *t, int dx, int dy, int dz, uint32_t leafhash) {
    int H = t->height;
    uint16_t log, leaves;
    switch (t->type) {
    case TREE_ICE: log = leaves = B_PACKED_ICE; break;
    case TREE_RED_CAP: log = B_MUSHROOM_STEM; leaves = B_RED_MUSHROOM_BLOCK; break;
    case TREE_BROWN_CAP: log = B_MUSHROOM_STEM; leaves = B_BROWN_MUSHROOM_BLOCK; break;
    case TREE_CRIMSON: log = B_CRIMSON_STEM; leaves = B_NETHER_WART_BLOCK; break;
    case TREE_WARPED:  log = B_WARPED_STEM;  leaves = B_WARPED_WART_BLOCK; break;
    case TREE_BIRCH:  log = B_BIRCH_LOG;  leaves = B_BIRCH_LEAVES;  break;
    case TREE_CHERRY: log = B_CHERRY_LOG; leaves = B_CHERRY_LEAVES; break;
    default:          log = B_OAK_LOG;    leaves = B_OAK_LEAVES;    break;
    }
    if (!dx && !dz && dy < H && t->type <= TREE_WARPED) return log;
    int ax = iabs(dx), az = iabs(dz);
    switch (t->type) {
    case TREE_ICE:
        if (dy <= H && ax + az <= (H - dy) / 4) return leaves;
        break;
    case TREE_RED_CAP:
        if (dy == H && ax <= 1 && az <= 1) return leaves;
        if (dy >= H - 3 && dy < H && max(ax, az) == 2 && ax + az < 4) return leaves;
        break;
    case TREE_BROWN_CAP:
        if (dy == H && ax + az <= 5) return leaves;
        break;
    case TREE_ANCIENT: {
        // Flared roots, a tapering bole and four rising limbs under a broad crown.
        int r2 = sq(dx) + sq(dz);
        int r = max(ax, az), side = min(ax, az);
        if (r2 <= (dy < 5 ? 10 : dy < 14 ? 6 : 3) && dy < H) return B_DARK_OAK_LOG;
        if (side <= 1 && r < 12 && iabs(dy - 10 - r) <= 1) return B_DARK_OAK_LOG;
        if (dy < 6 && r + side*2 + dy < 9) return B_DARK_OAK_LOG;
        int crown = H - (r2 >> 6);
        if (r2 < 425 + (int)(leafhash & 31) && dy >= crown - 4 && dy <= crown + 1)
            return B_OAK_LEAVES;
        break;
    }
    case TREE_ARCH:
        if (dz || ax > 3) break;
        if (ax == 3 || (ax == 2 && dy >= H - 1) || (dy == H && dx <= 0)) {
            if (dy > H || (dx == 3 && dy >= H - 1)) break;
            return leafhash % 5 == 0 ? B_CRACKED_STONE_BRICKS :
                   leafhash & 1 ? B_MOSSY_STONE_BRICKS : B_STONE_BRICKS;
        }
        break;
    case TREE_PILLAR:
        if (!dx && !dz && dy < H) return leafhash & 1 ? B_MOSSY_STONE_BRICKS : B_STONE_BRICKS;
        break;
    case TREE_CLOUD:
        if (dy <= 2 && sq(ax) + sq(az) + 3*sq(dy) <= H + 2) return B_WHITE_WOOL;
        break;
    case TREE_PALM:
        if (!dx && !dz && dy < H) return B_JUNGLE_LOG;
        if ((!ax || !az || ax == az) && dy == H - (max(ax, az) == 3) &&
            (ax != az || ax < 3)) return B_JUNGLE_LEAVES;
        break;
    case TREE_CRYSTAL:
        if (!dx && !dz && dy < H) return B_AMETHYST;
        if (dy == H && !ax && !az) return B_SEA_LANTERN;
        if (dy >= H - 2 && sq(ax) + sq(az) + 2*sq(dy - H + 1) <= 10)
            return B_PURPLE_STAINED_GLASS;
        break;
    case TREE_CRIMSON:
    case TREE_WARPED:
        if (dy >= H - 2 && dy <= H && ax + az <= (dy == H ? 2 : 3) && ax <= 2 && az <= 2)
            return (leafhash & 15) == 0 ? B_SHROOMLIGHT : leaves;
        break;
    case TREE_OAK:
    case TREE_BIRCH:
        if (dy == H - 3 || dy == H - 2) {
            if (ax <= 2 && az <= 2) {
                if (ax == 2 && az == 2 && (leafhash & 1)) return B_AIR;
                return leaves;
            }
        } else if (dy == H - 1) {
            if (ax <= 1 && az <= 1) {
                if (ax == 1 && az == 1 && (leafhash & 2)) return B_AIR;
                return leaves;
            }
        } else if (dy == H) {
            if (ax + az <= 1) return leaves;
        }
        break;
    case TREE_CHERRY:
        if (dy == H - 1 || dy == H) {
            if (ax <= 3 && az <= 3 && ax + az <= 4) return leaves;
        } else if (dy == H - 2 || dy == H + 1) {
            if (ax <= 2 && az <= 2 && ax + az <= 3) return leaves;
        }
        break;
    }
    return B_AIR;
}

// ---------------- shared feature sampling ----------------
typedef struct {
    uint8_t count, ids[ISLAND_COUNT];
} candidates_t;

// Include canopy roots just outside the requested rectangle.
static void candidates(candidates_t *near, int x, int z, int width, uint8_t *biome) {
    near->count = 0;
    if (x > WORLD_LIMIT || x <= -WORLD_LIMIT - width ||
        z > WORLD_LIMIT || z <= -WORLD_LIMIT - width) return;
    int best = INT32_MAX;
    for (int i = 0; i < g_world.island_count; ++i) {
        const island_t *a = &g_world.islands[i];
        int dx = a->x - x, dz = a->z - z;
        if (biome) {
            int d2 = sq(dx - 8) + sq(dz - 8);
            if (d2 < best) { best = d2; *biome = a->biome; }
        }
        int r = a->reach + 3;
        if (dx < -r || dx >= width + r || dz < -r || dz >= width + r) continue;
        // A wet knot can lie at most 1.18 radii from its nearest
        // warped centre. Add the warp and distance to a corner:
        // 0.18*32 + sqrt(32) + sqrt(18) < 16 extra blocks.
        if (width == 16) {
            int j = 0;
            for (; j < a->lobe_count; ++j) {
                const lobe_t *l = &a->lobes[j];
                int u = dx + l->dx, v = dz + l->dz;
                if (sq(max(0, max(-u, u-15))) + sq(max(0, max(-v, v-15))) <= sq(l->radius + 16))
                    break;
            }
            if (j == a->lobe_count) continue;
        }
        near->ids[near->count++] = i;
    }
}

static const island_t *column_at(const candidates_t *near, int x, int z, column_t *c) {
    for (int j = 0; j < near->count; ++j) {
        int i = near->ids[j];
        const island_t *a = &g_world.islands[i];
        if (max(iabs(x-a->x), iabs(z-a->z)) > a->reach) continue;
        if (surface_at(a, x, z, c)) {
            finish_column(i, x, z, c);
            return a;
        }
    }
    return NULL;
}

// Prefer sheltered tree sites. Clip all crowns to terrain during painting.
static bool crown_fits(const island_t *a, int x, int z) {
    for (int j = 0; j < a->lobe_count; ++j) {
        const lobe_t *l = &a->lobes[j];
        int r = l->radius - 8;
        if (r >= 0 && sq(x - a->x - l->dx) + sq(z - a->z - l->dz) <= sq(r)) return true;
    }
    return false;
}

static int crown_radius(int type) {
    return type == TREE_ANCIENT ? 21 : type <= TREE_BIRCH ? 2 : 3;
}

// At most four 8-block cells per axis for a chunk with a 3-block halo,
// or two per axis for a point. Preserve cell order for overlapping crowns.
_Static_assert(CG_MAX_TREES >= 17, "tree list too small");
static int trees_at(const candidates_t *near, int x, int z, int width, tree_t *trees) {
    int n = 0;
    // One landmark per special island. Both bounding boxes are inside the
    // island's reach, hence at most one additional feature per point.
    for (int j = 0; j < near->count; ++j) {
        int i = near->ids[j];
        const island_t *a = &g_world.islands[i];
        if (g_world.phase[i] || (a->biome != BIOME_WORLD_TREE && a->biome != BIOME_SKY_RUINS)) continue;
        bool giant = a->biome == BIOME_WORLD_TREE;
        int tx = a->x + (giant ? 6 : 0), tz = a->z + (giant ? 0 : 6);
        int type = giant ? TREE_ANCIENT : TREE_ARCH;
        int r = crown_radius(type);
        if (tx < x-r || tx >= x+width+r || tz < z-r || tz >= z+width+r) continue;
        *trees++ = (tree_t){tx-x, tz-z, a->top+1, type, giant ? 26 : 10};
        ++n;
    }
    for (int gz = (z - 3) >> 3; gz <= (z + width + 2) >> 3; ++gz) {
        for (int gx = (x - 3) >> 3; gx <= (x + width + 2) >> 3; ++gx) {
            uint32_t h = hash2(g_world.seed + SALT_TREE, gx, gz);
            bool starter = gx == 0 && gz == 0;
            int tx = starter ? 5 : gx * 8 + 1 + (int)(h % 6);
            int tz = starter ? 0 : gz * 8 + 1 + (int)((h >> 8) % 6);
            // A narrow arm may have only a few valid crown centres. Anchor
            // one tree in the cell containing each such satellite's centre.
            bool anchor = false;
            for (int j = 0; j < near->count; ++j) {
                const island_t *a = &g_world.islands[near->ids[j]];
                if (!near->ids[j] || a->r >= 20) continue;
                for (int k = 1; k < a->lobe_count; ++k) {
                    int u = a->x + a->lobes[k].dx, v = a->z + a->lobes[k].dz;
                    if ((u >> 3) == gx && (v >> 3) == gz) {
                        tx = u; tz = v;
                        anchor = true;
                    }
                }
            }
            if (tx < x - 3 || tx > x + width + 2 || tz < z - 3 || tz > z + width + 2) continue;
            if (!starter && (sq(tx) + sq(tz) < 25 || sq(tx - 5) + sq(tz) < 16)) continue;
            column_t c;
            const island_t *a = column_at(near, tx, tz, &c);
            if (!a || c.water) continue;
            if (!starter && max(iabs(tx - a->x), iabs(tz - a->z)) <= 4) continue;
            int chance, type, height;
            if (c.surface != OVERWORLD) {
                if (c.surface == SOUL) continue;
                chance = 58;
                type = c.surface == CRIMSON ? TREE_CRIMSON : TREE_WARPED;
                height = 5;
            } else {
                switch (c.biome) {
                case BIOME_SUNLIT_HIGHLANDS: chance = 88; type = TREE_OAK; height = 6; break;
                case BIOME_CLOUD_SEA: chance = 54; type = TREE_CLOUD; height = 5; break;
                case BIOME_CRYSTAL_GROVE: chance = 83; type = TREE_CRYSTAL; height = 6; break;
                case BIOME_SKY_RUINS: chance = 23; type = TREE_PILLAR; height = 3; break;
                case BIOME_MUSHROOM_FIELDS: chance = 80; height = 5;
                    type = (h & (1u << 28)) ? TREE_RED_CAP : TREE_BROWN_CAP;
                    break;
                case BIOME_LUSH_CAVES: chance = 36; type = TREE_OAK; height = 4; break;
                case BIOME_ICE_SPIKES: chance = 82; type = TREE_ICE; height = 7 + (h & 3); break;
                case BIOME_SKY_MEADOW:   chance = 54; type = TREE_PALM; height = 6; break;
                case BIOME_FOREST:       chance = starter ? 100 : 85; height = 5;
                    type = !starter && (h & (1u << 28)) ? TREE_BIRCH : TREE_OAK;
                    break;
                case BIOME_CHERRY_GROVE: chance = 50; type = TREE_CHERRY; height = 4; break;
                default: continue;
                }
            }
            if (!anchor && (int)((h >> 16) % 100) >= chance) continue;
            if (!starter && !crown_fits(a, tx, tz)) continue;
            *trees++ = (tree_t){tx - x, tz - z, c.top + 1, type, height + ((h >> 24) % 3)};
            ++n;
        }
    }
    return n;
}

static uint16_t tree_at(const tree_t *t, int x, int y, int z, int dx, int dz) {
    int dy = y - t->y;
    if (dy < 0 || dy > t->height + 1 || max(iabs(dx), iabs(dz)) > crown_radius(t->type)) return B_AIR;
    return tree_block(t, dx, dy, dz, hash3(g_world.seed + SALT_LEAF, x, y, z));
}

// ---------------- chunk generation ----------------
void chunkgen_prepare(chunkgen_t *g, int32_t cx, int32_t cz) {
    g->cx = cx; g->cz = cz;
    g->min_y = 32767; g->max_y = -1;
    g->tree_count = 0;
    g->chunk_biome = BIOME_PLAINS;
    int x0 = cx * 16, z0 = cz * 16;
    candidates_t near;
    candidates(&near, x0, z0, 16, &g->chunk_biome);
    memset(g->top, 0xff, sizeof g->top);
    if (near.count) {
        int best = INT32_MAX;
        for (int j = 0; j < near.count; ++j) {
            int id = near.ids[j];
            const island_t *a = &g_world.islands[id];
            knot_t grid[25];
            for (int z = 0; z < 5; ++z)
                for (int x = 0; x < 5; ++x)
                    grid[5*z+x] = knot(a, x0 + 4*x, z0 + 4*z);
            for (int i = 0; i < 256; ++i) {
                int x = i & 15, z = i >> 4;
                column_t c;
                if (!interpolate(a, x0+x, z0+z, grid + (z>>2)*5 + (x>>2), 5, &c)) continue;
                finish_column(id, x0+x, z0+z, &c);
                int d = sq(x - 8) + sq(z - 8);
                if (d < best) { best = d; g->chunk_biome = c.biome; }
                g->top[i] = c.top; g->bot[i] = c.bot; g->biome[i] = c.biome;
                g->edge[i] = c.edge; g->surface[i] = c.surface;
                g->cave[i] = c.cave; g->base[i] = c.base; g->water[i] = c.water;
                g->min_y = min(g->min_y, c.bot);
                g->max_y = max(g->max_y, c.top + 1);
            }
        }
        g->tree_count = trees_at(&near, x0, z0, 16, g->trees);
        for (int i = 0; i < g->tree_count; ++i) {
            const tree_t *t = &g->trees[i];
            g->min_y = min(g->min_y, t->y);
            g->max_y = max(g->max_y, t->y + t->height + 1);
        }
    }

    g->edit_count = (uint16_t)edits_chunk(cx, cz, &g->edits);
    if (g->edit_count) {                 // records are sorted by y: first/last give the range
        int lo = EDIT_REC_Y(g->edits[0]), hi = EDIT_REC_Y(g->edits[g->edit_count - 1]);
        if (lo < g->min_y) g->min_y = (int16_t)lo;
        if (hi > g->max_y) g->max_y = (int16_t)hi;
    }
}

bool chunkgen_section_maybe_nonempty(const chunkgen_t *g, int sy) {
    int y0 = WORLD_MIN_Y + sy * 16;
    return g->max_y >= y0 && g->min_y <= y0 + 15;
}

void chunkgen_fill_section(const chunkgen_t *g, int sy, uint16_t *out) {
    memset(out, 0, 4096 * sizeof(uint16_t));
    if (!chunkgen_section_maybe_nonempty(g, sy)) return;
    int y0 = WORLD_MIN_Y + sy * 16;
    int x0 = g->cx * 16, z0 = g->cz * 16;
    for (int i = 0; i < 256; ++i) {
        if (g->top[i] < 0) continue;
        int x = x0 + (i & 15), z = z0 + (i >> 4);
        column_t c = {g->top[i], g->bot[i], g->biome[i], g->edge[i], g->surface[i],
                      g->cave[i], g->base[i], g->water[i]};
        for (int y = max(y0, c.bot); y <= min(y0 + 15, c.top); ++y)
            out[(y - y0) * 256 + i] = terrain_block(x, y, z, &c);
        int above = c.top + 1 - y0;
        if ((unsigned)above < 16)
            out[above * 256 + i] = decor_block(x, z, &c);
    }
    // Paint just the intersecting tree boxes, back to front. Earlier cells
    // take precedence over later ones, then decor. Terrain always wins.
    for (int k = g->tree_count - 1; k >= 0; --k) {
        const tree_t *t = &g->trees[k];
        int lo = max(y0, t->y), hi = min(y0 + 15, t->y + t->height + 1);
        if (lo > hi) continue;
        int r = crown_radius(t->type);
        for (int z = max(0, t->lz - r); z <= min(15, t->lz + r); ++z) {
            for (int x = max(0, t->lx - r); x <= min(15, t->lx + r); ++x) {
                int i = z * 16 + x;
                if (g->top[i] < 0) continue;
                for (int y = max(lo, g->top[i] + 1); y <= hi; ++y) {
                    uint16_t b = tree_at(t, x0+x, y, z0+z, x-t->lx, z-t->lz);
                    if (b != B_AIR) out[(y - y0) * 256 + i] = b;
                }
            }
        }
    }
    for (int e = 0; e < g->edit_count; e++) {
        uint32_t r = g->edits[e];
        int ly = EDIT_REC_Y(r) - y0;
        if (ly < 0) continue;
        if (ly > 15) break;              // sorted by y
        out[(ly * 16 + EDIT_REC_LZ(r)) * 16 + EDIT_REC_LX(r)] = EDIT_REC_STATE(r);
    }
}

// ---------------- single-block access & edits ----------------
static uint16_t generated_block(int32_t x, int32_t y, int32_t z) {
    // Allow for the deepest keel, highest spires and ice crowns.
    if (y < ISLAND_Y_MIN - 22 || y > ISLAND_Y_MAX + 64) return B_AIR;
    candidates_t near;
    candidates(&near, x, z, 1, NULL);
    if (!near.count) return B_AIR;
    column_t c;
    if (!column_at(&near, x, z, &c)) return B_AIR; // crowns stay inside the footprint
    if (y <= c.top) return y < c.bot ? B_AIR : terrain_block(x, y, z, &c);
    tree_t trees[5];
    int n = trees_at(&near, x, z, 1, trees);
    for (int k = 0; k < n; ++k) {
        uint16_t b = tree_at(&trees[k], x, y, z, -trees[k].lx, -trees[k].lz);
        if (b != B_AIR) return b;
    }
    return y == c.top + 1 ? decor_block(x, z, &c) : B_AIR;
}

uint16_t world_get_block(int32_t x, int32_t y, int32_t z) {
    int e = edits_get(x, y, z);
    return e >= 0 ? (uint16_t)e : generated_block(x, y, z);
}

bool world_set_block(int32_t x, int32_t y, int32_t z, uint16_t state) {
    if (y < WORLD_MIN_Y || y >= WORLD_MIN_Y + WORLD_HEIGHT) return false;
    if (!edits_in_range(x, y, z)) return false;
    if (generated_block(x, y, z) == state) { edits_remove(x, y, z); return true; }  // back to generated
    return edits_put(x, y, z, state);
}
