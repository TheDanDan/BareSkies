#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Exercise the private writers without changing the firmware's public API.
#include "../src/chunk.c"
#include "edits.h"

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

static void vectors(const char *path) {
    FILE *f = fopen(path, "r");
    CHECK(f);
    char kind;
    int nv = 0, np = 0, nl = 0;
    while (fscanf(f, " %c", &kind) == 1) {
        uint64_t word;
        if (kind == 'V') {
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
    CHECK(feof(f) && !ferror(f) && nv == 15 && np == 5 && nl == 14);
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
    vectors(argc > 1 ? argv[1] : "tests/vectors.txt");
    for (int i = 0; i < 1000000; ++i) {
        check_varint((int32_t)random32(), NULL, 0);
        int32_t x = (int32_t)(random32() >> 6) - (1 << 25);
        int32_t y = (int32_t)(random32() >> 20) - (1 << 11);
        int32_t z = (int32_t)(random32() >> 6) - (1 << 25);
        check_position(x, y, z, NULL);
    }
    check_edits();
    check_world();
    puts("34 Lean vectors, 1M VarInts, 1M positions and world checks passed");
    return 0;
}
