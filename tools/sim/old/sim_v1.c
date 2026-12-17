// BareSkies combat simulator: world, physics, combat rules, mob/boss executors.
// Host only. 20 ticks/s, deterministic for a given seed.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sim.h"

Cfg CFG;

void cfg_default(Cfg *c) {
    memset(c, 0, sizeof *c);
    c->boss_hp = 240; c->boss_hp_extra = 120; c->boss_speed = 5.2f; c->boss_p2_speed_mult = 1.15f;
    c->boss_stun = 90; c->boss_inhale_stun = 100; c->boss_updraft_stun = 60; c->boss_dive_stun = 80;
    c->boss_immune = 160;
    c->boss_dmg_normal_mult = 0.6f; c->boss_dmg_stun_mult = 1.5f; c->boss_quit_frac = 0.2f;
    c->gust_dmg = 6; c->gust_push = 0.8f; c->updraft_vy = 1.05f; c->dive_dmg = 8; c->scorch_dmg = 8;
    c->inhale_dmg = 8; c->inhale_pull = 0.07f;
    c->t_gust = 26; c->t_updraft = 36; c->t_dive = 24; c->t_scorch = 40; c->t_inhale = 50;
    c->deck_fall_dmg = 4;
    c->hp_shover = 20; c->hp_archer = 20; c->hp_watcher = 20; c->hp_charger = 40;
    c->dmg_shove = 4; c->dmg_bolt = 3; c->dmg_claw = 7; c->dmg_charge = 6;
    c->shove_kb = 1.0f; c->charge_kb = 1.1f;
    c->t_shove = 14; c->t_bolt = 24; c->t_claw = 16; c->t_charge = 20; c->mob_stun = 30;
    c->spd_shover = 3.4f; c->spd_archer = 3.0f; c->spd_watcher = 5.0f; c->spd_charger = 3.2f;
    c->charge_speed = 10.0f;
    c->sword_dmg = 6; c->sword_cd = 13; c->regen_ticks = 80;
    c->fight_ticks_mobs = 150 * TPS; c->fight_ticks_boss = 12 * 60 * TPS;
    c->mob_kb_mult = 1; c->watch_obs_mult = 1; c->boss_leash = 0; c->boss_dmg_mult = 1; c->mob_dmg_mult = 1;
    c->rec_gust = 16; c->rec_updraft = 24; c->rec_dive = 30; c->rec_scorch = 20; c->rec_inhale = 20;
}

int atk_wind_len(int atk) {
    switch (atk) {
    case A_SHOVE: return CFG.t_shove;
    case A_BOLT: return CFG.t_bolt;
    case A_CLAW: return CFG.t_claw;
    case A_CHARGE: return CFG.t_charge;
    case A_GUST: return CFG.t_gust;
    case A_UPDRAFT: return CFG.t_updraft;
    case A_DIVE: return CFG.t_dive;
    case A_SCORCH: return CFG.t_scorch;
    case A_INHALE: return CFG.t_inhale;
    }
    return 20;
}

int policy_nw(const Policy *p, int na) { return ai_weight_count(p->type, na, p->nh); }

float dist2d(float ax, float az, float bx, float bz) {
    float dx = ax - bx, dz = az - bz;
    return sqrtf(dx * dx + dz * dz);
}
static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static int8_t q8(float v) { v = clampf(v, -1, 1); return (int8_t)lrintf(v * 127); }

// ======================= arena =======================
static int cell_ij(const Arena *a, int i, int j) {
    if (i < 0 || j < 0 || i >= GRID || j >= GRID) return C_VOID;
    return a->cell[i][j];
}
int cell_at(const Arena *a, float x, float z) {
    return cell_ij(a, (int)floorf(x) + GOFF, (int)floorf(z) + GOFF);
}
static float top_h(int c) {
    switch (c) {
    case C_FLOOR: return 0;
    case C_LIP: return 1;
    case C_ROCK: return 2;
    case C_TREE: case C_PILLAR: return 9;
    }
    return -100;
}
int cell_h_blocks_los(int c) { return c == C_ROCK || c == C_TREE || c == C_PILLAR; }

static void arena_fields(Arena *a) {
    // chamfer distance transform to void cells
    const float BIG = 1e6f;
    for (int i = 0; i < GRID; i++)
        for (int j = 0; j < GRID; j++) a->edge[i][j] = a->cell[i][j] == C_VOID ? 0 : BIG;
    for (int pass = 0; pass < 2; pass++) {
        int s = pass ? -1 : 1;
        int i0 = pass ? GRID - 1 : 0, j0 = pass ? GRID - 1 : 0;
        for (int ii = 0; ii < GRID; ii++)
            for (int jj = 0; jj < GRID; jj++) {
                int i = i0 + s * ii, j = j0 + s * jj;
                float v = a->edge[i][j];
                if (v == 0) continue;
                // outside the grid counts as void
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
            if (L < 1e-3f) {
                gx = -(i - GOFF + 0.5f); gz = -(j - GOFF + 0.5f);
                L = sqrtf(gx * gx + gz * gz) + 1e-6f;
            }
            a->inx[i][j] = gx / L; a->inz[i][j] = gz / L;
        }
}

float edge_dist(const Arena *a, float x, float z) {
    int i = (int)floorf(x) + GOFF, j = (int)floorf(z) + GOFF;
    if (i < 0 || j < 0 || i >= GRID || j >= GRID) return 0;
    if (a->cell[i][j] == C_VOID) return 0;
    // the field is measured from cell centres; subtract half a cell for the true edge
    return fmaxf(0.0f, a->edge[i][j] - 0.5f);
}
void inland(const Arena *a, float x, float z, float *dx, float *dz) {
    int i = (int)floorf(x) + GOFF, j = (int)floorf(z) + GOFF;
    if (i < 0 || j < 0 || i >= GRID || j >= GRID) {
        float L = sqrtf(x * x + z * z) + 1e-6f;
        *dx = -x / L; *dz = -z / L; return;
    }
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
        }
    arena_fields(a);
    int ntree = 3 + rng_i(r, 6), nrock = 2 + rng_i(r, 5);
    for (int k = 0, tries = 0; k < ntree + nrock && tries < 500; tries++) {
        int i = rng_i(r, GRID), j = rng_i(r, GRID);
        float x = i - GOFF + 0.5f, z = j - GOFF + 0.5f;
        if (a->cell[i][j] != C_FLOOR || a->edge[i][j] < 2.5f) continue;
        if (x * x + z * z < 9) continue; // keep the spawn clear
        if (k < ntree) a->cell[i][j] = C_TREE;
        else {
            a->cell[i][j] = C_ROCK;
            int di = rng_i(r, 3) - 1, dj = rng_i(r, 3) - 1;
            if (cell_ij(a, i + di, j + dj) == C_FLOOR && a->edge[i + di][j + dj] > 2) a->cell[i + di][j + dj] = C_ROCK;
        }
        k++;
    }
}

void arena_boss(Arena *a) {
    memset(a, 0, sizeof *a);
    a->type = AR_BOSS;
    for (int i = 0; i < GRID; i++)
        for (int j = 0; j < GRID; j++) {
            float x = i - GOFF + 0.5f, z = j - GOFF + 0.5f;
            float d = sqrtf(x * x + z * z);
            if (d > 16.5f) { a->cell[i][j] = C_VOID; continue; }
            a->cell[i][j] = C_FLOOR;
            if (d > 15.5f) {
                float th = atan2f(z, x);
                float m = fmodf(th + 6.2832f + 0.7854f, 1.5708f) - 0.7854f; // distance to nearest 0/90/180/270
                if (fabsf(m) > 0.10f) a->cell[i][j] = C_LIP;          // gaps ~3 blocks wide
            }
        }
    for (int k = 0; k < 4; k++) {
        float th = 0.7854f + k * 1.5708f;
        float cx = 10 * cosf(th), cz = 10 * sinf(th);
        for (int di = -1; di <= 0; di++)
            for (int dj = -1; dj <= 0; dj++) {
                int i = (int)floorf(cx + 0.5f) + di + GOFF, j = (int)floorf(cz + 0.5f) + dj + GOFF;
                a->cell[i][j] = C_PILLAR;
            }
    }
    arena_fields(a);
}

static int los_pred(const Arena *a, float x0, float z0, float x1, float z1, int pillar_only) {
    float dx = x1 - x0, dz = z1 - z0;
    float L = sqrtf(dx * dx + dz * dz);
    int n = (int)(L * 4) + 1;
    for (int k = 1; k < n; k++) {
        float t = (float)k / n;
        int c = cell_at(a, x0 + dx * t, z0 + dz * t);
        if (pillar_only ? (c == C_PILLAR) : cell_h_blocks_los(c)) return 0;
    }
    return 1;
}
int los(const Arena *a, float x0, float z0, float x1, float z1) { return los_pred(a, x0, z0, x1, z1, 0); }
int pillar_between(const Arena *a, float x0, float z0, float x1, float z1) { return !los_pred(a, x0, z0, x1, z1, 1); }

// Spot on the far side of the nearest tall obstacle (relative to the threat at bx,bz).
void pillar_hide(const Arena *a, float px, float pz, float bx, float bz, float maxd, float *hx, float *hz, int *ok) {
    *ok = 0;
    float best = maxd;
    int R = (int)maxd + 1;
    int pi = (int)floorf(px) + GOFF, pj = (int)floorf(pz) + GOFF;
    for (int i = pi - R; i <= pi + R; i++)
        for (int j = pj - R; j <= pj + R; j++) {
            int c = cell_ij(a, i, j);
            if (c != C_PILLAR && c != C_TREE && c != C_ROCK) continue;
            float cx = i - GOFF + 0.5f, cz = j - GOFF + 0.5f;
            float dx = cx - bx, dz = cz - bz, L = sqrtf(dx * dx + dz * dz) + 1e-6f;
            float sx = cx + dx / L * 1.7f, sz = cz + dz / L * 1.7f;
            if (cell_at(a, sx, sz) != C_FLOOR || edge_dist(a, sx, sz) < 1.0f) continue;
            float d = dist2d(px, pz, sx, sz);
            if (d < best && !los(a, bx, bz, sx, sz)) { best = d; *hx = sx; *hz = sz; *ok = 1; }
        }
}

// ======================= physics =======================
static int blocked(const Arena *a, float x, float z, float r, float feet) {
    int i0 = (int)floorf(x - r) + GOFF, i1 = (int)floorf(x + r) + GOFF;
    int j0 = (int)floorf(z - r) + GOFF, j1 = (int)floorf(z + r) + GOFF;
    for (int i = i0; i <= i1; i++)
        for (int j = j0; j <= j1; j++) {
            int c = cell_ij(a, i, j);
            if (c != C_VOID && top_h(c) > feet + 0.01f) return 1;
        }
    return 0;
}
static float support(const Arena *a, float x, float z, float r, float feet) {
    float best = -100;
    int i0 = (int)floorf(x - r) + GOFF, i1 = (int)floorf(x + r) + GOFF;
    int j0 = (int)floorf(z - r) + GOFF, j1 = (int)floorf(z + r) + GOFF;
    for (int i = i0; i <= i1; i++)
        for (int j = j0; j <= j1; j++) {
            int c = cell_ij(a, i, j);
            if (c == C_VOID) continue;
            float t = top_h(c);
            if (t <= feet + 0.05f && t > best) best = t;
        }
    return best;
}
static void body_move(const Arena *a, Body *b, float r, float grav, float ax, float az, int fly) {
    b->vx += ax; b->vz += az;
    float nx = b->x + b->vx;
    if (!blocked(a, nx, b->z, r, b->y)) b->x = nx; else b->vx = 0;
    float nz = b->z + b->vz;
    if (!blocked(a, b->x, nz, r, b->y)) b->z = nz; else b->vz = 0;
    if (!fly) {
        float sup = support(a, b->x, b->z, r, b->y);
        float ny = b->y + b->vy;
        if (sup > -50 && ny <= sup) {
            b->y = sup; b->vy = 0; b->ground = 1;
        } else {
            if (b->ground) b->peak = b->y;
            b->y = ny; b->ground = 0;
            b->vy = (b->vy - grav) * 0.98f;
            if (b->y > b->peak) b->peak = b->y;
        }
    }
    float f = b->ground || fly ? 0.546f : 0.91f;
    b->vx *= f; b->vz *= f;
}

// ======================= combat =======================
float player_cd(const Player *p) { return clampf((float)p->since_swing / CFG.sword_cd, 0, 1); }

int mob_wind_left(const World *w, const Mob *m) {
    (void)w;
    if (m->state != ST_WINDUP) return 0;
    return m->wind_len - m->wind_done;
}

static void end_fight(World *w, int winner) {
    if (w->res.done) return;
    w->res.done = 1; w->res.winner = winner; w->res.ticks = w->tick;
}

static int hurt_player(World *w, int pi, float dmg, int src, float kx, float kz, float kh, float kv) {
    Player *p = &w->p[pi];
    if (!p->alive || w->tick < p->hurt_until || w->tick < p->inactive_until) return 0;
    if (src < A_GUST) dmg *= CFG.mob_dmg_mult;
    else if (src < A_NATK) dmg *= CFG.boss_dmg_mult;
    p->hp -= dmg;
    p->dmg_from[src] += dmg;
    p->last_src = src;
    p->hurt_until = w->tick + 10;
    if (kh > 0 || kv > 0) {
        float L = sqrtf(kx * kx + kz * kz) + 1e-6f;
        p->b.vx = p->b.vx * 0.5f + kx / L * kh;
        p->b.vz = p->b.vz * 0.5f + kz / L * kh;
        if (kv > 0) { p->b.vy = kv; if (p->b.ground) p->b.peak = p->b.y; p->b.ground = 0; }
        if (kh > 0.7f || kv > 0.6f) p->launched = 1;
    }
    if (p->hp <= 0) {
        p->alive = 0; p->hp = 0;
        if (src == A_NATK) w->res.edge_kill++;
        int any = 0;
        for (int k = 0; k < w->np; k++) any |= w->p[k].alive;
        if (!any) end_fight(w, 0);
    }
    return 1;
}

static void stun_mob(World *w, Mob *m, int len) {
    m->state = ST_STUN; m->st_t = 0; m->st_len = len;
    m->stuns++;
    if (m->kind == K_BOSS) {
        m->immune_until = w->tick + len + CFG.boss_immune;
        w->res.boss_stuns++;
    }
}

static void attack_finished(World *w, Mob *m, int rec) {
    m->state = ST_RECOVER; m->st_t = 0; m->st_len = rec;
    (void)w;
}

static void check_telegraph(World *w, Mob *m) {
    // The combat rule: every attack lands only after a full telegraph of >= 0.6 s.
    int elapsed = w->tick - m->wind_start;
    if (m->wind_len < 12 || elapsed < m->wind_len || m->wind_done < m->wind_len || m->state != ST_WINDUP) {
        w->res.telegraph_violations++;
        fprintf(stderr, "TELEGRAPH VIOLATION kind=%d atk=%d len=%d elapsed=%d\n", m->kind, m->atk, m->wind_len, elapsed);
        abort();
    }
}

static int hurt_mob(World *w, int mi, int pi, float dmg, int airborne, int sprint_kb) {
    Mob *m = &w->m[mi];
    Player *p = &w->p[pi];
    if (!m->alive || w->tick < m->hurt_until) return 0;
    m->hurt_until = w->tick + 10;
    int boss = m->kind == K_BOSS;
    if (boss) dmg *= m->state == ST_STUN ? CFG.boss_dmg_stun_mult : CFG.boss_dmg_normal_mult;
    else if (m->state == ST_RECOVER && m->kind == K_ARCHER) dmg *= 1.5f;
    if (m->kind == K_WATCHER && m->observed) dmg *= CFG.watch_obs_mult;
    m->hp -= dmg;
    p->dmg_dealt += dmg;
    if (m->state == ST_WINDUP) {
        if (!boss) {
            stun_mob(w, m, CFG.mob_stun); m->interrupted++; p->interrupts++; w->res.interrupts++;
        } else if (w->tick >= m->immune_until) {
            if (m->atk == A_INHALE) {
                if (mob_wind_left(w, m) <= 16) { stun_mob(w, m, CFG.boss_inhale_stun); m->interrupted++; p->interrupts++; w->res.interrupts++; }
            } else { stun_mob(w, m, CFG.boss_stun); m->interrupted++; p->interrupts++; w->res.interrupts++; }
        }
    } else if (boss && m->state == ST_RECOVER && m->atk == A_UPDRAFT && airborne && w->tick >= m->immune_until) {
        stun_mob(w, m, CFG.boss_updraft_stun); p->interrupts++; w->res.interrupts++;
    }
    if (!boss) {
        float dx = m->b.x - p->b.x, dz = m->b.z - p->b.z, L = sqrtf(dx * dx + dz * dz) + 1e-6f;
        float kb = 0.4f + (sprint_kb ? 0.5f : 0);
        if (m->kind == K_CHARGER) kb *= 0.4f; // hoglins resist knockback
        kb *= CFG.mob_kb_mult;
        m->b.vx = m->b.vx * 0.5f + dx / L * kb;
        m->b.vz = m->b.vz * 0.5f + dz / L * kb;
        if (m->b.ground) { m->b.vy = 0.36f; m->b.peak = m->b.y; m->b.ground = 0; }
    }
    if (boss && m->hp <= CFG.boss_quit_frac * m->maxhp) {
        w->res.boss_hp_frac = m->hp / m->maxhp;
        end_fight(w, 1);
    } else if (m->hp <= 0) {
        m->alive = 0; w->res.mobs_killed++;
    }
    return 1;
}

// ======================= mob executor =======================
static Player *mob_target(World *w, Mob *m) {
    if (m->target >= 0 && w->p[m->target].alive) return &w->p[m->target];
    float best = 1e9; int bi = -1;
    for (int i = 0; i < w->np; i++) {
        if (!w->p[i].alive) continue;
        float d = dist2d(m->b.x, m->b.z, w->p[i].b.x, w->p[i].b.z);
        if (d < best) { best = d; bi = i; }
    }
    m->target = bi;
    return bi >= 0 ? &w->p[bi] : 0;
}

static int observed(World *w, Mob *m) {
    for (int i = 0; i < w->np; i++) {
        Player *p = &w->p[i];
        if (!p->alive || w->tick < p->inactive_until) continue;
        float dx = m->b.x - p->b.x, dz = m->b.z - p->b.z, L = sqrtf(dx * dx + dz * dz);
        if (L > 40) continue;
        if (L < 0.5f) return 1;
        float c = (dx * cosf(p->b.yaw) + dz * sinf(p->b.yaw)) / L;
        if (c > 0.9063f && los(&w->ar, p->b.x, p->b.z, m->b.x, m->b.z)) return 1; // 50 degree cone
    }
    return 0;
}

static float mob_speed(const Mob *m) {
    switch (m->kind) {
    case K_SHOVER: return CFG.spd_shover / TPS;
    case K_ARCHER: return CFG.spd_archer / TPS;
    case K_WATCHER: return CFG.spd_watcher / TPS;
    case K_CHARGER: return CFG.spd_charger / TPS;
    }
    return CFG.boss_speed / TPS;
}

// steer toward (tx,tz) avoiding void and obstacles; returns accel via ax/az
static void steer(World *w, Mob *m, float tx, float tz, float spd, float *ax, float *az) {
    float dx = tx - m->b.x, dz = tz - m->b.z, L = sqrtf(dx * dx + dz * dz);
    *ax = *az = 0;
    if (L < 0.2f) return;
    float base = atan2f(dz, dx);
    static const float offs[] = {0, 0.5f, -0.5f, 1.0f, -1.0f, 1.6f, -1.6f, 2.2f, -2.2f};
    int boss = m->kind == K_BOSS;
    for (int k = 0; k < 9; k++) {
        float th = base + offs[k];
        float ux = cosf(th), uz = sinf(th);
        int ok = 1;
        for (float s = 0.6f; s <= 1.3f; s += 0.7f) {
            float px = m->b.x + ux * (m->r + s), pz = m->b.z + uz * (m->r + s);
            int c = cell_at(&w->ar, px, pz);
            if (c == C_VOID || top_h(c) > m->b.y + 0.01f) { ok = 0; break; }
            if (boss && (px * px + pz * pz) > 14.0f * 14.0f) { ok = 0; break; }
        }
        if (!ok) continue;
        float a = spd * (1 - 0.546f);
        if (L < spd * 2) a *= L / (spd * 2);
        *ax = ux * a; *az = uz * a;
        m->b.yaw = th;
        return;
    }
}

static void move_macro(World *w, Mob *m, Player *t, int act, float spd, float *ax, float *az, int boss) {
    float mx = m->b.x, mz = m->b.z, tx = t->b.x, tz = t->b.z;
    float dx = mx - tx, dz = mz - tz, d = sqrtf(dx * dx + dz * dz) + 1e-6f;
    float ux = dx / d, uz = dz / d; // target -> me
    float gx = mx, gz = mz;
    const Policy *pol = w->pol[m->kind];
    float stop = boss ? 2.0f + (pol->x[2] + 127) * (8.0f / 254) : 1.4f + (pol->x[2] + 127) * (6.0f / 254);
    int A_APP = boss ? BA_APPROACH : MA_APPROACH, A_RET = boss ? BA_RETREAT : MA_RETREAT;
    int A_FL = boss ? BA_CIRCLE_L : MA_FLANK_L, A_FR = boss ? BA_CIRCLE_R : MA_FLANK_R;
    if (act == A_APP) {
        if (d <= stop) { *ax = *az = 0; return; }
        gx = tx; gz = tz;
    } else if (act == A_RET) {
        gx = mx + ux * 3; gz = mz + uz * 3;
    } else if (act == A_FL || act == A_FR) {
        float s = act == A_FL ? 1 : -1;
        float R = clampf(stop, 2, 12);
        float tgx = -uz * s, tgz = ux * s;
        float rad = (R - d) * 0.5f;
        gx = mx + tgx * 2 + ux * rad; gz = mz + tgz * 2 + uz * rad;
    } else if (!boss && act == MA_INLAND) {
        float ix, iz; inland(&w->ar, tx, tz, &ix, &iz);
        gx = tx + ix * 1.8f; gz = tz + iz * 1.8f;
    } else if (!boss && act == MA_BEHIND) {
        gx = tx - cosf(t->b.yaw) * 2.2f; gz = tz - sinf(t->b.yaw) * 2.2f;
    } else { *ax = *az = 0; return; }
    steer(w, m, gx, gz, spd, ax, az);
}

static int attack_of_kind(int kind) {
    switch (kind) { case K_SHOVER: return A_SHOVE; case K_ARCHER: return A_BOLT; case K_WATCHER: return A_CLAW; default: return A_CHARGE; }
}

static void start_windup(World *w, Mob *m, int atk) {
    m->state = ST_WINDUP; m->atk = atk; m->seq++;
    m->wind_start = w->tick; m->wind_len = atk_wind_len(atk); m->wind_done = 0;
    m->uses[atk]++; w->res.atk_uses[atk]++;
    if (m->kind == K_BOSS) {
        int gap = w->tick - m->last_atk_end;
        if (gap > w->res.max_idle) w->res.max_idle = gap;
    }
}

static float lead_ticks(int8_t x, int windup) { return (x + 127) * (float)windup / 254.0f; }

// ---- ordinary mob features ----
static void mob_features(World *w, int mi, Player *t, int8_t f[AI_NF]) {
    Mob *m = &w->m[mi];
    float mx = m->b.x, mz = m->b.z, tx = t->b.x, tz = t->b.z;
    float dx = tx - mx, dz = tz - mz, d = sqrtf(dx * dx + dz * dz) + 1e-6f;
    float ox, oz; inland(&w->ar, tx, tz, &ox, &oz); // inland at target
    float ted = edge_dist(&w->ar, tx, tz), med = edge_dist(&w->ar, mx, mz);
    int L = los(&w->ar, mx, mz, tx, tz);
    // allies
    int nally = 0, ally_wind = 0; float best = 1e9, sep = 0;
    for (int k = 0; k < w->nm; k++) {
        Mob *o = &w->m[k];
        if (k == mi || !o->alive || o->kind == K_BOSS) continue;
        nally++;
        if (o->state == ST_WINDUP) ally_wind = 1;
        float od = dist2d(o->b.x, o->b.z, mx, mz);
        if (od < best) {
            best = od;
            float ax = o->b.x - tx, az = o->b.z - tz, al = sqrtf(ax * ax + az * az) + 1e-6f;
            sep = (ax * -dx + az * -dz) / (al * d);
        }
    }
    float face = (cosf(t->b.yaw) * -dx + sinf(t->b.yaw) * -dz) / d;
    float kindf = 0;
    switch (m->kind) {
    case K_SHOVER: kindf = ted < 3 ? 1 : 0; break;
    case K_ARCHER: kindf = (L && d >= 5 && d <= 18) ? 1 : 0; break;
    case K_WATCHER: kindf = m->observed ? 1 : 0; break;
    case K_CHARGER: {
        // would a charge along this line run off the island past the target?
        float ux = dx / d, uz = dz / d; int voidb = 0;
        for (float s = d; s < 14; s += 1) if (cell_at(&w->ar, mx + ux * s, mz + uz * s) == C_VOID) { voidb = 1; break; }
        kindf = voidb ? -1 : 1; break;
    }
    }
    f[0] = 127;
    f[1] = q8(d / 16);
    f[2] = q8(face);
    f[3] = q8(m->hp / m->maxhp);
    f[4] = q8(t->hp / 20);
    f[5] = L ? 127 : 0;
    f[6] = q8(clampf((6 - ted) / 6, 0, 1));
    f[7] = q8(clampf((4 - med) / 4, 0, 1));
    f[8] = q8(-(dx * ox + dz * oz) / d); // +1 when I'm inland of the target (a push goes toward the void)
    f[9] = q8(nally / 2.0f);
    f[10] = ally_wind ? 127 : 0;
    f[11] = q8(sep);
    f[12] = player_cd(t) > 0.9f ? 127 : 0;
    f[13] = (w->tick < t->hurt_until || !t->b.ground) ? 127 : 0;
    f[14] = q8((w->tick - m->last_atk_end) / 100.0f);
    f[15] = q8(kindf);
}

static int mob_can_attack(World *w, Mob *m, Player *t) {
    if (w->tick < m->cd_until[0]) return 0;
    float d = dist2d(m->b.x, m->b.z, t->b.x, t->b.z);
    switch (m->kind) {
    case K_SHOVER: return d <= 2.4f;
    case K_ARCHER: return d >= 5 && d <= 18 && los(&w->ar, m->b.x, m->b.z, t->b.x, t->b.z);
    case K_WATCHER: return d <= 2.2f && !m->observed;
    case K_CHARGER: return d >= 3 && d <= 13 && los(&w->ar, m->b.x, m->b.z, t->b.x, t->b.z);
    }
    return 0;
}

static void mob_decide(World *w, int mi, Player *t) {
    Mob *m = &w->m[mi];
    int8_t f[AI_NF];
    mob_features(w, mi, t, f);
    int8_t rowf[AI_MAX_ACT][AI_NROW];
    memset(rowf, 0, sizeof rowf);
    for (int a = 0; a < MA_N; a++) {
        rowf[a][0] = (m->prev_act == a) ? 127 : 0;
        rowf[a][1] = a <= MA_ATTACK_LEAD ? q8(clampf((w->tick - m->cd_until[0]) / 100.0f, 0, 1)) : 0;
    }
    uint16_t mask = (1u << MA_N) - 1;
    if (!mob_can_attack(w, m, t)) mask &= ~((1u << MA_ATTACK) | (1u << MA_ATTACK_LEAD));
    if (w->tick - m->last_atk_end > 160)  // anti-stall: no hanging back forever
        mask &= ~((1u << MA_RETREAT) | (1u << MA_FLANK_L) | (1u << MA_FLANK_R) | (1u << MA_HOLD));
    const Policy *pol = w->pol[m->kind];
    ai_net_t net = {(uint8_t)pol->type, MA_N, (uint8_t)pol->nh, pol->w};
    int act = ai_decide(&net, f, rowf, mask, 0);
    if (act < 0) act = MA_APPROACH;
    m->prev_act = act;
    if (act == MA_ATTACK || act == MA_ATTACK_LEAD) {
        int atk = attack_of_kind(m->kind);
        start_windup(w, m, atk);
        float lt = act == MA_ATTACK_LEAD ? lead_ticks(pol->x[0], m->wind_len) : 0;
        float ax = t->b.x + t->b.vx * lt, az = t->b.z + t->b.vz * lt;
        float dx = ax - m->b.x, dz = az - m->b.z, L = sqrtf(dx * dx + dz * dz) + 1e-6f;
        m->adx = dx / L; m->adz = dz / L; m->ax = ax; m->az = az;
        m->b.yaw = atan2f(dz, dx);
        m->action = MA_HOLD;
    } else m->action = act;
}

static void fire_mob(World *w, int mi) {
    Mob *m = &w->m[mi];
    Player *t = mob_target(w, m);
    check_telegraph(w, m);
    const Policy *pol = w->pol[m->kind];
    m->state = ST_ACTIVE;
    if (!t) { attack_finished(w, m, 10); return; }
    float dx = t->b.x - m->b.x, dz = t->b.z - m->b.z, d = sqrtf(dx * dx + dz * dz) + 1e-6f;
    float facing = (dx * m->adx + dz * m->adz) / d;
    int ti = (int)(t - w->p);
    switch (m->kind) {
    case K_SHOVER:
        if (d <= 2.6f && facing > 0.5f) hurt_player(w, ti, CFG.dmg_shove, A_SHOVE, m->adx, m->adz, CFG.shove_kb, 0.38f);
        attack_finished(w, m, 16); m->cd_until[0] = w->tick + 16 + 10;
        break;
    case K_WATCHER:
        if (d <= 2.6f && facing > 0.34f) hurt_player(w, ti, CFG.dmg_claw, A_CLAW, m->adx, m->adz, 0.4f, 0.36f);
        attack_finished(w, m, 20); m->cd_until[0] = w->tick + 20 + 10;
        break;
    case K_ARCHER: {
        int L = los(&w->ar, m->b.x, m->b.z, t->b.x, t->b.z);
        if (L && d >= 4 && d <= 20) {
            // aim chosen at release: direct, or led by the policy's lead factor
            float travel = d / 1.5f;
            float lt = m->action == MA_HOLD && m->prev_act == MA_ATTACK_LEAD ? lead_ticks(pol->x[0], (int)travel + 4) : 0;
            float ax = t->b.x + t->b.vx * lt, az = t->b.z + t->b.vz * lt;
            float ex = ax - m->b.x, ez = az - m->b.z, el = sqrtf(ex * ex + ez * ez) + 1e-6f;
            for (int k = 0; k < MAXPROJ; k++)
                if (!w->pr[k].alive) {
                    Proj *p = &w->pr[k];
                    p->alive = 1; p->x = m->b.x + ex / el * 0.6f; p->z = m->b.z + ez / el * 0.6f; p->y = 1.4f;
                    p->vx = ex / el * 1.5f; p->vz = ez / el * 1.5f; p->ttl = 16; p->owner = mi;
                    break;
                }
        }
        attack_finished(w, m, 20); m->cd_until[0] = w->tick + 20 + 16;
        break;
    }
    case K_CHARGER:
        m->sx = m->b.x; m->sz = m->b.z; m->charge_left = (int)(14 / (CFG.charge_speed / TPS));
        break;
    }
}

static void mob_update(World *w, int mi) {
    Mob *m = &w->m[mi];
    Player *t = mob_target(w, m);
    float ax = 0, az = 0;
    m->observed = m->kind == K_WATCHER ? observed(w, m) : 0;
    int frozen = m->kind == K_WATCHER && m->observed;
    switch (m->state) {
    case ST_STUN:
        if (++m->st_t >= m->st_len) { m->state = ST_IDLE; m->last_atk_end = w->tick; m->decide_at = w->tick; }
        break;
    case ST_RECOVER:
        if (++m->st_t >= m->st_len) { m->state = ST_IDLE; m->last_atk_end = w->tick; m->decide_at = w->tick; }
        break;
    case ST_WINDUP:
        if (!frozen) m->wind_done++;
        if (m->kind == K_SHOVER) { float a = mob_speed(m) * 0.3f * (1 - 0.546f); ax = m->adx * a; az = m->adz * a; }
        if (m->wind_done >= m->wind_len) fire_mob(w, mi);
        break;
    case ST_ACTIVE:
        if (m->kind == K_CHARGER) {
            float sp = CFG.charge_speed / TPS;
            if (m->b.ground) { m->b.vx = m->adx * sp; m->b.vz = m->adz * sp; }
            // obstacle ahead?
            float px = m->b.x + m->adx * (m->r + sp), pz = m->b.z + m->adz * (m->r + sp);
            int c = cell_at(&w->ar, px, pz);
            for (int i = 0; i < w->np; i++) {
                Player *p = &w->p[i];
                if (!p->alive) continue;
                if (dist2d(p->b.x, p->b.z, m->b.x, m->b.z) < m->r + 0.3f + 0.4f && fabsf(p->b.y - m->b.y) < 1.5f) {
                    hurt_player(w, i, CFG.dmg_charge, A_CHARGE, m->adx, m->adz, CFG.charge_kb, 0.45f);
                    m->charge_left = 0;
                }
            }
            if (c == C_ROCK || c == C_PILLAR) { m->b.vx = m->b.vz = 0; stun_mob(w, m, 60); break; }
            if (c == C_TREE) { m->b.vx = m->b.vz = 0; m->charge_left = 0; }
            if (--m->charge_left <= 0) { attack_finished(w, m, 24); m->cd_until[0] = w->tick + 24 + 20; m->b.vx *= 0.3f; m->b.vz *= 0.3f; }
        } else attack_finished(w, m, 10);
        break;
    case ST_IDLE:
        if (!t) break;
        if (w->tick >= m->decide_at) { mob_decide(w, mi, t); m->decide_at = w->tick + 5; }
        if (m->state == ST_IDLE && !frozen) move_macro(w, m, t, m->action, mob_speed(m), &ax, &az, 0);
        break;
    }
    if (frozen) { m->b.vx = m->b.vz = 0; ax = az = 0; }
    body_move(&w->ar, &m->b, m->r, 0.08f, ax, az, 0);
    if (m->b.y < -3) { m->alive = 0; w->res.mob_void_deaths++; w->res.mobs_killed++; }
}

// ======================= boss =======================
static const int BOSS_CD[BA_NATK] = {30, 60, 60, 140, 180};
static const int BOSS_ATK[BA_NATK] = {A_GUST, A_UPDRAFT, A_DIVE, A_SCORCH, A_INHALE};

static float boss_speed(const Mob *m) {
    float s = CFG.boss_speed / TPS;
    if (m->hp < 0.6f * m->maxhp) s *= CFG.boss_p2_speed_mult;
    return s;
}

static int boss_pick_target(World *w, Mob *m) {
    const Policy *pol = w->pol[K_BOSS];
    int best = -1; float bs = -1e9;
    for (int i = 0; i < w->np; i++) {
        Player *p = &w->p[i];
        if (!p->alive) continue;
        float d = dist2d(p->b.x, p->b.z, m->b.x, m->b.z);
        float s = pol->x[3] * (d / 20) + pol->x[4] * (p->hp / 20) + pol->x[5] * (p->b.ground ? 0 : 1) +
                  pol->x[6] * clampf((6 - edge_dist(&w->ar, p->b.x, p->b.z)) / 6, 0, 1) + pol->x[7] * (d - m->r < 3.5f ? 1 : 0);
        if (w->tick < p->inactive_until) s -= 1000;
        if (s > bs) { bs = s; best = i; }
    }
    return best;
}

static void boss_features(World *w, Mob *m, Player *t, int8_t f[AI_NF]) {
    float mx = m->b.x, mz = m->b.z, tx = t->b.x, tz = t->b.z;
    float dx = tx - mx, dz = tz - mz, d = sqrtf(dx * dx + dz * dz) + 1e-6f;
    int cl = 0;
    for (int i = 0; i < w->np; i++) {
        Player *o = &w->p[i];
        if (o == t || !o->alive) continue;
        if (dist2d(o->b.x, o->b.z, tx, tz) < 5) cl++;
    }
    float ox, oz; inland(&w->ar, tx, tz, &ox, &oz);
    int pillar_near = 0;
    for (int k = 0; k < 4; k++) {
        float th = 0.7854f + k * 1.5708f;
        if (dist2d(tx, tz, 10 * cosf(th), 10 * sinf(th)) < 3.5f) pillar_near = 1;
    }
    float tv = sqrtf(t->b.vx * t->b.vx + t->b.vz * t->b.vz);
    f[0] = 127;
    f[1] = q8(d / 20);
    f[2] = q8(cl / 2.0f);
    f[3] = q8(m->hp / m->maxhp);
    f[4] = los(&w->ar, mx, mz, tx, tz) ? 127 : 0;
    f[5] = q8(clampf((6 - edge_dist(&w->ar, tx, tz)) / 6, 0, 1));
    f[6] = q8(clampf((6 - edge_dist(&w->ar, mx, mz)) / 6, 0, 1));
    f[7] = q8(clampf((m->immune_until - w->tick) / (float)CFG.boss_immune, 0, 1));
    f[8] = t->b.ground ? 0 : 127;
    f[9] = d - m->r < 3.6f ? 127 : 0;
    f[10] = pillar_near ? 127 : 0;
    f[11] = q8(t->hp / 20);
    f[12] = q8(tv / 0.28f);
    f[13] = player_cd(t) > 0.9f ? 127 : 0;
    f[14] = q8((w->tick - m->last_atk_end) / 100.0f);
    f[15] = q8(-(dx * ox + dz * oz) / d);
}

static void boss_decide(World *w, Mob *m) {
    int ti = boss_pick_target(w, m);
    if (ti < 0) return;
    m->target = ti;
    Player *t = &w->p[ti];
    int8_t f[AI_NF];
    boss_features(w, m, t, f);
    int8_t rowf[AI_MAX_ACT][AI_NROW];
    memset(rowf, 0, sizeof rowf);
    uint16_t mask = (1u << BA_N) - 1;
    float d = dist2d(m->b.x, m->b.z, t->b.x, t->b.z);
    int phase2 = m->hp < 0.6f * m->maxhp;
    int any_atk = 0;
    for (int a = 0; a < BA_NATK; a++) {
        int ok = w->tick >= m->cd_until[a];
        if (a >= BA_SCORCH && !phase2) ok = 0;
        if (m->prev_act == a && m->repeat >= 2) ok = 0;   // never three in a row
        if (a == BA_GUST && d > 18) ok = 0;
        if (a == BA_UPDRAFT && d > 20) ok = 0;
        if (a == BA_DIVE && (d < 4 || d > 24)) ok = 0;
        if (!ok) mask &= ~(1u << a); else any_atk = 1;
        rowf[a][0] = m->prev_act == a ? 127 : 0;
        rowf[a][1] = q8(clampf((w->tick - m->cd_until[a]) / 100.0f, 0, 1));
    }
    if (CFG.boss_leash > 0 && d > CFG.boss_leash) mask &= ~(1u << BA_RETREAT);   // no kiting away
    if (any_atk && w->tick - m->last_atk_end > 100)
        mask &= (1u << BA_NATK) - 1;  // anti-stall: must attack
    const Policy *pol = w->pol[K_BOSS];
    ai_net_t net = {(uint8_t)pol->type, BA_N, (uint8_t)pol->nh, pol->w};
    int act = ai_decide(&net, f, rowf, mask, 0);
    if (act < 0) act = BA_APPROACH;
    if (act < BA_NATK) {
        if (m->prev_act == act) m->repeat++; else { m->prev_act = act; m->repeat = 1; }
        start_windup(w, m, BOSS_ATK[act]);
        m->action = act;
        float lt = 0;
        if (act == BA_GUST) lt = lead_ticks(pol->x[0], m->wind_len);
        if (act == BA_UPDRAFT) lt = lead_ticks(pol->x[1], m->wind_len);
        float ax = t->b.x + t->b.vx * lt, az = t->b.z + t->b.vz * lt;
        float r2 = sqrtf(ax * ax + az * az);
        if (r2 > 16) { ax *= 16 / r2; az *= 16 / r2; }
        float dx = ax - m->b.x, dz = az - m->b.z, L = sqrtf(dx * dx + dz * dz) + 1e-6f;
        m->ax = ax; m->az = az; m->adx = dx / L; m->adz = dz / L;
        m->b.yaw = atan2f(dz, dx);
    } else m->action = act;
}

static void boss_fire(World *w, Mob *m) {
    check_telegraph(w, m);
    switch (m->atk) {
    case A_GUST:
        for (int i = 0; i < w->np; i++) {
            Player *p = &w->p[i];
            if (!p->alive) continue;
            float rx = p->b.x - m->b.x, rz = p->b.z - m->b.z;
            float along = rx * m->adx + rz * m->adz, perp = fabsf(-rx * m->adz + rz * m->adx);
            if (along > 0 && along < 18 && perp < 1.2f + 0.3f && p->b.y < 3)
                hurt_player(w, i, CFG.gust_dmg, A_GUST, m->adx, m->adz, CFG.gust_push, 0.3f);
        }
        attack_finished(w, m, CFG.rec_gust);
        break;
    case A_UPDRAFT:
        for (int i = 0; i < w->np; i++) {
            Player *p = &w->p[i];
            if (!p->alive || w->tick < p->inactive_until) continue;
            if (dist2d(p->b.x, p->b.z, m->ax, m->az) < 3.0f + 0.3f) {
                p->b.vy = CFG.updraft_vy; p->b.peak = p->b.y; p->b.ground = 0; p->launched = 1;
                float dx = p->b.x - m->ax, dz = p->b.z - m->az, L = sqrtf(dx * dx + dz * dz) + 1e-3f;
                p->b.vx += dx / L * 0.08f; p->b.vz += dz / L * 0.08f;
            }
        }
        attack_finished(w, m, CFG.rec_updraft);
        break;
    case A_DIVE: {
        m->sx = m->b.x; m->sz = m->b.z;
        m->state = ST_ACTIVE; m->st_t = 0;
        return;
    }
    case A_SCORCH:
        for (int i = 0; i < w->np; i++) {
            Player *p = &w->p[i];
            if (p->alive && dist2d(p->b.x, p->b.z, m->b.x, m->b.z) > 4.0f)
                hurt_player(w, i, CFG.scorch_dmg, A_SCORCH, 0, 0, 0, 0);
        }
        attack_finished(w, m, CFG.rec_scorch);
        break;
    case A_INHALE:
        for (int i = 0; i < w->np; i++) {
            Player *p = &w->p[i];
            if (p->alive && dist2d(p->b.x, p->b.z, m->b.x, m->b.z) < 20 && los(&w->ar, m->b.x, m->b.z, p->b.x, p->b.z))
                hurt_player(w, i, CFG.inhale_dmg, A_INHALE, m->b.x - p->b.x, m->b.z - p->b.z, 0.2f, 0);
        }
        attack_finished(w, m, CFG.rec_inhale);
        break;
    }
    m->state = ST_RECOVER;
}

static void boss_update(World *w, int mi) {
    Mob *m = &w->m[mi];
    float ax = 0, az = 0;
    switch (m->state) {
    case ST_STUN:
    case ST_RECOVER:
        if (++m->st_t >= m->st_len) {
            if (m->action < BA_NATK && m->cd_until[m->action] < w->tick + BOSS_CD[m->action] / 2)
                m->cd_until[m->action] = w->tick + BOSS_CD[m->action];
            m->state = ST_IDLE; m->last_atk_end = w->tick; m->decide_at = w->tick;
        }
        break;
    case ST_WINDUP:
        m->wind_done++;
        if (m->atk == A_INHALE) {
            for (int i = 0; i < w->np; i++) {
                Player *p = &w->p[i];
                if (!p->alive || w->tick < p->inactive_until) continue;
                float dx = m->b.x - p->b.x, dz = m->b.z - p->b.z, L = sqrtf(dx * dx + dz * dz) + 1e-6f;
                if (L < 20 && L > 1.5f && los(&w->ar, m->b.x, m->b.z, p->b.x, p->b.z)) {
                    float pull = CFG.inhale_pull * (p->b.ground ? 1 : 0.3f);
                    p->b.vx += dx / L * pull; p->b.vz += dz / L * pull;
                }
            }
        }
        if (m->atk == A_DIVE && m->wind_done == m->wind_len - DIVE_LOCK_BEFORE && m->target >= 0) {
            m->ax = w->p[m->target].b.x; m->az = w->p[m->target].b.z;   // the marker appears: position locked
        }
        if (m->wind_done >= m->wind_len) boss_fire(w, m);
        break;
    case ST_ACTIVE: { // dive flight
        float dx = m->ax - m->b.x, dz = m->az - m->b.z, L = sqrtf(dx * dx + dz * dz);
        float sp = 1.1f;
        if (L <= sp) {
            m->b.x = m->ax; m->b.z = m->az;
            for (int i = 0; i < w->np; i++) {
                Player *p = &w->p[i];
                if (!p->alive) continue;
                float pd = dist2d(p->b.x, p->b.z, m->ax, m->az);
                if (pd < 2.0f + 0.3f) hurt_player(w, i, CFG.dive_dmg, A_DIVE, p->b.x - m->ax, p->b.z - m->az, 0.6f, 0.4f);
            }
            attack_finished(w, m, CFG.rec_dive);
        } else {
            float nx = m->b.x + dx / L * sp, nz = m->b.z + dz / L * sp;
            if (blocked(&w->ar, nx, nz, m->r, 0)) {
                int pil = 0;
                for (float ox = -m->r; ox <= m->r; ox += m->r)
                    for (float oz = -m->r; oz <= m->r; oz += m->r)
                        if (cell_at(&w->ar, nx + ox, nz + oz) == C_PILLAR) pil = 1;
                if (pil) {   // slammed into a pillar
                    stun_mob(w, m, CFG.boss_dive_stun);
                } else {     // stopped by the lip: lands where it is
                    m->ax = m->b.x; m->az = m->b.z;
                }
            } else { m->b.x = nx; m->b.z = nz; }
        }
        m->b.vx = m->b.vz = 0;
        return;
    }
    case ST_IDLE:
        if (w->tick >= m->decide_at) { boss_decide(w, m); m->decide_at = w->tick + 4; }
        if (m->state == ST_IDLE && m->target >= 0 && w->p[m->target].alive)
            move_macro(w, m, &w->p[m->target], m->action, boss_speed(m), &ax, &az, 1);
        break;
    }
    body_move(&w->ar, &m->b, m->r, 0, ax, az, 1);
    float r2 = sqrtf(m->b.x * m->b.x + m->b.z * m->b.z);
    if (r2 > 14) { m->b.x *= 14 / r2; m->b.z *= 14 / r2; }
}

// ======================= players =======================
static void player_apply(World *w, int pi) {
    Player *p = &w->p[pi];
    BotState *s = &p->s;
    if (!p->alive) return;
    p->since_swing++;
    int active = w->tick >= p->inactive_until;
    float ax = 0, az = 0;
    if (active) {
        // turn (max 60 deg per tick)
        float dy = s->in_yaw - p->b.yaw;
        while (dy > 3.14159f) dy -= 6.28318f;
        while (dy < -3.14159f) dy += 6.28318f;
        if (dy > 1.05f) dy = 1.05f;
        if (dy < -1.05f) dy = -1.05f;
        p->b.yaw += dy;
        float L = sqrtf(s->in_dx * s->in_dx + s->in_dz * s->in_dz);
        if (L > 1e-3f) {
            p->sprinting = s->in_sprint;
            float a = p->b.ground ? (s->in_sprint ? 0.1274f : 0.098f) : (s->in_sprint ? 0.026f : 0.02f);
            ax = s->in_dx / L * a; az = s->in_dz / L * a;
        } else p->sprinting = 0;
        if (s->in_jump && p->b.ground) {
            p->b.vy = 0.42f; p->b.peak = p->b.y; p->b.ground = 0;
            if (p->sprinting) { p->b.vx += cosf(p->b.yaw) * 0.2f; p->b.vz += sinf(p->b.yaw) * 0.2f; }
        }
        if (s->in_attack >= 0 && s->in_attack < w->nm) {
            Mob *m = &w->m[s->in_attack];
            float c = player_cd(p);
            p->swings++;
            p->since_swing = 0;
            if (m->alive) {
                float dx = m->b.x - p->b.x, dz = m->b.z - p->b.z, d = sqrtf(dx * dx + dz * dz) + 1e-6f;
                float facing = (dx * cosf(p->b.yaw) + dz * sinf(p->b.yaw)) / d;
                int inreach = d - m->r <= 3.0f && (facing > 0.5f || d < m->r + 0.8f);
                if (inreach && rng_f(&w->rng) >= p->bp.miss) {
                    float dmg = CFG.sword_dmg * (0.2f + 0.8f * c * c);
                    int crit = !p->b.ground && p->b.vy < 0 && c > 0.9f;
                    if (crit) dmg *= 1.5f;
                    int skb = p->sprinting && c > 0.9f;
                    if (hurt_mob(w, s->in_attack, pi, dmg, !p->b.ground, skb)) p->hits++;
                    if (skb) p->sprinting = 0;
                }
            }
        }
    }
    int was_ground = p->b.ground;
    body_move(&w->ar, &p->b, 0.3f, 0.07f, ax, az, 0);
    if (p->b.ground) {
        if (!was_ground) {
            float fall = p->b.peak - p->b.y;
            if (fall > 5.0f) hurt_player(w, pi, ceilf((fall - 5.0f) * 0.75f), A_NATK + 1, 0, 0, 0, 0);
            p->launched = 0;
        }
        p->b.peak = p->b.y;
        if (edge_dist(&w->ar, p->b.x, p->b.z) > 1.0f) { p->safe_x = p->b.x; p->safe_z = p->b.z; }
    }
    if (p->b.y < -3) {
        // fell into the void
        w->res.void_events++;
        float dmg;
        int was_inactive = p->hurt_until;
        p->hurt_until = 0;
        if (w->ar.type == AR_BOSS) {
            dmg = CFG.deck_fall_dmg;
            float th = atan2f(p->b.z, p->b.x);
            p->b.x = 13.5f * cosf(th); p->b.z = 13.5f * sinf(th);
            p->inactive_until = w->tick + 20;
        } else {
            dmg = 3.0f * (float)(1 << (p->void_falls < 4 ? p->void_falls : 4));
            p->void_falls++;
            float ix, iz; inland(&w->ar, p->safe_x, p->safe_z, &ix, &iz);
            p->b.x = p->safe_x + ix * 1.5f; p->b.z = p->safe_z + iz * 1.5f;
            p->inactive_until = w->tick + 30;  // falling back from the sky
        }
        (void)was_inactive;
        p->b.y = 0; p->b.vx = p->b.vy = p->b.vz = 0; p->b.ground = 1; p->b.peak = 0; p->launched = 0;
        int keep = p->inactive_until;
        p->inactive_until = 0;
        hurt_player(w, pi, dmg, A_NATK, 0, 0, 0, 0);
        p->inactive_until = keep;
        p->hurt_until = keep;
    }
    if (p->alive && w->tick % CFG.regen_ticks == 0 && p->hp < 20) p->hp = fminf(20, p->hp + 1);
}

static void proj_update(World *w) {
    for (int k = 0; k < MAXPROJ; k++) {
        Proj *pr = &w->pr[k];
        if (!pr->alive) continue;
        for (int sub = 0; sub < 3 && pr->alive; sub++) {
            pr->x += pr->vx / 3; pr->z += pr->vz / 3;
            int c = cell_at(&w->ar, pr->x, pr->z);
            if (cell_h_blocks_los(c)) { pr->alive = 0; break; }
            for (int i = 0; i < w->np; i++) {
                Player *p = &w->p[i];
                if (!p->alive || w->tick < p->inactive_until) continue;
                if (dist2d(p->b.x, p->b.z, pr->x, pr->z) < 0.3f + 0.15f && pr->y > p->b.y && pr->y < p->b.y + 1.8f) {
                    hurt_player(w, i, CFG.dmg_bolt, A_BOLT, pr->vx, pr->vz, 0.3f, 0.2f);
                    pr->alive = 0; break;
                }
            }
        }
        if (--pr->ttl <= 0) pr->alive = 0;
    }
}

// ======================= setup / loop =======================
static void init_player(World *w, int i, float x, float z, const BotParams *bp) {
    Player *p = &w->p[i];
    memset(p, 0, sizeof *p);
    p->alive = 1; p->hp = 20; p->b.x = x; p->b.z = z; p->b.ground = 1;
    p->since_swing = 100; p->bp = *bp; p->safe_x = x; p->safe_z = z;
    p->s.in_attack = -1; p->s.focus = -1;
    for (int k = 0; k < MAXM; k++) p->s.seen_seq[k] = -1;
    p->b.yaw = atan2f(-z, -x);
}

static void init_mob(World *w, int i, int kind, float x, float z) {
    Mob *m = &w->m[i];
    memset(m, 0, sizeof *m);
    m->alive = 1; m->kind = kind; m->b.x = x; m->b.z = z; m->b.ground = 1;
    m->target = -1; m->prev_act = -1;
    switch (kind) {
    case K_SHOVER: m->maxhp = CFG.hp_shover; m->r = 0.3f; m->h = 1.95f; break;
    case K_ARCHER: m->maxhp = CFG.hp_archer; m->r = 0.3f; m->h = 1.99f; break;
    case K_WATCHER: m->maxhp = CFG.hp_watcher; m->r = 0.45f; m->h = 2.7f; break;
    case K_CHARGER: m->maxhp = CFG.hp_charger; m->r = 0.7f; m->h = 1.4f; break;
    case K_BOSS: m->maxhp = CFG.boss_hp + CFG.boss_hp_extra * (w->np - 1); m->r = 0.75f; m->h = 4.4f; break;
    }
    m->hp = m->maxhp;
    m->last_atk_end = 0;
    m->decide_at = 0;
}

void world_boss(World *w, uint64_t seed, int np, const BotParams *bp, const Policy *boss) {
    memset(w, 0, sizeof *w);
    w->rng.s = seed * 0x9E3779B97F4A7C15ULL + 12345;
    arena_boss(&w->ar);
    w->np = np;
    for (int i = 0; i < np; i++) {
        float th = 3.14159f + (i - (np - 1) * 0.5f) * 0.6f + (rng_f(&w->rng) - 0.5f) * 0.5f;
        init_player(w, i, 11 * cosf(th), 11 * sinf(th), &bp[i]);
    }
    w->pol[K_BOSS] = boss;
    w->nm = 1; w->boss_idx = 0;
    init_mob(w, 0, K_BOSS, 0, 0);
    w->m[0].last_atk_end = 40; // short opening pause
}

void world_mobs(World *w, uint64_t seed, const int *kinds, int nk, const BotParams *bp, Policy *const *mobpol) {
    memset(w, 0, sizeof *w);
    w->rng.s = seed * 0x9E3779B97F4A7C15ULL + 777;
    arena_island(&w->ar, &w->rng);
    w->np = 1;
    init_player(w, 0, 0.5f, 0.5f, bp);
    for (int k = 0; k < 4; k++) w->pol[k] = mobpol[k];
    w->nm = nk; w->boss_idx = -1;
    for (int i = 0; i < nk; i++) {
        float x = 0, z = 0;
        for (int tries = 0; tries < 200; tries++) {
            float th = rng_f(&w->rng) * 6.2832f, d = 8 + rng_f(&w->rng) * 8;
            x = cosf(th) * d; z = sinf(th) * d;
            if (cell_at(&w->ar, x, z) == C_FLOOR && edge_dist(&w->ar, x, z) > 1.5f) break;
        }
        init_mob(w, i, kinds[i], x, z);
        w->m[i].decide_at = rng_i(&w->rng, 5);
        w->m[i].last_atk_end = 0;
    }
    w->p[0].b.yaw = rng_f(&w->rng) * 6.2832f;
}

void world_step(World *w) {
    w->tick++;
    for (int i = 0; i < w->np; i++) { player_apply(w, i); if (w->res.done) return; }
    for (int i = 0; i < w->np; i++) bot_think(w, i);
    for (int i = 0; i < w->nm; i++) {
        if (!w->m[i].alive) continue;
        if (w->m[i].kind == K_BOSS) boss_update(w, i); else mob_update(w, i);
        if (w->res.done) return;
    }
    proj_update(w);
    if (w->res.done) return;
    if (w->boss_idx < 0) {
        int any = 0;
        for (int i = 0; i < w->nm; i++) any |= w->m[i].alive;
        if (!any) end_fight(w, 1);
    }
    int lim = w->boss_idx >= 0 ? CFG.fight_ticks_boss : CFG.fight_ticks_mobs;
    if (w->tick >= lim) end_fight(w, 2);
}

void world_run(World *w) {
    while (!w->res.done) world_step(w);
    for (int i = 0; i < w->np; i++) w->res.end_hp[i] = w->p[i].alive ? w->p[i].hp : 0;
    if (w->boss_idx >= 0 && w->res.boss_hp_frac == 0) w->res.boss_hp_frac = w->m[0].hp / w->m[0].maxhp;
}
