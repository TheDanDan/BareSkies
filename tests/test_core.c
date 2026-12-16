#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Exercise the private writers without changing the firmware's public API.
#include "../src/chunk.c"
#include "edits.h"
#include "gen_survival.h"

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #expr); \
    exit(EXIT_FAILURE); \
} } while (0)

static uint8_t capture[16384];
static int captured;

bool net_send(int conn, const void *data, int len) {
    (void)conn;
    CHECK(len >= 0 && len <= (int)sizeof capture - captured);
    memcpy(capture + captured, data, len);
    captured += len;
    return true;
}

uint32_t net_micros(void) { return 0; }

static void check_long(int b, int l, uint64_t expected) {
    out_t out = {.buf = s_stage, .cap = (int)sizeof s_stage, .ok = true};
    captured = 0;
    int count, offset;
    if (b == HM_BPE) {
        for (int i = 0; i < 256; ++i) s_heights[i] = (37*i + 3) % 257;
        write_heightmaps(&out);
        count = HM_LONGS;
        offset = 3; // number of maps, type, number of longs
    } else {
        CHECK((4 <= b && b <= 8) || b == MC_DIRECT_BPE);
        int direct = b == MC_DIRECT_BPE;
        int limit = direct ? MC_MAX_STATE_ID + 1 : 1 << b;
        for (int i = 0; i < 256; ++i) s_pal[i] = i;
        int nonair = 0;
        for (int i = 0; i < 4096; ++i) {
            s_sec[i] = (37*i + 3) % limit;
            nonair += s_sec[i] != 0;
        }
        secmeta_t m;
        meta_for(&m, direct ? 257 : limit, nonair, s_pal, 0);
        CHECK(m.bpe == b);
        write_section(&out, &m, s_sec, s_pal, 0);
        CHECK(captured + out.n == m.size);
        count = longs_for(b);
        offset = m.size - 2 - 8*count; // trailing single-valued biome
    }
    out_flush(&out);
    CHECK(l >= 0 && l < count && offset >= 0 && offset + 8*count <= captured);
    rbuf_t r;
    rb_init(&r, capture + offset + 8*l, 8);
    CHECK((uint64_t)rb_i64(&r) == expected && !r.err);
}

static void check_varint(int32_t v, const uint8_t *expected, int length) {
    uint8_t bytes[5];
    int n = varint_put(bytes, v);
    CHECK(n >= 1 && n <= 5 && n == varint_size(v));
    if (expected) CHECK(n == length && !memcmp(bytes, expected, n));
    int32_t decoded;
    for (int i = 0; i < n; ++i)
        CHECK(varint_try_decode(bytes, i, &decoded) == 0);
    CHECK(varint_try_decode(bytes, n, &decoded) == n && decoded == v);
}

static void check_position(int32_t x, int32_t y, int32_t z, const uint64_t *expected) {
    uint8_t bytes[8];
    wbuf_t w;
    wb_init(&w, bytes, 8);
    wb_position(&w, x, y, z);
    CHECK(w.len == 8 && !w.overflow);
    if (expected) {
        for (int i = 0; i < 8; ++i)
            CHECK(bytes[i] == (uint8_t)(*expected >> (56 - 8*i)));
    }
    rbuf_t r;
    int32_t a, b, c;
    rb_init(&r, bytes, 8);
    rb_position(&r, &a, &b, &c);
    CHECK(!r.err && r.pos == 8 && a == x && b == y && c == z);
}

static void strings(void) {
    uint8_t buf[64];
    wbuf_t w;
    rbuf_t r;
    char out[5];
    static const uint8_t wide[] = {0x80, 0x80, 0x80, 0x80, 0x10};
    rb_init(&r, wide, sizeof wide);
    rb_string(&r, out, sizeof out);
    CHECK(r.err);
    rb_init(&r, buf, sizeof buf);
    rb_skip(&r, -1);
    CHECK(r.err && r.pos == 0);
    for (int i = 0; i < 2; i++) {
        wb_init(&w, buf, sizeof buf);
        wb_varint(&w, i ? INT32_MAX : -1);
        rb_init(&r, buf, w.len);
        rb_string(&r, out, sizeof out);
        CHECK(r.err && r.pos == w.len);
    }
    wb_init(&w, buf, sizeof buf);
    wb_text(&w, "hi \xf0\x9f\x98\x80");
    CHECK(w.len == 12 && !memcmp(buf, "\x08\x00\x09hi \xed\xa0\xbd\xed\xb8\x80", 12));
    wb_init(&w, buf, sizeof buf);
    wb_text_n(&w, "a\0b", 3);
    CHECK(w.len == 7 && !memcmp(buf, "\x08\x00\x04" "a\xc0\x80" "b", 7));
    const char *bad[] = {"\xc0\x80", "\xed\xa0\x80", "\xf4\x90\x80\x80", "\xf0\x9f", "\x80"};
    for (int i = 0; i < 5; ++i) {
        wb_init(&w, buf, sizeof buf);
        wb_text(&w, bad[i]);
        CHECK(w.overflow);
    }
    wb_init(&w, buf, sizeof buf);
    wb_string(&w, "hi \xf0\x9f\x98\x80");
    rb_init(&r, buf, w.len);
    CHECK(rb_string(&r, out, sizeof out) == 3 && !strcmp(out, "hi ") && r.pos == w.len);
}

static void vectors(const char *path) {
    FILE *f = fopen(path, "r");
    CHECK(f);
    char kind;
    int nv = 0, np = 0, nl = 0, nd = 0;
    while (fscanf(f, " %c", &kind) == 1) {
        uint64_t word;
        if (kind == 'D') {
            int bits, max;
            CHECK(fscanf(f, "%d%d", &bits, &max) == 2);
            CHECK(bits == MC_DIRECT_BPE && max == MC_MAX_STATE_ID);
            ++nd;
        } else if (kind == 'V') {
            uint32_t v;
            int n;
            uint8_t bytes[5];
            CHECK(fscanf(f, "%" SCNu32 "%d", &v, &n) == 2 && n >= 1 && n <= 5);
            for (int i = 0; i < n; ++i) {
                int byte;
                CHECK(fscanf(f, "%d", &byte) == 1 && byte >= 0 && byte <= 255);
                bytes[i] = (uint8_t)byte;
            }
            check_varint((int32_t)v, bytes, n);
            ++nv;
        } else if (kind == 'P') {
            int32_t x, y, z;
            CHECK(fscanf(f, "%" SCNd32 "%" SCNd32 "%" SCNd32 "%" SCNu64,
                         &x, &y, &z, &word) == 4);
            check_position(x, y, z, &word);
            ++np;
        } else {
            int b, l;
            CHECK(kind == 'L' && fscanf(f, "%d%d%" SCNu64, &b, &l, &word) == 3);
            check_long(b, l, word);
            ++nl;
        }
    }
    CHECK(feof(f) && !ferror(f) && nv == 15 && np == 5 && nl == 14 && nd == 1);
    fclose(f);
}

static uint32_t random32(void) {
    static uint32_t x = 0x12345678;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x;
}

static void generate(int cx, int cz, uint16_t *blocks) {
    chunkgen_t g;
    chunkgen_prepare(&g, cx, cz);
    for (int sy = 0; sy < WORLD_SECTIONS; ++sy)
        chunkgen_fill_section(&g, sy, blocks + 4096*sy);
}

// Probe actual blocks from beyond the coast, including outlying satellites.
static int edge_distance(const island_t *a, int dx, int dz, int *eye) {
    for (int k = a->reach; k >= 0; --k) {
        int x = a->x + dx * k, z = a->z + dz * k;
        if (world_get_block(x, a->top, z) == B_AIR) continue;
        for (int y = a->top; y <= a->top + 48; ++y) {
            switch (world_get_block(x, y, z)) {
            case B_CRIMSON_NYLIUM: case B_WARPED_NYLIUM: case B_SOUL_SAND: case B_SOUL_SOIL:
                if (world_get_block(x, y + 1, z) == B_SOUL_SOIL ||
                    world_get_block(x, y + 1, z) == B_SOUL_SAND ||
                    world_get_block(x, y + 1, z) == B_CRIMSON_NYLIUM ||
                    world_get_block(x, y + 1, z) == B_WARPED_NYLIUM) continue;
                *eye = y + 2;
                return k;
            case B_BLACKSTONE: case B_BASALT: case B_MAGMA_BLOCK:
                if (world_get_block(x, y + 1, z) == B_BLACKSTONE ||
                    world_get_block(x, y + 1, z) == B_BASALT ||
                    world_get_block(x, y + 1, z) == B_MAGMA_BLOCK ||
                    world_get_block(x, y + 1, z) == B_NETHERRACK) continue;
                if (a->biome != BIOME_EMBER_ISLE || g_world.phase[a - g_world.islands]) continue;
                *eye = y + 2;
                return k;
            case B_GRASS: case B_GRASS_SNOWY: case B_SAND: case B_RED_SAND:
            case B_MYCELIUM: case B_MOSS_BLOCK: case B_SNOW_BLOCK:
            case B_COARSE_DIRT: case B_PODZOL: case B_AMETHYST:
                if (world_get_block(x, y + 1, z) == B_SAND ||
                    world_get_block(x, y + 1, z) == B_AMETHYST) continue;
                *eye = y + 2;
                return k;
            }
        }
        CHECK(false);
    }
    CHECK(false);
    return 0;
}

static void check_link(const island_t *a, const island_t *b) {
    int dx = b->x - a->x, dz = b->z - a->z;
    CHECK((dx == 0) != (dz == 0));
    CHECK(abs(a->top - b->top) <= 16);
    int dist = abs(dx) + abs(dz);
    dx /= dist;
    dz /= dist;
    int y1, y2;
    int start = edge_distance(a, dx, dz, &y1);
    int end = dist - edge_distance(b, -dx, -dz, &y2);
    int gap = end - start - 1;
    if (gap < 8 || gap > 52 || abs(y1 - y2) > 16)
        fprintf(stderr, "seed %u link %td to %td gap %d eyes %d %d bases %d %d biomes %d %d\n",
                g_world.seed, a-g_world.islands, b-g_world.islands, gap, y1, y2, a->top, b->top, a->biome, b->biome);
    CHECK((VIEW_RADIUS - 1) * 16 >= 64);
    CHECK(gap >= 8 && gap <= 52 && abs(y1 - y2) <= 16);
    for (int k = start; k <= end; ++k) {
        int y = y1 + (y2 - y1) * (k - start) / (end - start);
        int state = world_get_block(a->x + dx*k, y, a->z + dz*k);
        if (state != B_AIR)
            fprintf(stderr, "seed %u link %td to %td, k=%d [%d,%d], y=%d [%d,%d], state=%d\n",
                    g_world.seed, a-g_world.islands, b-g_world.islands, k, start, end, y, y1, y2, state);
        CHECK(state == B_AIR);
    }
}

static void check_layout(void) {
    CHECK(g_world.island_count == ISLAND_COUNT);
    CHECK(g_world.islands[0].biome == BIOME_FOREST);
    CHECK(!g_world.islands[0].x && !g_world.islands[0].z);
    CHECK(!g_world.spawn_x && !g_world.spawn_z);
    int y = g_world.spawn_y;
    CHECK(world_get_block(0, y - 1, 0) == B_GRASS);
    CHECK(world_get_block(0, y, 0) == B_AIR && world_get_block(0, y + 1, 0) == B_AIR);
    bool oak = false;
    for (int h = y - 4; h <= y + 4; ++h) oak |= world_get_block(5, h, 0) == B_OAK_LOG;
    CHECK(oak);
    bool reached[ISLAND_COUNT] = {true};
    for (int i = 0; i < ISLAND_COUNT; ++i) {
        const island_t *a = &g_world.islands[i];
        CHECK(g_world.phase[i] == 0);
        CHECK(a->top == 112 || a->top == 128 || a->top == 144);
        CHECK(a->lobe_count >= 2 && a->lobe_count <= MAX_LOBES);
        CHECK(abs(a->x) + a->reach <= WORLD_LIMIT && abs(a->z) + a->reach <= WORLD_LIMIT);
        for (int j = 0; j < a->lobe_count; ++j) {
            const lobe_t *l = &a->lobes[j];
            CHECK(l->radius >= 4 && l->inv_r2 > 0);
            int r = l->radius + (a->r >= 16 ? 4 : 2);
            CHECK(abs(l->dx) + r <= a->reach && abs(l->dz) + r <= a->reach);
            // Longer spines overlap the previous disc along the arm.
            bool connected = j == 0;
            for (int k = 0; k < j; ++k) {
                const lobe_t *b = &a->lobes[k];
                int dx = l->dx - b->dx, dz = l->dz - b->dz, sum = l->radius + b->radius;
                connected |= dx*dx + dz*dz < sum*sum;
            }
            CHECK(connected);
        }
        for (int j = 0; j < i; ++j) {
            const island_t *b = &g_world.islands[j];
            int sep = a->reach + b->reach + 9;
            CHECK(abs(a->x - b->x) >= sep || abs(a->z - b->z) >= sep);
        }
        if (i) {
            CHECK(a->parent < i && reached[a->parent]);
            check_link(&g_world.islands[a->parent], a);
            reached[i] = true;
        }
    }
}

// Measure the real coasts, not the placement bounds. Also sample full
// sections to catch biomes with missing trees, decorations or height range.
static void check_distribution(void) {
    int typical = 0, large = 0, widest = 0, interior = 0, pits = 0, bumps = 0, fallback = 0;
    static bool seen[MC_BIOME_COUNT][MC_MAX_STATE_ID + 1];
    bool shapes[SHAPE_COUNT] = {false};
    for (int seed = 0; seed < 100; ++seed) {
        world_init(seed);
        fallback += g_world.islands[0].lobe_count == 3;
        unsigned biomes = 0;
        for (int i = 0; i < ISLAND_COUNT; ++i) {
            const island_t *a = &g_world.islands[i];
            CHECK(a->biome < MC_BIOME_COUNT && a->shape < SHAPE_COUNT);
            biomes |= 1u << a->biome;
            shapes[a->shape] = true;
            int x0 = WORLD_LIMIT, z0 = WORLD_LIMIT, x1 = -WORLD_LIMIT, z1 = -WORLD_LIMIT;
            int high = 0, pond = 0;
            int carved = 0;
            uint8_t heights[256][256] = {{0}};
            for (int cz = (a->z - a->reach) >> 4; cz <= (a->z + a->reach) >> 4; ++cz) {
                for (int cx = (a->x - a->reach) >> 4; cx <= (a->x + a->reach) >> 4; ++cx) {
                    chunkgen_t g;
                    chunkgen_prepare(&g, cx, cz);
                    for (int k = 0; k < 256; ++k) {
                        if (g.top[k] < 0 || g.biome[k] != a->biome) continue;
                        int x = cx * 16 + (k & 15), z = cz * 16 + (k >> 4);
                        if (x < x0) x0 = x;
                        if (x > x1) x1 = x;
                        if (z < z0) z0 = z;
                        if (z > z1) z1 = z;
                        if (g.top[k] - a->top > high) high = g.top[k] - a->top;
                        int ix = x-a->x+128, iz = z-a->z+128;
                        CHECK(ix > 0 && ix < 255 && iz > 0 && iz < 255);
                        heights[iz][ix] = g.top[k];
                        if (g.cave[k]) {
                            for (int dy = 0; dy < 4; ++dy) {
                                int b = world_get_block(x, g.top[k]-dy, z);
                                CHECK(b != B_AIR && b != B_AMETHYST);
                            }
                            if (g.cave[k] & 7) {
                                int mid = a->top - 7 + ((g.cave[k] >> 3) & 3);
                                CHECK(world_get_block(x, mid, z) == B_AIR);
                                ++carved;
                            }
                        }
                        if (g.water[k]) {
                            int y = g.top[k];
                            CHECK(y == a->top + 4);
                            for (int dy = 0; dy < g.water[k]; ++dy) {
                                CHECK(world_get_block(x, y-dy, z) == B_WATER);
                                for (int d = -1; d <= 1; d += 2) {
                                    CHECK(world_get_block(x+d, y-dy, z) != B_AIR);
                                    CHECK(world_get_block(x, y-dy, z+d) != B_AIR);
                                }
                            }
                            CHECK(world_get_block(x, y-g.water[k], z) == B_CLAY);
                        }
                        pond += g.water[k] != 0;
                    }
                    if (seed >= 8) continue;
                    for (int sy = 0; sy < WORLD_SECTIONS; ++sy) {
                        if (!chunkgen_section_maybe_nonempty(&g, sy)) continue;
                        uint16_t sec[4096];
                        chunkgen_fill_section(&g, sy, sec);
                        for (int k = 0; k < 4096; ++k) {
                            CHECK(sec[k] <= MC_MAX_STATE_ID);
                            if (sec[k]) {
                                CHECK(g.top[k & 255] >= 0);
                                int biome = g.biome[k & 255];
                                if (biome == BIOME_FOREST) {
                                    CHECK(sec[k] != B_CRAFTING_TABLE && sec[k] != B_STONE_BRICKS);
                                    CHECK(sec[k] != B_MOSSY_STONE_BRICKS && sec[k] != B_SEA_LANTERN);
                                }
                                seen[biome][sec[k]] = true;
                            }
                        }
                    }
                }
            }
            CHECK(carved >= 20);
            for (int z = 1; z < 255; ++z) for (int x = 1; x < 255; ++x) {
                int y = heights[z][x];
                int lo = 256, hi = 0;
                int adj[] = {heights[z-1][x], heights[z+1][x], heights[z][x-1], heights[z][x+1]};
                for (int d = 0; d < 4; ++d) {
                    if (adj[d] < lo) lo = adj[d];
                    if (adj[d] > hi) hi = adj[d];
                }
                if (!y) {
                    CHECK(!lo); // no single-column shafts through the footprint
                    continue;
                }
                if (lo) {
                    if (a->shape != MESA && a->shape != SPIRES)
                        CHECK(y - lo <= 1 && hi - y <= 1);
                    ++interior;
                    pits += y < lo;
                    bumps += y > hi;
                }
            }
            int span = 1 + (x1 - x0 > z1 - z0 ? x1 - x0 : z1 - z0);
            if (span > widest) widest = span;
            typical += span >= 40 && span <= 90;
            large += span >= 100;
            CHECK(span >= 32 && span <= 132);
            if (a->shape == PLATEAU) CHECK(pond >= 8);
            if (a->shape == MESA || a->shape == SPIRES) CHECK(high >= 16);
        }
        CHECK(biomes == (1u << MC_BIOME_COUNT) - 1);
    }
    printf("100 seeds: %d typical, %d large, max %d, %d interior, %d pits, %d bumps, %d fallback layouts\n",
           typical, large, widest, interior, pits, bumps, fallback);
    CHECK(typical > 75 * ISLAND_COUNT && large >= 40 && widest >= 112);
    CHECK(interior > 1000000 && pits == 0 && bumps == 0 && fallback < 5);
    for (int i = 0; i < SHAPE_COUNT; ++i) CHECK(shapes[i]);
    CHECK(seen[BIOME_FOREST][B_AMETHYST] && seen[BIOME_FOREST][B_CALCITE]);
    CHECK(seen[BIOME_SKY_MEADOW][B_JUNGLE_LOG] && seen[BIOME_SKY_MEADOW][B_SAND]);
    CHECK(seen[BIOME_CLOUD_SEA][B_WHITE_WOOL] && seen[BIOME_CLOUD_SEA][B_SNOW_BLOCK]);
    CHECK(seen[BIOME_SUNLIT_HIGHLANDS][B_OAK_LEAVES] && seen[BIOME_SUNLIT_HIGHLANDS][B_CALCITE]);
    CHECK(seen[BIOME_WORLD_TREE][B_DARK_OAK_LOG] && seen[BIOME_WORLD_TREE][B_PODZOL]);
    CHECK(seen[BIOME_SKY_RUINS][B_STONE_BRICKS] && seen[BIOME_SKY_RUINS][B_MOSSY_STONE_BRICKS]);
    CHECK(seen[BIOME_BADLANDS][B_RED_SAND] && seen[BIOME_BADLANDS][B_WHITE_TERRACOTTA]);
    CHECK(seen[BIOME_EMBER_ISLE][B_MAGMA_BLOCK] && seen[BIOME_EMBER_ISLE][B_BASALT]);
    CHECK(seen[BIOME_CRYSTAL_GROVE][B_SEA_LANTERN] && seen[BIOME_CRYSTAL_GROVE][B_PURPLE_STAINED_GLASS]);
    CHECK(seen[BIOME_MUSHROOM_FIELDS][B_MYCELIUM] && seen[BIOME_MUSHROOM_FIELDS][B_MUSHROOM_STEM]);
    CHECK(seen[BIOME_LUSH_CAVES][B_MOSS_BLOCK] && seen[BIOME_LUSH_CAVES][B_FLOWERING_AZALEA]);
    CHECK(seen[BIOME_LUSH_CAVES][B_AZALEA] && seen[BIOME_LUSH_CAVES][B_WATER]);
    CHECK(seen[BIOME_ICE_SPIKES][B_PACKED_ICE] && seen[BIOME_ICE_SPIKES][B_SNOW_BLOCK]);
}

static void check_layouts(void) {
    for (uint32_t seed = 0; seed < 10000; ++seed) {
        world_init(seed);
        check_layout();
        world_t saved;
        memcpy(&saved, &g_world, sizeof saved);
        world_init(seed);
        CHECK(!memcmp(&saved, &g_world, sizeof saved));
    }
    world_init_fallback(WORLD_SEED);
    check_layout();
    CHECK(g_world.islands[1].x == 74);
    for (int i = 0; i < ISLAND_COUNT; ++i) {
        const island_t *a = &g_world.islands[i];
        if (a->shape == PLATEAU)
            CHECK(world_get_block(a->x + a->r / 2, a->top + 4, a->z) == B_WATER);
    }
}

static void compare_points(int cx, int cz) {
    chunkgen_t g;
    uint16_t sec[4096];
    chunkgen_prepare(&g, cx, cz);
    for (int sy = 0; sy < WORLD_SECTIONS; ++sy) {
        chunkgen_fill_section(&g, sy, sec);
        for (int j = 0; j < 4096; ++j) {
            int x = cx*16 + (j & 15), z = cz*16 + ((j >> 4) & 15);
            int y = WORLD_MIN_Y + sy*16 + (j >> 8);
            CHECK(sec[j] == world_get_block(x, y, z));
        }
    }
}

static void check_phases(void) {
    const uint32_t seeds[] = {0, 37, WORLD_SEED, UINT32_MAX};
    for (size_t s = 0; s < sizeof seeds / sizeof seeds[0]; ++s) {
        world_init(seeds[s]);
        for (int i = 0; i < ISLAND_COUNT; ++i) {
            const island_t *a = &g_world.islands[i];
            int cx = a->x >> 4, cz = a->z >> 4;
            // Flip one island in a mixed world. Include every chunk touching
            // its bounding box, even empty corners and neighbouring coasts.
            compare_points(cx, cz);
            // Include a satellite, where the spires, large crowns and
            // high terraces exceed the old vertical sampling bounds.
            const lobe_t *tip = &a->lobes[a->lobe_count - 1];
            compare_points((a->x + tip->dx) >> 4, (a->z + tip->dz) >> 4);
            int px = a->x + a->peak_x, pz = a->z + a->peak_z;
            compare_points(px >> 4, pz >> 4);
            for (int z = (a->z - a->reach) >> 4; z <= (a->z + a->reach) >> 4; ++z) {
                for (int x = (a->x - a->reach) >> 4; x <= (a->x + a->reach) >> 4; ++x) {
                    chunkgen_t before, after;
                    g_world.phase[i] = 0;
                    chunkgen_prepare(&before, x, z);
                    g_world.phase[i] = 1;
                    chunkgen_prepare(&after, x, z);
                    CHECK(!memcmp(before.top, after.top, sizeof before.top));
                }
            }
            int top = a->top + ISLAND_LANDING_RISE;
            CHECK(world_get_block(px, a->top - 5, pz) != B_AIR);
            int block = world_get_block(a->x, top, a->z);
            CHECK(block == B_SOUL_SAND || block == B_SOUL_SOIL ||
                  block == B_CRIMSON_NYLIUM || block == B_WARPED_NYLIUM);
            compare_points(cx, cz);
            compare_points(cx - 1, cz - 1);
            if (i) check_link(&g_world.islands[a->parent], a);
        }
        static uint16_t first[WORLD_SECTIONS*4096], replay[WORLD_SECTIONS*4096];
        generate(0, 0, first);
        world_init(seeds[s]);
        memset(g_world.phase, 1, sizeof g_world.phase);
        generate(0, 0, replay);
        CHECK(!memcmp(first, replay, sizeof first));
    }
}

static void check_world(void) {
    static uint16_t a[WORLD_SECTIONS*4096], b[WORLD_SECTIONS*4096];
    const int coords[][2] = {{0,0}, {-1,-1}, {1,0}, {-3,4}, {7,-8}};
    for (size_t i = 0; i < sizeof coords / sizeof coords[0]; ++i) {
        memset(b, 0xff, sizeof b);
        world_init(WORLD_SEED);
        generate(coords[i][0], coords[i][1], a);
        world_init(WORLD_SEED);
        generate(coords[i][0], coords[i][1], b);
        CHECK(!memcmp(a, b, sizeof a));
    }
    int y = g_world.spawn_y - 1;
    uint16_t original = world_get_block(0, y, 0);
    CHECK(original != 0 && edits_count() == 0);
    CHECK(world_set_block(0, y, 0, 0));
    CHECK(world_get_block(0, y, 0) == 0 && edits_count() == 1);
    CHECK(world_set_block(0, y, 0, original));
    CHECK(world_get_block(0, y, 0) == original && edits_count() == 0);
    // Fill the table (spread over chunks, more than any old per-chunk cap) until it refuses.
    for (int i = 0; i <= EDIT_MAX_RECORDS; ++i) {
        int x = (i % 64) - 32, z = (i / 64) % 64 - 32, yy = 200 + i / 4096;
        uint16_t old = world_get_block(x, yy, z);
        bool room = i < EDIT_MAX_RECORDS;
        CHECK(world_set_block(x, yy, z, (uint16_t)(old ^ 1)) == room);
        CHECK(world_get_block(x, yy, z) == (room ? (uint16_t)(old ^ 1) : old));
    }
    CHECK(edits_count() == EDIT_MAX_RECORDS && edits_valid());
    edits_clear();
    // Regression: the old store silently dropped edits beyond 256 per chunk in chunk sends.
    for (int i = 0; i < 400; ++i) CHECK(world_set_block(i & 15, 210 + i / 256, (i >> 4) & 15, B_GLOWSTONE));
    static chunkgen_t g; static uint16_t sec[4096];
    chunkgen_prepare(&g, 0, 0);
    int found = 0;
    for (int sy = 0; sy < WORLD_SECTIONS; ++sy) {
        chunkgen_fill_section(&g, sy, sec);
        for (int i = 0; i < 4096; ++i) found += sec[i] == B_GLOWSTONE;
    }
    CHECK(found == 400);
    edits_clear();
}

// Randomized differential test of the edit store against a naive reference table.
static void check_edits(void) {
    enum { N = 3000 };
    static int32_t rx[N], ry[N], rz[N]; static int rs[N]; int rn = 0;
    edits_clear();
    for (int step = 0; step < 200000; ++step) {
        int32_t x = (int32_t)(random32() % 96) - 48, y = (int32_t)(random32() % 6) + 100, z = (int32_t)(random32() % 96) - 48;
        if (random32() % 7 == 0) { x = (int32_t)(random32() % 4096) - 2048; z = (int32_t)(random32() % 4096) - 2048; }
        int ref = -1, ri = -1;
        for (int i = 0; i < rn; ++i) if (rx[i] == x && ry[i] == y && rz[i] == z) { ref = rs[i]; ri = i; break; }
        CHECK(edits_get(x, y, z) == ref);
        uint32_t op = random32() % 3;
        if (op < 2) {
            uint16_t st = (uint16_t)(random32() & 0x7FFF);
            if (ri < 0 && rn >= N) continue;
            bool must_fit = ri >= 0 || (edits_count() < EDIT_MAX_RECORDS && g_edit_dir_n < EDIT_MAX_CHUNKS);
            bool ok = edits_put(x, y, z, st);
            CHECK(ok || !must_fit);
            if (ok) { if (ri >= 0) rs[ri] = st; else { rx[rn] = x; ry[rn] = y; rz[rn] = z; rs[rn] = st; rn++; } }
        } else if (ri >= 0) {
            edits_remove(x, y, z);
            rn--; rx[ri] = rx[rn]; ry[ri] = ry[rn]; rz[ri] = rz[rn]; rs[ri] = rs[rn];
        }
        CHECK(edits_count() == rn);
        if (step % 997 == 0) CHECK(edits_valid());
    }
    CHECK(edits_valid());
    // Chunk ranges are sorted by y and cover exactly this chunk's records.
    const uint32_t *recs; int total = 0;
    for (int cz = -128; cz <= 127; ++cz) for (int cx = -128; cx <= 127; ++cx) {
        int n = edits_chunk(cx, cz, &recs); total += n;
        for (int i = 1; i < n; ++i) CHECK(EDIT_REC_Y(recs[i - 1]) <= EDIT_REC_Y(recs[i]));
    }
    CHECK(total == edits_count());
    CHECK(!edits_put(2048, 100, 0, 1) && !edits_put(0, 256, 0, 1));
    edits_clear();
}

int main(int argc, char **argv) {
    strings();
    vectors(argc > 1 ? argv[1] : "tests/vectors.txt");
    for (int i = 0; i < 1000000; ++i) {
        check_varint((int32_t)random32(), NULL, 0);
        int32_t x = (int32_t)(random32() >> 6) - (1 << 25);
        int32_t y = (int32_t)(random32() >> 20) - (1 << 11);
        int32_t z = (int32_t)(random32() >> 6) - (1 << 25);
        check_position(x, y, z, NULL);
    }
    check_edits();
    check_distribution();
    check_layouts();
    check_phases();
    check_world();
    puts("35 Lean vectors, 1M VarInts, 1M positions and world checks passed");
    return 0;
}
