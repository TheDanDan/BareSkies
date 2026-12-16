#include <string.h>
#include "edits.h"

edit_chunk_t g_edit_dir[EDIT_MAX_CHUNKS];
uint32_t     g_edit_rec[EDIT_MAX_RECORDS];
int          g_edit_dir_n, g_edit_rec_n;

static inline uint16_t ckey(int cx, int cz) { return (uint16_t)(((uint8_t)(cx + 128) << 8) | (uint8_t)(cz + 128)); }
static inline int chunk_end(int i) { return i + 1 < g_edit_dir_n ? g_edit_dir[i + 1].start : g_edit_rec_n; }

void edits_clear(void) { g_edit_dir_n = 0; g_edit_rec_n = 0; }

bool edits_in_range(int32_t x, int32_t y, int32_t z) {
    return y >= 0 && y < 256 && x >= -2048 && x < 2048 && z >= -2048 && z < 2048;
}

// Index of the chunk, or -(insertion point) - 1.
static int find_chunk(int cx, int cz) {
    uint16_t k = ckey(cx, cz);
    int lo = 0, hi = g_edit_dir_n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) >> 1;
        uint16_t mk = ckey(g_edit_dir[mid].cx, g_edit_dir[mid].cz);
        if (mk == k) return mid;
        if (mk < k) lo = mid + 1; else hi = mid - 1;
    }
    return -lo - 1;
}

// Index of the record with this local key in [lo, hi), or -(insertion point) - 1.
static int find_rec(int lo, int hi, uint16_t key) {
    hi--;
    while (lo <= hi) {
        int mid = (lo + hi) >> 1;
        uint16_t mk = (uint16_t)(g_edit_rec[mid] >> 16);
        if (mk == key) return mid;
        if (mk < key) lo = mid + 1; else hi = mid - 1;
    }
    return -lo - 1;
}

int edits_get(int32_t x, int32_t y, int32_t z) {
    if (!edits_in_range(x, y, z)) return -1;
    int c = find_chunk(x >> 4, z >> 4);
    if (c < 0) return -1;
    int r = find_rec(g_edit_dir[c].start, chunk_end(c), (uint16_t)((y << 8) | ((z & 15) << 4) | (x & 15)));
    return r < 0 ? -1 : EDIT_REC_STATE(g_edit_rec[r]);
}

bool edits_put(int32_t x, int32_t y, int32_t z, uint16_t state) {
    if (!edits_in_range(x, y, z)) return false;
    int cx = x >> 4, cz = z >> 4;
    uint32_t rec = EDIT_REC(x & 15, y, z & 15, state);
    int c = find_chunk(cx, cz);
    if (c >= 0) {
        int r = find_rec(g_edit_dir[c].start, chunk_end(c), (uint16_t)(rec >> 16));
        if (r >= 0) { g_edit_rec[r] = rec; return true; }
    }
    if (g_edit_rec_n >= EDIT_MAX_RECORDS) return false;
    if (c < 0) {
        if (g_edit_dir_n >= EDIT_MAX_CHUNKS) return false;
        c = -c - 1;
        uint16_t start = c < g_edit_dir_n ? g_edit_dir[c].start : (uint16_t)g_edit_rec_n;
        memmove(&g_edit_dir[c + 1], &g_edit_dir[c], (size_t)(g_edit_dir_n - c) * sizeof(edit_chunk_t));
        g_edit_dir[c] = (edit_chunk_t){ (int8_t)cx, (int8_t)cz, start };
        g_edit_dir_n++;
    }
    int r = -find_rec(g_edit_dir[c].start, chunk_end(c), (uint16_t)(rec >> 16)) - 1;
    memmove(&g_edit_rec[r + 1], &g_edit_rec[r], (size_t)(g_edit_rec_n - r) * sizeof(uint32_t));
    g_edit_rec[r] = rec;
    g_edit_rec_n++;
    for (int i = c + 1; i < g_edit_dir_n; i++) g_edit_dir[i].start++;
    return true;
}

void edits_remove(int32_t x, int32_t y, int32_t z) {
    if (!edits_in_range(x, y, z)) return;
    int c = find_chunk(x >> 4, z >> 4);
    if (c < 0) return;
    int r = find_rec(g_edit_dir[c].start, chunk_end(c), (uint16_t)((y << 8) | ((z & 15) << 4) | (x & 15)));
    if (r < 0) return;
    memmove(&g_edit_rec[r], &g_edit_rec[r + 1], (size_t)(g_edit_rec_n - r - 1) * sizeof(uint32_t));
    g_edit_rec_n--;
    for (int i = c + 1; i < g_edit_dir_n; i++) g_edit_dir[i].start--;
    if (chunk_end(c) == g_edit_dir[c].start) {   // chunk now empty
        memmove(&g_edit_dir[c], &g_edit_dir[c + 1], (size_t)(g_edit_dir_n - c - 1) * sizeof(edit_chunk_t));
        g_edit_dir_n--;
    }
}

int edits_chunk(int32_t cx, int32_t cz, const uint32_t **recs) {
    if (cx < -128 || cx > 127 || cz < -128 || cz > 127) { *recs = g_edit_rec; return 0; }
    int c = find_chunk(cx, cz);
    if (c < 0) { *recs = g_edit_rec; return 0; }
    *recs = &g_edit_rec[g_edit_dir[c].start];
    return chunk_end(c) - g_edit_dir[c].start;
}

bool edits_valid(void) {
    if (g_edit_dir_n < 0 || g_edit_dir_n > EDIT_MAX_CHUNKS || g_edit_rec_n < 0 || g_edit_rec_n > EDIT_MAX_RECORDS) return false;
    if (g_edit_dir_n == 0) return g_edit_rec_n == 0;
    if (g_edit_dir[0].start != 0) return false;
    for (int i = 0; i < g_edit_dir_n; i++) {
        if (i && ckey(g_edit_dir[i - 1].cx, g_edit_dir[i - 1].cz) >= ckey(g_edit_dir[i].cx, g_edit_dir[i].cz)) return false;
        int s = g_edit_dir[i].start, e = chunk_end(i);
        if (e <= s || e > g_edit_rec_n) return false;               // no empty chunks
        for (int r = s + 1; r < e; r++)
            if ((g_edit_rec[r - 1] >> 16) >= (g_edit_rec[r] >> 16)) return false;
    }
    return true;
}
