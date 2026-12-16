#include <string.h>
#include "world.h"
#include "gen_data.h"
#include "edits.h"

world_t        g_world;

enum { TREE_OAK, TREE_BIRCH, TREE_SPRUCE, TREE_CHERRY, TREE_DARK, TREE_ACACIA,
       TREE_JUNGLE, TREE_RED_CAP, TREE_BROWN_CAP, TREE_ICE, TREE_CRIMSON, TREE_WARPED };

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
    uint8_t biome, edge, surface, grotto, base, water;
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

// Each octave displaces by at most two blocks per axis. The Euclidean
// displacement is strictly less than three blocks per octave.
static int octaves(const island_t *a) { return 1 + (a->r >= 16); }
static int warp(int t) { return ((t & 63) * 5 >> 6) - 2; }

static bool surface_at(const island_t *a, int x, int z, column_t *c) {
    int dx = x - a->x, dz = z - a->z;
    if (iabs(dx) > a->reach || iabs(dz) > a->reach) return false;
    uint32_t f = field(g_world.seed + SALT_EDGE, x, z);
    int u = dx + warp(f), v = dz + warp(f >> 10);
    // Broad islands also get a slower, larger bend. Limit the combined
    // displacement so that conservative bounds and canopy margins still hold.
    if (octaves(a) == 2) {
        uint32_t slow = field(g_world.seed + SALT_SPINE, x >> 1, z >> 1);
        u += warp(slow);
        v += warp(slow >> 10);
    }
    int q = 256, nearest = 0;
    for (int j = 0; j < a->lobe_count; ++j) {
        const lobe_t *l = &a->lobes[j];
        int d = ((sq(u - l->dx) + sq(v - l->dz)) * l->inv_r2) >> 11;
        if (d < q) { q = d; nearest = j; }
    }
    if (q == 256) return false;
    int hill = f >> 20;
    int rise = ((256 - q) * (3 + (hill >> 3))) >> 8;
    c->edge = q;
    c->biome = a->biome;
    c->base = a->top;
    c->water = 0;
    switch (a->shape) {
    case MESA:
        // Cliff faces break into benches. Leave a low saddle at the landing.
        if (q < 200) rise = 4 + (hill >> 5);
        if (nearest && q < 152 + (hill >> 1))
            rise += 8 + 4 * (nearest & 3) + (q < 76 ? 6 : 0);
        break;
    case SPIRES:
        if (nearest && q < 160) {
            int tip = 160 - q + (hill >> 2) - 8;
            rise += (tip * tip * (24 + (nearest & 3) * 6)) >> 15;
        }
        break;
    case PLATEAU:
        if (q < 190) rise = 4 + (hill >> 4);
        if (q < 166 && dx > 2) {
            int d = sq(u - a->r / 2) + sq(v);
            int r = a->r / 4;
            if (d < sq(r)) {
                rise = 3;
                c->water = 1 + (d < sq(r - 1)) + (d < sq(r - 3));
            }
        }
        break;
    case CRESCENT:
        rise += (q < 104 && hill > 34) ? 3 : 0;
        break;
    }
    // Flat safe landings with a gradual transition to the surrounding hills.
    int distance = max(iabs(dx), iabs(dz));
    if (distance <= 5 && !c->water) {
        int slope = max(0, distance - 1);
        rise = min(ISLAND_LANDING_RISE + slope, max(ISLAND_LANDING_RISE - slope, rise));
    }
    c->top = a->top + rise;
    return true;
}

static bool island_column(int i, int x, int z, column_t *c) {
    const island_t *a = &g_world.islands[i];
    if (!surface_at(a, x, z, c)) return false;
    uint32_t seed = g_world.seed;
    c->surface = OVERWORLD;
    if (g_world.phase[i] == 1) {
        int region = vnoise(seed + SALT_NETHER, x, z, 3);
        c->surface = region < 72 ? SOUL : region < 156 ? CRIMSON : WARPED;
    }
    int dx = x - a->x - a->peak_x, dz = z - a->z - a->peak_z;
    int d2 = sq(dx) + sq(dz);
    int depth = 2 + (((256 - c->edge) * a->depth) >> 8)
                  + (hash2(seed + SALT_JAG, x, z) & 3);
    c->grotto = 255;
    if (a->spire && d2 <= 49) {
        depth = max(depth, 10 + ((49 - d2) * a->spire >> 6));
        // An offset skylight opens into the chamber. Keep its floor as the
        // column top in both phases, even when the Nether fills the chamber.
        if (sq(dx - GROTTO_SHAFT_X) + sq(dz) <= 4) c->top = a->top - 8;
        if (c->surface == OVERWORLD) c->grotto = d2;
    }
    if (c->surface != OVERWORLD && vnoise(seed + SALT_DRIP, x, z, 2) > 190)
        depth += 3;
    c->bot = a->top - depth;
    if (iabs(x - a->x) <= 1 && iabs(z - a->z) <= 1) c->edge = 255; // no decor
    return true;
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
    a->reach = max(a->reach, max(iabs(dx), iabs(dz)) + r + 2 * octaves(a));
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
    a->r = r;
    a->reach = a->lobe_count = 0;
    add_lobe(a, 0, 0, r);
    if (fallback) {
        add_lobe(a, -13, 0, 15);
        add_lobe(a, 13, 0, 15);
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
    // Put the pool on the east and the skylight on the west. On narrow
    // spines use a full-sized satellite instead, away from the landing.
    if (!fallback && (a->shape == RIDGE || a->shape == CRESCENT)) {
        int other = a->shape == RIDGE ? 3 : 4;
        int west = a->lobes[1].dx < a->lobes[other].dx ? 1 : other;
        a->peak_x = a->lobes[west].dx;
        a->peak_z = a->lobes[west].dz;
    } else {
        a->peak_x = -r / 2;
        a->peak_z = 0;
    }
    bool grotto = size >= 24 || next_random(rng) % 3 != 0;
    a->spire = grotto ? 6 + next_random(rng) % 6 : 0;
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
    biomes[BIOME_FOREST] = BIOME_PLAINS;
    for (int i = ISLAND_COUNT - 1; i > 1; --i) {
        int j = 1 + next_random(&rng) % i;
        uint8_t tmp = biomes[i]; biomes[i] = biomes[j]; biomes[j] = tmp;
    }
    for (int i = 0; i < ISLAND_COUNT; ++i) {
        island_t *a = &g_world.islands[i];
        a->biome = biomes[i];
        a->top = 128;
        a->shape = next_random(&rng) % SHAPE_COUNT;
        if (!i || a->biome == BIOME_SAVANNA) a->shape = RIDGE;
        if (a->biome == BIOME_ICE_SPIKES) a->shape = SPIRES;
        if (a->biome == BIOME_BADLANDS) a->shape = MESA;
        if (a->biome == BIOME_LUSH_CAVES) a->shape = PLATEAU;
        if (a->biome == BIOME_MUSHROOM_FIELDS) a->shape = CRESCENT;
        int size = 16 + next_random(&rng) % 10;
        if (next_random(&rng) % 6 == 0) size = ISLAND_R_MAX - next_random(&rng) % 7;
        shape(a, i ? size : 30, &rng, fallback);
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
                if (++tries == 256) {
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
        uint32_t h = hash3(seed + SALT_ORE, x, y, z) % 1000;
        if (y == bot && h < 110) return B_GLOWSTONE;
        if (y - bot < 3) return h < 420 ? B_BASALT : B_BLACKSTONE;
        if (h < 38) return B_NETHER_QUARTZ_ORE;
        if (h < 53) return B_NETHER_GOLD_ORE;
        if (c->surface == SOUL && k < 3) return B_SOUL_SOIL;
        return B_NETHERRACK;
    }
    if (c->grotto != 255) {
        int dy = y - (c->base - 5);
        int d = c->grotto;
        if (d <= 25 && iabs(dy) <= 2) {
            if (dy == -2 && (d == 4 || d == 13)) return B_GLOW_LICHEN;
            return B_AIR;
        }
        if (d <= 36 && iabs(dy) <= 3 && (d < 9 || ((x + y + z) & 3) == 0))
            return B_AMETHYST;
        // Amethyst at the lip is visible from the surface.
        if (!k && d <= 36 && ((x ^ z) & 3) == 0) return B_AMETHYST;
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
    if (biome == BIOME_DESERT) {
        if (k <= 3) return B_SAND;
        if (k <= 7) return B_SANDSTONE;
    } else {
        if (!k) {
            switch (biome) {
            case BIOME_SNOWY_PLAINS: return B_GRASS_SNOWY;
            case BIOME_MUSHROOM_FIELDS: return B_MYCELIUM;
            case BIOME_LUSH_CAVES: return B_MOSS_BLOCK;
            case BIOME_ICE_SPIKES: return B_SNOW_BLOCK;
            case BIOME_DARK_FOREST: return c->edge < 96 ? B_PODZOL : B_GRASS;
            case BIOME_SAVANNA: return c->edge > 176 ? B_COARSE_DIRT : B_GRASS;
            case BIOME_JUNGLE: return c->edge < 72 ? B_MOSS_BLOCK : B_GRASS;
            default: return B_GRASS;
            }
        }
        if (biome == BIOME_ICE_SPIKES && k <= 4) return B_PACKED_ICE;
        if (k <= 3) return B_DIRT;
    }
    // Underside tips: occasional amethyst crystals.
    if (y == bot && top - bot > 10 && (hash3(seed + SALT_ORE, x, y, z) % 5) == 0)
        return B_AMETHYST;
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

// dy = height above the surface block (1 = block directly on top)
static uint16_t decor_block(int32_t x, int32_t z, int dy, const column_t *c) {
    if (c->edge > 235 || c->top < c->base || c->water || c->grotto != 255) return B_AIR;
    uint32_t h = hash2(g_world.seed + SALT_DECOR, x, z);
    uint32_t r = h % 1000;
    if (c->surface != OVERWORLD) {
        if (dy != 1 || r >= 155 || c->surface == SOUL) return B_AIR;
        if (c->surface == CRIMSON) return r < 38 ? B_CRIMSON_FUNGUS : B_CRIMSON_ROOTS;
        return r < 38 ? B_WARPED_FUNGUS : B_WARPED_ROOTS;
    }
    if (dy != 1 && c->biome != BIOME_DESERT) return B_AIR;
    switch (c->biome) {
    case BIOME_PLAINS:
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
    case BIOME_BIRCH_FOREST:
        return r < 48 ? B_LILY_OF_THE_VALLEY : r < 196 ? B_SHORT_GRASS : B_AIR;
    case BIOME_DARK_FOREST:
    case BIOME_MUSHROOM_FIELDS:
        return r < 65 ? B_RED_MUSHROOM : r < 134 ? B_BROWN_MUSHROOM : B_AIR;
    case BIOME_LUSH_CAVES:
        return r < 62 ? B_FLOWERING_AZALEA : r < 145 ? B_AZALEA : r < 330 ? B_FERN : B_AIR;
    case BIOME_JUNGLE:
        return r < 220 ? B_FERN : r < 330 ? B_SHORT_GRASS : B_AIR;
    case BIOME_SAVANNA:
        return r < 210 ? B_SHORT_GRASS : B_AIR;
    case BIOME_BADLANDS:
        return r < 58 ? B_DEAD_BUSH : B_AIR;
    case BIOME_DESERT:
        if (r < 16 && c->edge < 64) { // keep tall cacti off the facing edges
            int height = 1 + (int)((h >> 12) % 3);
            return dy <= height ? B_CACTUS : B_AIR;
        }
        if (r < 22 && dy == 1) return B_DEAD_BUSH;
        return B_AIR;
    case BIOME_ICE_SPIKES:
    case BIOME_SNOWY_PLAINS:
        return dy == 1 ? B_SNOW_LAYER : B_AIR;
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
    case TREE_DARK: log = B_DARK_OAK_LOG; leaves = B_DARK_OAK_LEAVES; break;
    case TREE_JUNGLE: log = B_JUNGLE_LOG; leaves = B_JUNGLE_LEAVES; break;
    case TREE_ACACIA: log = B_ACACIA_LOG; leaves = B_ACACIA_LEAVES; break;
    case TREE_CRIMSON: log = B_CRIMSON_STEM; leaves = B_NETHER_WART_BLOCK; break;
    case TREE_WARPED:  log = B_WARPED_STEM;  leaves = B_WARPED_WART_BLOCK; break;
    case TREE_BIRCH:  log = B_BIRCH_LOG;  leaves = B_BIRCH_LEAVES;  break;
    case TREE_SPRUCE: log = B_SPRUCE_LOG; leaves = B_SPRUCE_LEAVES; break;
    case TREE_CHERRY: log = B_CHERRY_LOG; leaves = B_CHERRY_LEAVES; break;
    default:          log = B_OAK_LOG;    leaves = B_OAK_LEAVES;    break;
    }
    if (dx == 0 && dz == 0 && dy >= 0 && dy < H) return log;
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
    case TREE_ACACIA:
        if (dy == H - 2 && dx == 1 && !dz) return log;
        if (dy == H - 1 && dx >= 1 && dx <= 2 && !dz) return log;
        if (dy == H && ax + az <= 4) return leaves;
        if (dy == H + 1 && ax + az <= 2) return leaves;
        break;
    case TREE_DARK:
    case TREE_JUNGLE:
        if (dy < H && (unsigned)dx <= 1 && (unsigned)dz <= 1) return log;
        if (dy >= H - 3 && dy <= H + 1 && ax + az <= (dy == H + 1 ? 2 : 5) &&
            (dy != H - 3 || (leafhash & 3))) return leaves;
        if (t->type == TREE_JUNGLE && dz == 2 && (dx == 0 || dx == 1) && dy >= 2 && dy < H)
            return B_VINE;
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
    case TREE_SPRUCE:
        if (dy == H + 1) return (ax == 0 && az == 0) ? leaves : B_AIR;
        if (dy == H) return (ax + az <= 1) ? leaves : B_AIR;
        if (dy >= 2 && dy < H) {
            int rad = ((H - dy) & 1) ? 1 : 2;
            if (dy == 2) rad = 2;
            if (ax <= rad && az <= rad && ax + az <= rad + (rad > 1 ? 1 : 0)) return leaves;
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
        // Long arcs have mostly empty bounding boxes. Reject chunks whose
        // rectangle misses even the maximum displacement of every disc.
        if (width == 16) {
            int j = 0;
            for (; j < a->lobe_count; ++j) {
                const lobe_t *l = &a->lobes[j];
                int u = dx + l->dx, v = dz + l->dz;
                if (sq(max(0, max(-u, u-15))) + sq(max(0, max(-v, v-15))) <= sq(l->radius + 3 * octaves(a)))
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
        if (island_column(i, x, z, c)) return &g_world.islands[i];
    }
    return NULL;
}

// Keep the entire crown plus one block inside the guaranteed footprint.
// Thus no tree (including huge fungi) can intrude into a facing-edge gap.
static bool crown_fits(const island_t *a, int x, int z, int type) {
    int margin = type == TREE_CHERRY || (type >= TREE_DARK && type <= TREE_ICE) ? 5 : 4;
    if (a->spire && sq(x - a->x - a->peak_x - GROTTO_SHAFT_X) + sq(z - a->z - a->peak_z) <= 49)
        return false;
    for (int j = 0; j < a->lobe_count; ++j) {
        const lobe_t *l = &a->lobes[j];
        int r = l->radius - 3 * octaves(a) - margin;
        if (r >= 0 && sq(x - a->x - l->dx) + sq(z - a->z - l->dz) <= sq(r)) return true;
    }
    return false;
}

// At most four 8-block cells per axis for a chunk with a 3-block halo,
// or two per axis for a point. Preserve cell order for overlapping crowns.
_Static_assert(CG_MAX_TREES >= 16, "tree list too small");
static int trees_at(const candidates_t *near, int x, int z, int width, tree_t *trees) {
    int n = 0;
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
            if (!a || c.water || c.top < c.base) continue;
            if (!starter && max(iabs(tx - a->x), iabs(tz - a->z)) <= 4) continue;
            int chance, type, height;
            if (c.surface != OVERWORLD) {
                if (c.surface == SOUL) continue;
                chance = 58;
                type = c.surface == CRIMSON ? TREE_CRIMSON : TREE_WARPED;
                height = 5;
            } else {
                switch (c.biome) {
                case BIOME_BIRCH_FOREST: chance = 88; type = TREE_BIRCH; height = 6; break;
                case BIOME_DARK_FOREST: chance = 96; type = TREE_DARK; height = 8; break;
                case BIOME_JUNGLE: chance = 91; type = TREE_JUNGLE; height = 12; break;
                case BIOME_SAVANNA: chance = 39; type = TREE_ACACIA; height = 5; break;
                case BIOME_MUSHROOM_FIELDS: chance = 80; height = 5;
                    type = (h & (1u << 28)) ? TREE_RED_CAP : TREE_BROWN_CAP;
                    break;
                case BIOME_LUSH_CAVES: chance = 36; type = TREE_OAK; height = 4; break;
                case BIOME_ICE_SPIKES: chance = 82; type = TREE_ICE; height = 7 + (h & 3); break;
                case BIOME_PLAINS:       chance = 22; type = TREE_OAK; height = 4; break;
                case BIOME_FOREST:       chance = starter ? 100 : 85; height = 5;
                    type = !starter && (h & (1u << 28)) ? TREE_BIRCH : TREE_OAK;
                    break;
                case BIOME_SNOWY_PLAINS: chance = 45; type = TREE_SPRUCE; height = 6; break;
                case BIOME_CHERRY_GROVE: chance = 50; type = TREE_CHERRY; height = 4; break;
                default: continue;
                }
            }
            if (!anchor && (int)((h >> 16) % 100) >= chance) continue;
            if (!starter && !crown_fits(a, tx, tz, type)) continue;
            *trees++ = (tree_t){tx - x, tz - z, c.top + 1, type, height + ((h >> 24) % 3)};
            ++n;
        }
    }
    return n;
}

static uint16_t tree_at(const tree_t *t, int x, int y, int z, int dx, int dz) {
    int dy = y - t->y;
    if (dy < 0 || dy > t->height + 1 || iabs(dx) > 3 || iabs(dz) > 3) return B_AIR;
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
        for (int i = 0; i < 256; ++i) {
            column_t c;
            if (!column_at(&near, x0 + (i & 15), z0 + (i >> 4), &c)) continue;
            // Prefer the terrain nearest the chunk centre over an unrelated
            // island whose centre happens to be closer than a long arm.
            int d = sq((i & 15) - 8) + sq((i >> 4) - 8);
            if (d < best) { best = d; g->chunk_biome = c.biome; }
            g->top[i] = c.top; g->bot[i] = c.bot; g->biome[i] = c.biome;
            g->edge[i] = c.edge; g->surface[i] = c.surface;
            g->grotto[i] = c.grotto; g->base[i] = c.base; g->water[i] = c.water;
            g->min_y = min(g->min_y, c.bot);
            g->max_y = max(g->max_y, c.top + 3);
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
                      g->grotto[i], g->base[i], g->water[i]};
        for (int y = max(y0, c.bot); y <= min(y0 + 15, c.top); ++y)
            out[(y - y0) * 256 + i] = terrain_block(x, y, z, &c);
        int height = c.biome == BIOME_DESERT ? 3 : 1;
        for (int y = max(y0, c.top + 1); y <= min(y0 + 15, c.top + height); ++y)
            out[(y - y0) * 256 + i] = decor_block(x, z, y - c.top, &c);
    }
    // Paint just the intersecting tree boxes, back to front. Earlier cells
    // take precedence over later ones, then decor. Terrain always wins.
    for (int k = g->tree_count - 1; k >= 0; --k) {
        const tree_t *t = &g->trees[k];
        int lo = max(y0, t->y), hi = min(y0 + 15, t->y + t->height + 1);
        if (lo > hi) continue;
        int r = t->type >= TREE_CHERRY && t->type <= TREE_ICE ? 3 : 2;
        for (int z = max(0, t->lz - r); z <= min(15, t->lz + r); ++z) {
            for (int x = max(0, t->lx - r); x <= min(15, t->lx + r); ++x) {
                int i = z * 16 + x;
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
    // Allow for the deepest keel, highest spires and jungle canopy.
    if (y < ISLAND_Y_MIN - 32 || y > ISLAND_Y_MAX + 64) return B_AIR;
    candidates_t near;
    candidates(&near, x, z, 1, NULL);
    if (!near.count) return B_AIR;
    column_t c;
    if (!column_at(&near, x, z, &c)) return B_AIR; // crowns stay inside the footprint
    if (y <= c.top) return y < c.bot ? B_AIR : terrain_block(x, y, z, &c);
    tree_t trees[4];
    int n = trees_at(&near, x, z, 1, trees);
    for (int k = 0; k < n; ++k) {
        uint16_t b = tree_at(&trees[k], x, y, z, -trees[k].lx, -trees[k].lz);
        if (b != B_AIR) return b;
    }
    return y <= c.top + 3 ? decor_block(x, z, y - c.top, &c) : B_AIR;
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
