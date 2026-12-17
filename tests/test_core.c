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

// Surface height of one column from the production chunk fill.
static int column_top(int x, int z) {
    static chunkgen_t g;
    static world_t cached; // regenerate after any change of world or phase
    if (g.cx != x >> 4 || g.cz != z >> 4 || memcmp(&cached, &g_world, sizeof cached)) {
        chunkgen_prepare(&g, x >> 4, z >> 4);
        memcpy(&cached, &g_world, sizeof cached);
    }
    return g.top[(z & 15) * 16 + (x & 15)];
}

// Probe actual blocks from beyond the coast, including outlying satellites.
static int edge_distance(const island_t *a, int dx, int dz, int *eye) {
    for (int k = a->reach; k >= 0; --k) {
        int x = a->x + dx * k, z = a->z + dz * k;
        int top = column_top(x, z);
        if (top < 0) continue;
        if (world_get_block(x, top, z) == B_AIR)
            fprintf(stderr, "seed %u island %td: air at the top of %d %d (y %d)\n", g_world.seed, a - g_world.islands, x, z, top);
        CHECK(world_get_block(x, top, z) != B_AIR);
        *eye = top + 2;
        return k;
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
    if (gap < 8 || gap > 40 || abs(y1 - y2) > 16)
        fprintf(stderr, "seed %u link %td to %td gap %d eyes %d %d bases %d %d biomes %d %d\n",
                g_world.seed, a-g_world.islands, b-g_world.islands, gap, y1, y2, a->top, b->top, a->biome, b->biome);
    CHECK((VIEW_RADIUS - 1) * 16 >= 64);
    CHECK(gap >= 8 && gap <= 40 && abs(y1 - y2) <= 16);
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
    int n = g_world.island_count;
    CHECK(n >= ISLANDS_MIN && n <= ISLANDS_MAX);
    CHECK(g_world.islands[0].biome == BIOME_FOREST);
    CHECK(!g_world.islands[0].x && !g_world.islands[0].z);
    CHECK(!g_world.spawn_x && !g_world.spawn_z);
    int y = g_world.spawn_y;
    CHECK(world_get_block(0, y - 1, 0) == B_GRASS);
    CHECK(world_get_block(0, y, 0) == B_AIR && world_get_block(0, y + 1, 0) == B_AIR);
    bool oak = false;
    for (int h = y - 4; h <= y + 4; ++h) oak |= world_get_block(5, h, 0) == B_OAK_LOG;
    CHECK(oak);
    // Every progression island and a lake island exist; the home is unique.
    unsigned types = 0;
    for (int i = 0; i < n; ++i) {
        types |= 1u << g_world.islands[i].biome;
        CHECK(!i == (g_world.islands[i].biome == BIOME_FOREST));
    }
    unsigned needed = 1u << BIOME_CRYSTAL_GROVE | 1u << BIOME_EMBER_ISLE | 1u << BIOME_CLOUD_SEA |
                      1u << BIOME_WORLD_TREE | 1u << BIOME_SKY_RUINS | 1u << BIOME_BADLANDS;
    CHECK((types & needed) == needed && (types & (1u << BIOME_SKY_MEADOW | 1u << BIOME_LUSH_CAVES)));
    bool reached[ISLAND_COUNT] = {true};
    for (int i = 0; i < n; ++i) {
        const island_t *a = &g_world.islands[i];
        CHECK(g_world.phase[i] == 0);
        CHECK(a->top == 112 || a->top == 128 || a->top == 144);
        CHECK(a->lobe_count >= 2 && a->lobe_count <= MAX_LOBES);
        CHECK(abs(a->x) + a->reach <= WORLD_RADIUS && abs(a->z) + a->reach <= WORLD_RADIUS);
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

// The production chunk fill of every chunk touching an island, as columns.
#define VOL 144
static uint16_t s_vol[VOL][VOL][WORLD_HEIGHT];
static int16_t s_top[VOL][VOL], s_bot[VOL][VOL];
static uint8_t s_water[VOL][VOL], s_carved[VOL][VOL];
static int s_x0, s_z0;

static void load_island(const island_t *a) {
    s_x0 = ((a->x - a->reach) >> 4) * 16;
    s_z0 = ((a->z - a->reach) >> 4) * 16;
    CHECK(((a->x + a->reach) >> 4) * 16 + 16 - s_x0 <= VOL && ((a->z + a->reach) >> 4) * 16 + 16 - s_z0 <= VOL);
    memset(s_vol, 0, sizeof s_vol);
    memset(s_top, 0xff, sizeof s_top);
    static chunkgen_t g;
    static uint16_t sec[4096];
    for (int cz = s_z0 >> 4; cz <= (a->z + a->reach) >> 4; ++cz) {
        for (int cx = s_x0 >> 4; cx <= (a->x + a->reach) >> 4; ++cx) {
            chunkgen_prepare(&g, cx, cz);
            for (int k = 0; k < 256; ++k) {
                if (g.top[k] < 0 || g.biome[k] != a->biome) continue;
                int u = cx * 16 + (k & 15) - s_x0, v = cz * 16 + (k >> 4) - s_z0;
                s_top[v][u] = g.top[k];
                s_bot[v][u] = g.bot[k];
                s_water[v][u] = g.water[k];
                s_carved[v][u] = g.lo1[k] <= g.hi1[k] || g.lo2[k] <= g.hi2[k];
            }
            for (int sy = 0; sy < WORLD_SECTIONS; ++sy) {
                chunkgen_fill_section(&g, sy, sec);
                for (int j = 0; j < 4096; ++j) {
                    CHECK(sec[j] <= MC_MAX_STATE_ID);
                    int u = cx * 16 + (j & 15) - s_x0, v = cz * 16 + ((j >> 4) & 15) - s_z0;
                    if (sec[j]) CHECK(g.top[(j >> 4 & 15) * 16 + (j & 15)] >= 0);
                    if (g.biome[(j >> 4 & 15) * 16 + (j & 15)] == a->biome) s_vol[v][u][sy * 16 + (j >> 8)] = sec[j];
                }
            }
        }
    }
}

static bool passable(uint16_t b) {
    switch (b) {
    case B_AIR: case B_WATER: case B_SHORT_GRASS: case B_FERN: case B_DANDELION: case B_POPPY:
    case B_CORNFLOWER: case B_AZURE_BLUET: case B_PINK_PETALS: case B_DEAD_BUSH: case B_SNOW_LAYER:
    case B_LILY_OF_THE_VALLEY: case B_RED_MUSHROOM: case B_BROWN_MUSHROOM: case B_HANGING_ROOTS:
    case B_DRIP_TIP: case B_DRIP_BODY: case B_CHAIN: case B_CAVE_VINES: case B_CAVE_VINES_PLANT:
    case B_SPORE_BLOSSOM: case B_AMETHYST_CLUSTER: case B_WEEPING_VINES: case B_WEEPING_VINES_PLANT:
        return true;
    }
    return false;
}

// Air-connected to the sky outside the island's box (6-neighbourhood).
static uint8_t s_out[VOL][VOL][WORLD_HEIGHT];
static uint32_t s_queue[VOL * VOL * WORLD_HEIGHT];
static int signature_reachable(const island_t *a) {
    uint16_t sig = ISLAND_SIGNATURE[a->biome];
    memset(s_out, 0, sizeof s_out);
    int head = 0, tail = 0;
    for (int v = 0; v < VOL; ++v) for (int u = 0; u < VOL; ++u) for (int y = 0; y < WORLD_HEIGHT; ++y) {
        if ((u && v && u < VOL-1 && v < VOL-1 && y && y < WORLD_HEIGHT-1) || !passable(s_vol[v][u][y])) continue;
        s_out[v][u][y] = 1;
        s_queue[tail++] = (uint32_t)((v * VOL + u) * WORLD_HEIGHT + y);
    }
    static const int step[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    while (head < tail) {
        uint32_t p = s_queue[head++];
        int y = p % WORLD_HEIGHT, u = p / WORLD_HEIGHT % VOL, v = p / WORLD_HEIGHT / VOL;
        for (int d = 0; d < 6; ++d) {
            int U = u + step[d][0], Y = y + step[d][1], V = v + step[d][2];
            if (U < 0 || V < 0 || Y < 0 || U >= VOL || V >= VOL || Y >= WORLD_HEIGHT) continue;
            if (s_out[V][U][Y] || !passable(s_vol[V][U][Y])) continue;
            s_out[V][U][Y] = 1;
            s_queue[tail++] = (uint32_t)((V * VOL + U) * WORLD_HEIGHT + Y);
        }
    }
    int found = 0;
    for (int v = 1; v < VOL-1; ++v) for (int u = 1; u < VOL-1; ++u) for (int y = 1; y < WORLD_HEIGHT-1; ++y) {
        if (s_vol[v][u][y] != sig) continue;
        bool open = s_out[v][u][y];
        for (int d = 0; d < 6; ++d) open |= s_out[v + step[d][2]][u + step[d][0]][y + step[d][1]];
        found += open;
    }
    return found;
}

static const uint8_t DEPTH_RANGE[MC_BIOME_COUNT][2] = { // nominal keel depth, owner's ranges
    [BIOME_CLOUD_SEA] = {12, 20}, [BIOME_SKY_MEADOW] = {14, 22}, [BIOME_CHERRY_GROVE] = {16, 25},
    [BIOME_FOREST] = {28, 40}, [BIOME_SUNLIT_HIGHLANDS] = {30, 42}, [BIOME_MUSHROOM_FIELDS] = {30, 44},
    [BIOME_ICE_SPIKES] = {30, 44}, [BIOME_LUSH_CAVES] = {34, 48}, [BIOME_SKY_RUINS] = {36, 50},
    [BIOME_BADLANDS] = {52, 72}, [BIOME_CRYSTAL_GROVE] = {50, 72}, [BIOME_EMBER_ISLE] = {55, 78},
    [BIOME_WORLD_TREE] = {56, 80},
};

// Measure the real coasts, undersides and blocks, not the placement bounds.
static void check_distribution(void) {
    int typical = 0, total = 0, widest = 0, smallest = 999, interior = 0, pits = 0, bumps = 0, fallback = 0;
    int keel_lo[MC_BIOME_COUNT], keel_hi[MC_BIOME_COUNT], radius = 0, counts[ISLANDS_MAX + 1] = {0};
    int flat = 0, rough = 0, periodic = 0, columns = 0, few_blocks = 999, reachable = 0, probed = 0;
    double relief_sum = 0;
    static bool seen[MC_BIOME_COUNT][MC_MAX_STATE_ID + 1];
    bool shapes[SHAPE_COUNT] = {false};
    for (int b = 0; b < MC_BIOME_COUNT; ++b) { keel_lo[b] = 999; keel_hi[b] = 0; }
    for (int seed = 0; seed < 100; ++seed) {
        world_init(seed);
        fallback += g_world.islands[1].x == 74 && g_world.islands[1].z == 0 && g_world.islands[0].r == 22 && g_world.islands[0].lobe_count == 2;
        counts[g_world.island_count]++;
        bool lake = false;
        for (int i = 0; i < g_world.island_count; ++i) {
            const island_t *a = &g_world.islands[i];
            CHECK(a->biome < MC_BIOME_COUNT && a->shape < SHAPE_COUNT);
            CHECK(a->depth >= DEPTH_RANGE[a->biome][0] && a->depth <= DEPTH_RANGE[a->biome][1]);
            shapes[a->shape] = true;
            radius = radius > abs(a->x) + a->reach ? radius : abs(a->x) + a->reach;
            radius = radius > abs(a->z) + a->reach ? radius : abs(a->z) + a->reach;
            load_island(a);
            int x0 = 9999, z0 = 9999, x1 = -9999, z1 = -9999, high = 0, pond = 0, carved = 0, lowest = 999;
            int sigs = 0, hist[64] = {0}, land = 0;
            static bool kinds[MC_MAX_STATE_ID + 1];
            memset(kinds, 0, sizeof kinds);
            int distinct = 0;
            for (int v = 0; v < VOL; ++v) for (int u = 0; u < VOL; ++u) {
                int top = s_top[v][u];
                if (top < 0) continue;
                int x = s_x0 + u, z = s_z0 + v;
                x0 = x < x0 ? x : x0; x1 = x > x1 ? x : x1;
                z0 = z < z0 ? z : z0; z1 = z > z1 ? z : z1;
                if (top - a->top > high) high = top - a->top;
                if (s_bot[v][u] < lowest) lowest = s_bot[v][u];
                const uint16_t *col = s_vol[v][u];
                for (int y = 0; y < WORLD_HEIGHT; ++y) {
                    if (!col[y]) continue;
                    seen[a->biome][col[y]] = true;
                    if (!kinds[col[y]]) { kinds[col[y]] = true; ++distinct; }
                    sigs += col[y] == ISLAND_SIGNATURE[a->biome];
                }
                // Caves never show through the top five blocks.
                for (int k = 0; k < 5 && top - k >= s_bot[v][u]; ++k) CHECK(col[top - k] != B_AIR);
                carved += s_carved[v][u];
                // No fixed-period strata in the rock between the soil and the keel skin.
                int lo = s_bot[v][u] + 2, hi = top - 6;
                if (hi - lo >= 24) {
                    ++columns;
                    for (int p = 2; p <= 8; ++p) {
                        bool same = true, varied = false;
                        for (int y = lo; y + p <= hi && same; ++y) {
                            same = col[y] == col[y + p];
                            varied |= col[y] != col[lo];
                        }
                        if (same && varied) { ++periodic; break; }
                    }
                }
                if (s_water[v][u]) {
                    lake = true;
                    CHECK(top == a->top + 4);
                    for (int dy = 0; dy < s_water[v][u]; ++dy) {
                        CHECK(col[top - dy] == B_WATER);
                        for (int d = -1; d <= 1; d += 2) {
                            CHECK(world_get_block(x + d, top - dy, z) != B_AIR);
                            CHECK(world_get_block(x, top - dy, z + d) != B_AIR);
                        }
                    }
                    CHECK(col[top - s_water[v][u]] == B_CLAY);
                    ++pond;
                } else if (abs(x - a->x) > 6 || abs(z - a->z) > 6) {
                    hist[(top - a->top + 32) & 63]++;
                    ++land;
                }
                if (u && v && u < VOL-1 && v < VOL-1) {
                    int adj[] = {s_top[v-1][u], s_top[v+1][u], s_top[v][u-1], s_top[v][u+1]};
                    int lo = 999, hi = -1;
                    for (int d = 0; d < 4; ++d) {
                        lo = adj[d] < lo ? adj[d] : lo;
                        hi = adj[d] > hi ? adj[d] : hi;
                    }
                    if (lo >= 0) {
                        if (a->shape != MESA && a->shape != SPIRES) CHECK(top - lo <= 1 && hi - top <= 1);
                        ++interior;
                        pits += top < lo;
                        bumps += top > hi;
                    }
                }
            }
            // No single-column shafts through the footprint (inner coast corners are fine).
            for (int v = 1; v < VOL-1; ++v) for (int u = 1; u < VOL-1; ++u) {
                bool shaft = s_top[v][u] < 0;
                for (int d = 0; d < 9; ++d) shaft &= d == 4 || s_top[v + d / 3 - 1][u + d % 3 - 1] >= 0;
                CHECK(!shaft);
            }
            int span = 1 + (x1 - x0 > z1 - z0 ? x1 - x0 : z1 - z0);
            widest = span > widest ? span : widest;
            smallest = span < smallest ? span : smallest;
            typical += span >= 30 && span <= 70;
            ++total;
            int keel = a->top - lowest;
            keel_lo[a->biome] = keel < keel_lo[a->biome] ? keel : keel_lo[a->biome];
            keel_hi[a->biome] = keel > keel_hi[a->biome] ? keel : keel_hi[a->biome];
            CHECK(keel >= a->depth * 3 / 4 && keel <= a->depth * 2 + 12);
            CHECK(span >= 24 && span <= 100);
            CHECK(carved >= 20 || a->depth < 20);
            // Thin cloud and meadow islands have fewer layers than deep ones.
            int kinds_needed = a->depth >= 28 ? 10 : 7;
            if (!sigs || distinct < kinds_needed)
                fprintf(stderr, "seed %d island %d biome %d shape %d: %d signatures, %d block kinds\n",
                        seed, i, a->biome, a->shape, sigs, distinct);
            CHECK(sigs > 0 && distinct >= kinds_needed);
            few_blocks = distinct < few_blocks ? distinct : few_blocks;
            if (a->shape == PLATEAU) CHECK(pond >= 8);
            if (a->shape == MESA || a->shape == SPIRES) CHECK(high >= 16);
            // Formerly flat islands: hills, dips and knolls on top of the large shape.
            if (a->shape == RIDGE || a->shape == CRESCENT || a->shape == PLATEAU) {
                double sum = 0, sum2 = 0;
                int mode = 0;
                for (int h = 0; h < 64; ++h) {
                    sum += (double)h * hist[h];
                    sum2 += (double)h * h * hist[h];
                    mode = hist[h] > mode ? hist[h] : mode;
                }
                double var = land ? sum2 / land - sum * sum / land / land : 0;
                relief_sum += var;
                ++flat;
                rough += var >= 1 && mode * 2 < land;
            }
            if (seed < 6) {
                ++probed;
                int open = signature_reachable(a);
                if (!open) fprintf(stderr, "seed %d island %d (biome %d): signature not reachable\n", seed, i, a->biome);
                reachable += open > 0;
            }
        }
        CHECK(lake);
    }
    printf("100 seeds: islands per world 8:%d 9:%d 10:%d 11:%d, radius %d, %d of %d typical spans (%d..%d)\n",
           counts[8], counts[9], counts[10], counts[11], radius, typical, total, smallest, widest);
    printf("  %d interior, %d pits, %d bumps, %d fallback layouts, relief variance %.2f, %d of %d flat-type islands rough\n",
           interior, pits, bumps, fallback, relief_sum / flat, rough, flat);
    printf("  %d of %d rock columns periodic, at least %d block kinds per island, %d of %d signatures reachable\n",
           periodic, columns, few_blocks, reachable, probed);
    printf("  keel depth below the surface base (measured):");
    for (int b = 0; b < MC_BIOME_COUNT; ++b) printf(" %d:%d-%d", b, keel_lo[b], keel_hi[b]);
    printf("\n");
    CHECK(radius <= WORLD_RADIUS && typical * 4 > total * 3);
    CHECK(pits == 0 && bumps == 0 && fallback < 5);
    CHECK(periodic == 0 && reachable == probed && relief_sum >= 1.5 * flat && rough * 10 >= flat * 7);
    for (int i = 0; i < SHAPE_COUNT; ++i) CHECK(shapes[i]);
    for (int b = 0; b < MC_BIOME_COUNT; ++b) CHECK(seen[b][ISLAND_SIGNATURE[b]]);
    CHECK(seen[BIOME_FOREST][B_OAK_LOG] && seen[BIOME_FOREST][B_PODZOL] && seen[BIOME_FOREST][B_DEEPSLATE]);
    CHECK(!seen[BIOME_FOREST][B_CRAFTING_TABLE] && !seen[BIOME_FOREST][B_STONE_BRICKS]);
    CHECK(!seen[BIOME_FOREST][B_MOSSY_STONE_BRICKS] && !seen[BIOME_FOREST][B_SEA_LANTERN]);
    CHECK(seen[BIOME_SKY_MEADOW][B_JUNGLE_LOG] && seen[BIOME_SKY_MEADOW][B_SAND]);
    CHECK(seen[BIOME_CLOUD_SEA][B_WHITE_WOOL] && seen[BIOME_CLOUD_SEA][B_SNOW_BLOCK]);
    CHECK(seen[BIOME_SUNLIT_HIGHLANDS][B_OAK_LEAVES] && seen[BIOME_SUNLIT_HIGHLANDS][B_CALCITE]);
    CHECK(seen[BIOME_WORLD_TREE][B_DARK_OAK_LOG] && seen[BIOME_WORLD_TREE][B_HANGING_ROOTS]);
    CHECK(seen[BIOME_SKY_RUINS][B_STONE_BRICKS] && seen[BIOME_SKY_RUINS][B_CHISELED_STONE_BRICKS]);
    CHECK(seen[BIOME_BADLANDS][B_RED_SAND] && seen[BIOME_BADLANDS][B_WHITE_TERRACOTTA]);
    CHECK(seen[BIOME_EMBER_ISLE][B_BASALT] && seen[BIOME_EMBER_ISLE][B_DRIP_TIP]);
    CHECK(seen[BIOME_CRYSTAL_GROVE][B_SEA_LANTERN] && seen[BIOME_CRYSTAL_GROVE][B_AMETHYST]);
    CHECK(seen[BIOME_MUSHROOM_FIELDS][B_MYCELIUM] && seen[BIOME_MUSHROOM_FIELDS][B_MUSHROOM_STEM]);
    CHECK(seen[BIOME_LUSH_CAVES][B_MOSS_BLOCK] && seen[BIOME_LUSH_CAVES][B_FLOWERING_AZALEA]);
    CHECK(seen[BIOME_LUSH_CAVES][B_CAVE_VINES_PLANT] && seen[BIOME_LUSH_CAVES][B_WATER]);
    CHECK(seen[BIOME_ICE_SPIKES][B_PACKED_ICE] && seen[BIOME_ICE_SPIKES][B_SNOW_BLOCK]);
    int minor = 0;
    for (int b = 0; b < MC_BIOME_COUNT; ++b) minor += seen[b][B_OAK_LOG_X] || seen[b][B_OAK_LOG_Z];
    CHECK(minor >= 3 && seen[BIOME_SUNLIT_HIGHLANDS][B_COBBLESTONE]);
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
    for (int i = 0; i < g_world.island_count; ++i) {
        const island_t *a = &g_world.islands[i];
        if (a->lake_r)
            CHECK(world_get_block(a->x + a->lake_x, a->top + 4, a->z + a->lake_z) == B_WATER);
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
        for (int i = 0; i < g_world.island_count; ++i) {
            const island_t *a = &g_world.islands[i];
            int cx = a->x >> 4, cz = a->z >> 4;
            // Flip one island in a mixed world. Include every chunk touching
            // its bounding box, even empty corners and neighbouring coasts.
            compare_points(cx, cz);
            // Include a satellite, where the spires, large crowns and
            // high terraces exceed the old vertical sampling bounds.
            const lobe_t *tip = &a->lobes[a->lobe_count - 1];
            compare_points((a->x + tip->dx) >> 4, (a->z + tip->dz) >> 4);
            compare_points((a->x + a->peak_x) >> 4, (a->z + a->peak_z) >> 4);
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
            int block = world_get_block(a->x, top, a->z);
            CHECK(block == B_SOUL_SAND || block == B_SOUL_SOIL ||
                  block == B_CRIMSON_NYLIUM || block == B_WARPED_NYLIUM);
            compare_points(cx, cz);
            compare_points(cx - 1, cz - 1);
            compare_points((a->x + a->peak_x) >> 4, (a->z + a->peak_z) >> 4);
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
