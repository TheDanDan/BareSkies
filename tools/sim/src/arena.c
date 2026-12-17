// Arena geometry for sim v2: island patches and Wick's cloud deck (A_final §8.4).
#include <string.h>
#include "sim.h"

float dist2d(float ax, float az, float bx, float bz) {
    float dx = ax - bx, dz = az - bz;
    return sqrtf(dx * dx + dz * dz);
}

static int cell_ij(const Arena *a, int i, int j) {
    if (i < 0 || j < 0 || i >= GRID || j >= GRID) return C_VOID;
    return a->cell[i][j];
}
int cell_at(const Arena *a, float x, float z) { return cell_ij(a, (int)floorf(x) + GOFF, (int)floorf(z) + GOFF); }

// Height of the column's top surface, or -100 for void.
float col_top(const Arena *a, float x, float z) {
    int i = (int)floorf(x) + GOFF, j = (int)floorf(z) + GOFF;
    if (cell_ij(a, i, j) == C_VOID) return -100;
    return a->top[i][j];
}

static void fields(Arena *a) {
    const float BIG = 1e6f;
    for (int i = 0; i < GRID; i++)
        for (int j = 0; j < GRID; j++) a->edge[i][j] = a->cell[i][j] == C_VOID ? 0 : BIG;
    for (int pass = 0; pass < 2; pass++) {
        int s = pass ? -1 : 1, i0 = pass ? GRID - 1 : 0, j0 = pass ? GRID - 1 : 0;
        for (int ii = 0; ii < GRID; ii++)
            for (int jj = 0; jj < GRID; jj++) {
                int i = i0 + s * ii, j = j0 + s * jj;
                float v = a->edge[i][j];
                if (v == 0) continue;
                if (i == 0 || j == 0 || i == GRID - 1 || j == GRID - 1) v = fminf(v, 1);
                int ni[4] = {i - s, i, i - s, i - s}, nj[4] = {j, j - s, j - s, j + s};
                float nd[4] = {1, 1, 1.4142f, 1.4142f};
                for (int k = 0; k < 4; k++) {
                    if (ni[k] < 0 || nj[k] < 0 || ni[k] >= GRID || nj[k] >= GRID) continue;
                    v = fminf(v, a->edge[ni[k]][nj[k]] + nd[k]);
                }
                a->edge[i][j] = v;
            }
    }
    for (int i = 0; i < GRID; i++)
        for (int j = 0; j < GRID; j++) {
            float gx = (i + 1 < GRID ? a->edge[i + 1][j] : 0) - (i > 0 ? a->edge[i - 1][j] : 0);
            float gz = (j + 1 < GRID ? a->edge[i][j + 1] : 0) - (j > 0 ? a->edge[i][j - 1] : 0);
            float L = sqrtf(gx * gx + gz * gz);
            if (L < 1e-3f) { gx = -(i - GOFF + 0.5f); gz = -(j - GOFF + 0.5f); L = sqrtf(gx * gx + gz * gz) + 1e-6f; }
            a->inx[i][j] = gx / L; a->inz[i][j] = gz / L;
        }
}

float edge_dist(const Arena *a, float x, float z) {
    int i = (int)floorf(x) + GOFF, j = (int)floorf(z) + GOFF;
    if (cell_ij(a, i, j) == C_VOID) return 0;
    return fmaxf(0.0f, a->edge[i][j] - 0.5f);
}
void inland(const Arena *a, float x, float z, float *dx, float *dz) {
    int i = (int)floorf(x) + GOFF, j = (int)floorf(z) + GOFF;
    if (i < 0 || j < 0 || i >= GRID || j >= GRID) { float L = sqrtf(x * x + z * z) + 1e-6f; *dx = -x / L; *dz = -z / L; return; }
    *dx = a->inx[i][j]; *dz = a->inz[i][j];
}

void arena_island(Arena *a, Rng *r) {
    memset(a, 0, sizeof *a);
    a->type = AR_ISLAND;
    float R = 10 + rng_f(r) * 6;
    float p1 = rng_f(r) * 6.28f, p2 = rng_f(r) * 6.28f, a1 = 0.1f + 0.12f * rng_f(r), a2 = 0.05f + 0.08f * rng_f(r);
    for (int i = 0; i < GRID; i++)
        for (int j = 0; j < GRID; j++) {
            float x = i - GOFF + 0.5f, z = j - GOFF + 0.5f;
            float th = atan2f(z, x), d = sqrtf(x * x + z * z);
            float rr = R * (1 + a1 * sinf(3 * th + p1) + a2 * sinf(5 * th + p2));
            a->cell[i][j] = d < rr ? C_FLOOR : C_VOID;
            a->top[i][j] = 0;
        }
    fields(a);
    int ntree = 3 + rng_i(r, 6), nrock = 2 + rng_i(r, 5);
    for (int k = 0, tries = 0; k < ntree + nrock && tries < 500; tries++) {
        int i = rng_i(r, GRID), j = rng_i(r, GRID);
        float x = i - GOFF + 0.5f, z = j - GOFF + 0.5f;
        if (a->cell[i][j] != C_FLOOR || a->edge[i][j] < 2.5f || x * x + z * z < 9) continue;
        if (k < ntree) { a->cell[i][j] = C_TREE; a->top[i][j] = 6; }
        else { a->cell[i][j] = C_ROCK; a->top[i][j] = 2; }
        k++;
    }
}

// Deck: disc radius 16, 1-high lip at radius 16 with four 3-wide gaps on the axes,
// four 2x2 calcite pillars (height 6) centred on (+-7, +-7).
void arena_deck(Arena *a) {
    memset(a, 0, sizeof *a);
    a->type = AR_DECK;
    for (int i = 0; i < GRID; i++)
        for (int j = 0; j < GRID; j++) {
            float x = i - GOFF + 0.5f, z = j - GOFF + 0.5f;
            float d = sqrtf(x * x + z * z);
            if (d > DECK_R + 0.5f) { a->cell[i][j] = C_VOID; continue; }
            a->cell[i][j] = C_FLOOR; a->top[i][j] = 0;
            int on_axis = fabsf(x) < 1.6f || fabsf(z) < 1.6f;
            if (d > DECK_R - 0.5f && !on_axis) { a->cell[i][j] = C_LIP; a->top[i][j] = 1; }
        }
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2)
            for (int di = -1; di <= 0; di++)
                for (int dj = -1; dj <= 0; dj++) {
                    int i = sx * DECK_PILLAR_OFF + di + GOFF;   // cells [c-1, c+1) around c = +-7
                    int j = sz * DECK_PILLAR_OFF + dj + GOFF;
                    a->cell[i][j] = C_PILLAR; a->top[i][j] = DECK_PILLAR_H;
                }
    fields(a);
}

// 3D ray through voxel columns (samples every 0.25 block, both ends included).
int ray_clear(const Arena *a, float x0, float y0, float z0, float x1, float y1, float z1) {
    float dx = x1 - x0, dy = y1 - y0, dz = z1 - z0;
    float L = sqrtf(dx * dx + dy * dy + dz * dz);
    int n = (int)(L * 4) + 1;
    for (int k = 1; k < n; k++) {
        float t = (float)k / n, x = x0 + dx * t, y = y0 + dy * t, z = z0 + dz * t;
        int i = (int)floorf(x) + GOFF, j = (int)floorf(z) + GOFF;
        int c = cell_ij(a, i, j);
        if (c == C_VOID) continue;
        if (y < a->top[i][j]) return 0;
        if (a->roof[i][j] && y >= a->roof[i][j] && y < a->roof[i][j] + 1) return 0;
    }
    return 1;
}

// One gate for place and mine (A_final §11.2 edit_allowed). dy_top: +n place n blocks on the column,
// -n dig; roof: place an overhead block at that height. Returns 1 if applied.
int edit_cell(World *w, int pi, float x, float z, int dy_top, int roof) {
    Arena *a = &w->ar;
    (void)pi;
    a->edits_tried++;
    if (a->type == AR_DECK && CFG.r.edit_lock) { a->edits_refused++; return 0; }
    int i = (int)floorf(x) + GOFF, j = (int)floorf(z) + GOFF;
    if (i < 0 || j < 0 || i >= GRID || j >= GRID || a->cell[i][j] == C_VOID) return 0;
    if (roof) { a->roof[i][j] = (int8_t)roof; return 1; }
    int t = a->top[i][j] + dy_top;
    if (t < -2) t = -2;
    if (t > 12) t = 12;
    a->top[i][j] = (int8_t)t;
    if (a->cell[i][j] == C_FLOOR && t != 0) a->cell[i][j] = C_PLACED;
    return 1;
}
