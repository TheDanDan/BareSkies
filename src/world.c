#include <string.h>
#include "world.h"
#include "gen_data.h"

world_t        g_world;
block_change_t g_changes[MAX_BLOCK_CHANGES];
int            g_change_count;
static bool    s_tmp_valid;   // single-block generation cache (see generated_block)

enum { TREE_OAK, TREE_BIRCH, TREE_SPRUCE, TREE_CHERRY };

// Salts so different features don't correlate.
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

static uint32_t isqrt32(uint32_t n) {
    uint32_t r = 0, b = 1u << 30;
    while (b > n) b >>= 2;
    while (b) {
        if (n >= r + b) { n -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return r;
}

static inline int32_t floordiv(int32_t a, int32_t b) {
    return a >= 0 ? a / b : -((-a + b - 1) / b);
}

static inline int iabs(int v) { return v < 0 ? -v : v; }

// ---------------- island layout ----------------
void world_init(uint32_t seed) {
    memset(&g_world, 0, sizeof(g_world));
    g_world.seed = seed;
    s_tmp_valid = false;
    uint32_t rng = seed;
#define RND() (rng = mix32(rng + 0x9E3779B9u))

    // Island 0 is the home island at the origin, always a meadow.
    island_t *home = &g_world.islands[0];
    home->x = 0; home->z = 0;
    home->r = ISLAND_R_MAX - 4;
    home->top = 128;
    home->depth = (uint8_t)(home->r + 10);
    home->biome = BIOME_PLAINS;
    int count = 1;

    static const uint8_t biome_cycle[] = {
        BIOME_FOREST, BIOME_DESERT, BIOME_SNOWY_PLAINS, BIOME_CHERRY_GROVE, BIOME_PLAINS
    };
    int biome_off = (int)(RND() % 5);

    for (int attempt = 0; attempt < 2000 && count < ISLAND_COUNT; attempt++) {
        int r = ISLAND_R_MIN + (int)(RND() % (ISLAND_R_MAX - ISLAND_R_MIN + 1));
        int spread = 70 + count * 30;
        if (spread > WORLD_LIMIT - 48) spread = WORLD_LIMIT - 48;
        int x = (int)(RND() % (uint32_t)(2 * spread + 1)) - spread;
        int z = (int)(RND() % (uint32_t)(2 * spread + 1)) - spread;

        // Must not overlap any island, and must be reasonably close to at least one
        // (so islands form a loose archipelago you can bridge between).
        bool ok = true, near = false;
        for (int i = 0; i < count; i++) {
            const island_t *o = &g_world.islands[i];
            int dx = x - o->x, dz = z - o->z;
            int d2 = dx * dx + dz * dz;
            int minsep = (r + o->r) * 5 / 4 + 8;
            int maxsep = (r + o->r) * 5 / 4 + 34;
            if (d2 < minsep * minsep) { ok = false; break; }
            if (d2 < maxsep * maxsep) near = true;
        }
        if (!ok || !near) continue;

        island_t *isl = &g_world.islands[count];
        isl->x = (int16_t)x;
        isl->z = (int16_t)z;
        isl->r = (uint8_t)r;
        isl->top = (int16_t)(ISLAND_Y_MIN + (int)(RND() % (ISLAND_Y_MAX - ISLAND_Y_MIN + 1)));
        isl->depth = (uint8_t)(r + 4 + (int)(RND() % (uint32_t)(r / 2 + 1)));
        isl->biome = biome_cycle[(count - 1 + biome_off) % 5];
        count++;
    }
    g_world.island_count = (uint8_t)count;
#undef RND

    g_world.spawn_x = 0;
    g_world.spawn_z = 0;
    g_world.spawn_y = 129;
    // Find the real surface at the origin.
    for (int y = WORLD_HEIGHT - 1; y > 0; y--) {
        uint16_t b = world_get_block(0, y, 0);
        if (b != B_AIR && b != B_SHORT_GRASS && b != B_DANDELION && b != B_POPPY &&
            b != B_AZURE_BLUET && b != B_CORNFLOWER) {
            g_world.spawn_y = y + 1;
            break;
        }
    }
}

// ---------------- columns ----------------
typedef struct {
    int16_t top, bot;
    uint8_t biome;
    uint8_t edge;   // 0 at island centre .. 255 at the rim
} column_t;

static bool column_at(int32_t x, int32_t z, column_t *c) {
    const uint32_t seed = g_world.seed;
    for (int i = 0; i < g_world.island_count; i++) {
        const island_t *isl = &g_world.islands[i];
        int32_t dx = x - isl->x, dz = z - isl->z;
        int32_t reach = isl->r + (isl->r >> 2) + 2;
        if (dx > reach || dx < -reach || dz > reach || dz < -reach) continue;

        int32_t d2 = dx * dx + dz * dz;
        // Irregular coastline: radius varies 0.75r .. 1.25r with noise.
        int e = (vnoise(seed + SALT_EDGE + (uint32_t)i * 7919u, x, z, 3) * 3 +
                 vnoise(seed + SALT_EDGE + (uint32_t)i * 104729u, x, z, 2)) >> 2;
        int32_t R16 = (int32_t)isl->r * (192 + (e >> 1)) / 16;   // radius in 1/16 blocks
        int32_t R2 = R16 * R16;
        if (d2 * 256 >= R2) continue;

        int32_t q = (d2 * 65536) / R2;                  // (d/R)^2, 0..255
        int32_t s = (int32_t)isqrt32((uint32_t)q << 8); // d/R, 0..255

        int hill = vnoise(seed + SALT_HILL, x, z, 4);
        int top = isl->top + (int)(((256 - q) * (isl->r / 5 + 1)) >> 8) + (hill - 128) / 48;

        int32_t f1 = 256 - s;
        int32_t f = ((f1 * f1 >> 8) + (256 - q)) >> 1;  // blend of cone and bowl
        int under = (int)((isl->depth * f) >> 8);
        int jag = (int)(hash2(seed + SALT_JAG, x, z) & 3);
        if (vnoise(seed + SALT_DRIP, x, z, 2) > 205) jag += 3;  // hanging drips
        int bot = top - 1 - under - jag;
        if (bot > top) bot = top;
        if (bot < 1) bot = 1;

        c->top = (int16_t)top;
        c->bot = (int16_t)bot;
        c->biome = isl->biome;
        c->edge = (uint8_t)(q > 255 ? 255 : q);
        return true;
    }
    return false;
}

static uint16_t terrain_block(int32_t x, int32_t y, int32_t z, int top, int bot, int biome) {
    int k = top - y;                 // depth below surface
    const uint32_t seed = g_world.seed;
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
    if (c->edge > 235) return B_AIR;
    uint32_t h = hash2(g_world.seed + SALT_DECOR, x, z);
    uint32_t r = h % 1000;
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
        if (r < 9 && c->edge < 200) {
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
    case TREE_BIRCH:  log = B_BIRCH_LOG;  leaves = B_BIRCH_LEAVES;  break;
    case TREE_SPRUCE: log = B_SPRUCE_LOG; leaves = B_SPRUCE_LEAVES; break;
    case TREE_CHERRY: log = B_CHERRY_LOG; leaves = B_CHERRY_LEAVES; break;
    default:          log = B_OAK_LOG;    leaves = B_OAK_LEAVES;    break;
    }
    if (dx == 0 && dz == 0 && dy >= 0 && dy < H) return log;
    int ax = iabs(dx), az = iabs(dz);
    switch (t->type) {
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

// ---------------- chunk generation ----------------
void chunkgen_prepare(chunkgen_t *g, int32_t cx, int32_t cz) {
    const uint32_t seed = g_world.seed;
    g->cx = cx; g->cz = cz;
    g->min_y = 32767; g->max_y = -1;
    g->tree_count = 0;
    g->edit_count = 0;
    g->chunk_biome = BIOME_PLAINS;
    int32_t x0 = cx * 16, z0 = cz * 16;

    // Biome for the whole chunk: nearest island centre.
    int32_t best = 0x7FFFFFFF;
    bool any_island_near = false;
    for (int i = 0; i < g_world.island_count; i++) {
        const island_t *isl = &g_world.islands[i];
        int32_t dx = x0 + 8 - isl->x, dz = z0 + 8 - isl->z;
        int32_t d2 = dx * dx + dz * dz;
        if (d2 < best) { best = d2; g->chunk_biome = isl->biome; }
        int32_t reach = isl->r + (isl->r >> 2) + 2 + 3 + 12;  // + tree margin + half chunk
        if (dx > -reach && dx < reach && dz > -reach && dz < reach) any_island_near = true;
    }

    for (int i = 0; i < 256; i++) { g->top[i] = -1; g->bot[i] = 0; g->biome[i] = g->chunk_biome; }

    if (any_island_near) {
        for (int lz = 0; lz < 16; lz++) {
            for (int lx = 0; lx < 16; lx++) {
                column_t c;
                if (!column_at(x0 + lx, z0 + lz, &c)) continue;
                int i = lz * 16 + lx;
                g->top[i] = c.top; g->bot[i] = c.bot; g->biome[i] = c.biome;
                if (c.bot < g->min_y) g->min_y = c.bot;
                if (c.top + 3 > g->max_y) g->max_y = (int16_t)(c.top + 3);  // decor up to 3 high
            }
        }

        // Trees: one candidate per 7x7 cell, jittered; canopy reaches 3 blocks.
        const int CS = 7;
        for (int32_t gz = floordiv(z0 - 3, CS); gz <= floordiv(z0 + 18, CS); gz++) {
            for (int32_t gx = floordiv(x0 - 3, CS); gx <= floordiv(x0 + 18, CS); gx++) {
                uint32_t h = hash2(seed + SALT_TREE, gx, gz);
                int32_t tx = gx * CS + 1 + (int32_t)(h % 5);
                int32_t tz = gz * CS + 1 + (int32_t)((h >> 8) % 5);
                if (tx < x0 - 3 || tx > x0 + 18 || tz < z0 - 3 || tz > z0 + 18) continue;
                if (tx * tx + tz * tz < 25) continue;      // keep spawn clear
                column_t c;
                if (!column_at(tx, tz, &c) || c.edge > 170) continue;
                int chance = 0, type = TREE_OAK, height = 4;
                uint32_t pick = (h >> 16) % 100;
                switch (c.biome) {
                case BIOME_PLAINS:       chance = 22; type = TREE_OAK;    height = 4; break;
                case BIOME_FOREST:       chance = 85; type = (h >> 28) & 1 ? TREE_BIRCH : TREE_OAK; height = 5; break;
                case BIOME_SNOWY_PLAINS: chance = 45; type = TREE_SPRUCE; height = 6; break;
                case BIOME_CHERRY_GROVE: chance = 50; type = TREE_CHERRY; height = 4; break;
                default: chance = 0; break;
                }
                if ((int)pick >= chance) continue;
                if (g->tree_count >= CG_MAX_TREES) continue;
                tree_t *t = &g->trees[g->tree_count++];
                t->lx = (int8_t)(tx - x0);
                t->lz = (int8_t)(tz - z0);
                t->y = (int16_t)(c.top + 1);
                t->type = (uint8_t)type;
                t->height = (uint8_t)(height + (int)((h >> 24) % 3));
                t->var = (uint8_t)(h >> 4);
                if (t->y < g->min_y) g->min_y = t->y;
                if (t->y + t->height + 2 > g->max_y) g->max_y = (int16_t)(t->y + t->height + 2);
            }
        }
    }

    for (int i = 0; i < g_change_count && g->edit_count < CG_MAX_EDITS; i++) {
        const block_change_t *ch = &g_changes[i];
        if ((ch->x >> 4) != cx || (ch->z >> 4) != cz) continue;
        g->edits[g->edit_count++] = (uint16_t)i;
        if (ch->y < g->min_y) g->min_y = ch->y;
        if (ch->y > g->max_y) g->max_y = ch->y;
    }
}

bool chunkgen_section_maybe_nonempty(const chunkgen_t *g, int sy) {
    int y0 = WORLD_MIN_Y + sy * 16;
    return g->max_y >= y0 && g->min_y <= y0 + 15;
}

// Generated block (no edits) at local column (lx, lz), world y.
static uint16_t gen_block(const chunkgen_t *g, int lx, int32_t y, int lz) {
    int i = lz * 16 + lx;
    int top = g->top[i];
    int32_t x = g->cx * 16 + lx, z = g->cz * 16 + lz;
    if (top >= 0 && y <= top && y >= g->bot[i])
        return terrain_block(x, y, z, top, g->bot[i], g->biome[i]);

    for (int t = 0; t < g->tree_count; t++) {
        const tree_t *tr = &g->trees[t];
        int dx = lx - tr->lx, dz = lz - tr->lz, dy = y - tr->y;
        if (dx < -3 || dx > 3 || dz < -3 || dz > 3 || dy < 0 || dy > tr->height + 2) continue;
        uint16_t b = tree_block(tr, dx, dy, dz, hash3(g_world.seed + SALT_LEAF, x, y, z));
        if (b != B_AIR) return b;
    }

    if (top >= 0 && y > top && y <= top + 3) {
        column_t c = { (int16_t)top, g->bot[i], g->biome[i], 0 };
        // Recompute edge cheaply: decorations avoid the rim using the column's edge value.
        column_t full;
        if (column_at(x, z, &full)) c.edge = full.edge;
        // No decor directly under a trunk.
        for (int t = 0; t < g->tree_count; t++)
            if (g->trees[t].lx == lx && g->trees[t].lz == lz) return B_AIR;
        return decor_block(x, z, y - top, &c);
    }
    return B_AIR;
}

void chunkgen_fill_section(const chunkgen_t *g, int sy, uint16_t *out) {
    memset(out, 0, 4096 * sizeof(uint16_t));
    if (!chunkgen_section_maybe_nonempty(g, sy)) return;
    int32_t y0 = WORLD_MIN_Y + sy * 16;
    for (int lz = 0; lz < 16; lz++) {
        for (int lx = 0; lx < 16; lx++) {
            int i = lz * 16 + lx;
            int top = g->top[i];
            // Fast path: columns without terrain only need tree checks.
            for (int ly = 0; ly < 16; ly++) {
                int32_t y = y0 + ly;
                if (y < g->min_y || y > g->max_y) continue;
                if (top < 0 && g->tree_count == 0) break;
                out[(ly * 16 + lz) * 16 + lx] = gen_block(g, lx, y, lz);
            }
        }
    }
    for (int e = 0; e < g->edit_count; e++) {
        const block_change_t *ch = &g_changes[g->edits[e]];
        int32_t ly = ch->y - y0;
        if (ly < 0 || ly > 15) continue;
        out[(ly * 16 + (ch->z & 15)) * 16 + (ch->x & 15)] = ch->state;
    }
}

// ---------------- single-block access & edits ----------------
static chunkgen_t s_tmp_gen;

static uint16_t generated_block(int32_t x, int32_t y, int32_t z) {
    if (y < WORLD_MIN_Y || y >= WORLD_MIN_Y + WORLD_HEIGHT) return B_AIR;
    chunkgen_t *g = &s_tmp_gen;
    int32_t cx = x >> 4, cz = z >> 4;
    // Prepare once per chunk; edits aren't needed for generated state.
    if (!s_tmp_valid || g->cx != cx || g->cz != cz) {
        s_tmp_valid = true;
        int saved = g_change_count;
        g_change_count = 0;
        chunkgen_prepare(g, cx, cz);
        g_change_count = saved;
    }
    return gen_block(g, x & 15, y, z & 15);
}

uint16_t world_get_block(int32_t x, int32_t y, int32_t z) {
    for (int i = 0; i < g_change_count; i++) {
        const block_change_t *ch = &g_changes[i];
        if (ch->x == x && ch->y == y && ch->z == z) return ch->state;
    }
    return generated_block(x, y, z);
}

bool world_set_block(int32_t x, int32_t y, int32_t z, uint16_t state) {
    if (y < WORLD_MIN_Y || y >= WORLD_MIN_Y + WORLD_HEIGHT) return false;
    if (x < -32768 || x > 32767 || z < -32768 || z > 32767) return false;
    bool same_as_gen = generated_block(x, y, z) == state;
    for (int i = 0; i < g_change_count; i++) {
        block_change_t *ch = &g_changes[i];
        if (ch->x == x && ch->y == y && ch->z == z) {
            if (same_as_gen) g_changes[i] = g_changes[--g_change_count];  // back to generated
            else ch->state = state;
            return true;
        }
    }
    if (same_as_gen) return true;
    if (g_change_count >= MAX_BLOCK_CHANGES) return false;
    g_changes[g_change_count++] = (block_change_t){ (int16_t)x, (int16_t)y, (int16_t)z, state };
    return true;
}
