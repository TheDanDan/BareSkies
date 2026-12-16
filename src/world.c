#include <string.h>
#include "world.h"
#include "gen_data.h"
#include "edits.h"

world_t        g_world;

enum { TREE_OAK, TREE_BIRCH, TREE_SPRUCE, TREE_CHERRY, TREE_CRIMSON, TREE_WARPED };

// Salts so different features don't correlate.
#define SALT_NETHER 0x90153D24u
#define SALT_EDGE   0x1F3D5B79u
#define SALT_HILL   0x2C4E6A8Cu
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
    uint8_t biome, edge, surface, grotto;
} column_t;

// All lobes share a coastline field. The threshold on (distance/radius)^2
// is 208..287 in Q8, so every lobe contains its inner 7/8 and fits in 17/16.
static bool surface_at(const island_t *a, int x, int z, column_t *c) {
    int dx = x - a->x, dz = z - a->z;
    if (iabs(dx) > a->reach || iabs(dz) > a->reach) return false;
    int q = 288;
    for (int j = 0; j < a->lobe_count; ++j) {
        const lobe_t *l = &a->lobes[j];
        int d2 = sq(dx - l->dx) + sq(dz - l->dz);
        q = min(q, (d2 * l->inv_r2) >> 11);
    }
    if (q >= 288) return false;
    if (q >= 208 && q >= 208 + (vnoise(g_world.seed + SALT_EDGE, x, z, 2) * 5 >> 4))
        return false;
    int hill = vnoise(g_world.seed + SALT_HILL, x, z, 3);
    c->edge = (uint8_t)min(q, 255);
    int rise = ((256 - c->edge) * (3 + (hill >> 6))) >> 8;
    // A level 3x3 landing at each centre, including the spawn point.
    c->top = a->top + (iabs(dx) <= 1 && iabs(dz) <= 1 ? ISLAND_LANDING_RISE : min(5, rise));
    c->biome = a->biome;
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
    // A shallow shelf under the satellites blends into an offset keel.
    int d2 = sq(x - a->x - a->peak_x) + sq(z - a->z - a->peak_z);
    // Only the deeper Overworld keels have room for a sealed geode.
    c->grotto = a->spire && a->r >= 14 && c->surface == OVERWORLD && d2 <= 13 ? d2 : 255;
    int keel = max(0, 256 - ((d2 * a->lobes[0].inv_r2) >> 11));
    int shelf = (256 - c->edge) >> 6;
    int jag = hash2(seed + SALT_JAG, x, z) & 3;
    int depth = 2 + shelf + ((keel * a->depth) >> 8) + jag;
    if (a->spire && d2 < 16) depth += (16 - d2) * a->spire >> 4;
    if (c->surface != OVERWORLD && vnoise(seed + SALT_DRIP, x, z, 2) > 190)
        depth += 3;
    c->bot = a->top - depth;
    return true;
}

// ---------------- island layout ----------------
static uint32_t next_random(uint32_t *rng) {
    return *rng = mix32(*rng + 0x9E3779B9u);
}

_Static_assert(ISLAND_R_MIN >= 8, "satellite reciprocal requires radius >= 4");
static void add_lobe(island_t *a, int dx, int dz, int r) {
    int r2 = r * r;
    lobe_t *l = &a->lobes[a->lobe_count++];
    l->dx = dx;
    l->dz = dz;
    l->radius = r;
    l->inv_r2 = ((1 << 19) + r2 - 1) / r2;
    int extent = max(iabs(dx), iabs(dz)) + (17 * r + 15) / 16;
    a->reach = max(a->reach, extent);
}

static void shape(island_t *a, int r, uint32_t *rng) {
    // Unit circle in sixteenths. Different angular strides make arcs,
    // opposing ridges and broad clusters from the same overlapping discs.
    static const int8_t dir[16][2] = {
        {16,0},{15,6},{11,11},{6,15},{0,16},{-6,15},{-11,11},{-15,6},
        {-16,0},{-15,-6},{-11,-11},{-6,-15},{0,-16},{6,-15},{11,-11},{15,-6}
    };
    a->r = r;
    a->reach = a->lobe_count = 0;
    add_lobe(a, 0, 0, r);
    int d = next_random(rng) & 15;
    int stride = 3 + next_random(rng) % 6;
    int n = 1 + next_random(rng) % 3;
    if (n == 3 && stride == 8) stride = 5; // avoid repeating the first direction
    for (int j = 0; j < n; ++j) {
        int offset = r + r / 5 - (int)(next_random(rng) % (r / 2));
        int radius = (r * (8 + next_random(rng) % 5)) >> 4;
        add_lobe(a, dir[d][0] * offset / 16, dir[d][1] * offset / 16, radius);
        d = (d + stride) & 15;
    }
    d = next_random(rng) & 15;
    a->peak_x = dir[d][0] * r / 48;
    a->peak_z = dir[d][1] * r / 48;
    a->depth = 4 + r / 6;
    a->spire = next_random(rng) % 5 == 0 ? 6 + next_random(rng) % 6 : 0;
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
    static const uint8_t biomes[] = {
        BIOME_FOREST, BIOME_DESERT, BIOME_SNOWY_PLAINS, BIOME_CHERRY_GROVE, BIOME_PLAINS
    };
    memset(&g_world, 0, sizeof g_world);
    g_world.seed = seed;
    uint32_t rng = seed;
    int off = next_random(&rng) % 5;
    for (int i = 0; i < ISLAND_COUNT; ++i) {
        island_t *a = &g_world.islands[i];
        a->biome = i ? biomes[(i + off) % 5] : BIOME_FOREST;
        a->top = 128;
        int r = i ? ISLAND_R_MIN + next_random(&rng) % (ISLAND_R_MAX - ISLAND_R_MIN + 1) : 18;
        shape(a, fallback ? 16 : r, &rng);
        if (!i) continue;
        if (fallback) {
            // Radius 16 always reaches 14..32 blocks along either axis.
            // A 74-block grid leaves 9..45 empty columns even at the extremes.
            a->x = (i % 4) * 74;
            a->z = (i / 4) * 74;
            a->parent = i % 4 ? i - 1 : i - 4;
        } else {
            int tries = 0;
            while (!place(i, &rng)) {
                if (++tries == 128) {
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
        int centre = (top & ~15) - 5;
        int d2 = c->grotto + sq(y - centre);
        if (d2 <= 6) return B_AIR;
        if (d2 <= 13) return B_AMETHYST;
    }
    if (biome == BIOME_DESERT) {
        if (k <= 3) return B_SAND;
        if (k <= 7) return B_SANDSTONE;
    } else {
        if (k == 0) return biome == BIOME_SNOWY_PLAINS ? B_GRASS_SNOWY : B_GRASS;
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
    if (c->edge > 235 || (iabs(x) <= 1 && iabs(z) <= 1)) return B_AIR;
    uint32_t h = hash2(g_world.seed + SALT_DECOR, x, z);
    uint32_t r = h % 1000;
    if (c->surface != OVERWORLD) {
        if (dy != 1 || r >= 155 || c->surface == SOUL) return B_AIR;
        if (c->surface == CRIMSON) return r < 38 ? B_CRIMSON_FUNGUS : B_CRIMSON_ROOTS;
        return r < 38 ? B_WARPED_FUNGUS : B_WARPED_ROOTS;
    }
    switch (c->biome) {
    case BIOME_PLAINS:
        if (dy != 1) return B_AIR;
        if (r < 130) return B_SHORT_GRASS;
        if (r < 160) return B_DANDELION;
        if (r < 180) return B_POPPY;
        if (r < 192) return B_AZURE_BLUET;
        if (r < 202) return B_CORNFLOWER;
        return B_AIR;
    case BIOME_FOREST:
        if (dy != 1) return B_AIR;
        if (r < 170) return B_SHORT_GRASS;
        if (r < 230) return B_FERN;
        return B_AIR;
    case BIOME_CHERRY_GROVE:
        if (dy != 1) return B_AIR;
        if (r < 300) return B_PINK_PETALS;
        if (r < 360) return B_SHORT_GRASS;
        return B_AIR;
    case BIOME_DESERT:
        if (r < 16 && c->edge < 96) { // keep tall cacti off the facing edges
            int height = 1 + (int)((h >> 12) % 3);
            return dy <= height ? B_CACTUS : B_AIR;
        }
        if (r < 22 && dy == 1) return B_DEAD_BUSH;
        return B_AIR;
    case BIOME_SNOWY_PLAINS:
        return dy == 1 ? B_SNOW_LAYER : B_AIR;
    }
    return B_AIR;
}

static uint16_t tree_block(const tree_t *t, int dx, int dy, int dz, uint32_t leafhash) {
    int H = t->height;
    uint16_t log, leaves;
    switch (t->type) {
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
        if (dx >= -r && dx < width + r && dz >= -r && dz < width + r)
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
    int margin = type == TREE_CHERRY ? 5 : 4;
    for (int j = 0; j < a->lobe_count; ++j) {
        const lobe_t *l = &a->lobes[j];
        int r = (l->radius * 7 >> 3) - margin;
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
            if (tx < x - 3 || tx > x + width + 2 || tz < z - 3 || tz > z + width + 2) continue;
            if (!starter && (sq(tx) + sq(tz) < 25 || sq(tx - 5) + sq(tz) < 16)) continue;
            column_t c;
            const island_t *a = column_at(near, tx, tz, &c);
            if (!a) continue;
            int chance, type, height;
            if (c.surface != OVERWORLD) {
                if (c.surface == SOUL) continue;
                chance = 58;
                type = c.surface == CRIMSON ? TREE_CRIMSON : TREE_WARPED;
                height = 5;
            } else {
                switch (c.biome) {
                case BIOME_PLAINS:       chance = 22; type = TREE_OAK; height = 4; break;
                case BIOME_FOREST:       chance = starter ? 100 : 85; height = 5;
                    type = !starter && (h & (1u << 28)) ? TREE_BIRCH : TREE_OAK;
                    break;
                case BIOME_SNOWY_PLAINS: chance = 45; type = TREE_SPRUCE; height = 6; break;
                case BIOME_CHERRY_GROVE: chance = 50; type = TREE_CHERRY; height = 4; break;
                default: continue;
                }
            }
            if ((int)((h >> 16) % 100) >= chance || !crown_fits(a, tx, tz, type)) continue;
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
        for (int i = 0; i < 256; ++i) {
            column_t c;
            if (!column_at(&near, x0 + (i & 15), z0 + (i >> 4), &c)) continue;
            g->top[i] = c.top; g->bot[i] = c.bot; g->biome[i] = c.biome;
            g->edge[i] = c.edge; g->surface[i] = c.surface;
            g->grotto[i] = c.grotto;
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
        column_t c = {g->top[i], g->bot[i], g->biome[i], g->edge[i], g->surface[i], g->grotto[i]};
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
        int r = t->type == TREE_CHERRY ? 3 : 2;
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
    // Deepest keel: shelf + jaggedness + spire + Nether drips <= 30.
    // Tallest spruce: rise 5 + first log 1 + height 8 + crown 1.
    if (y < ISLAND_Y_MIN - 32 || y > ISLAND_Y_MAX + 15) return B_AIR;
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
