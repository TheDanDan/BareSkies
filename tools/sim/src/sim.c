// BareSkies combat simulator v2: players, ordinary mobs, Wick, rules. Host only, 20 TPS, deterministic.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sim.h"

Cfg CFG;

void cfg_default(Cfg *c) {
    memset(c, 0, sizeof *c);
    Rules *r = &c->r;
    r->edit_lock = r->dmg_windows = r->parry_forfeit = r->anchor_limit = r->skycatch_off = r->pending_hits = 1;
    r->landing_return = r->health_persist = r->fight_lock = r->roster_fixed = r->no_regen = r->counted_gate = 1;
    r->caulker_invuln = r->stoker_puff = r->deckhand_gaff = r->mob_disengage = 1;
    Knobs *k = &c->k;
    k->wk_hp_base = WK_HP_BASE; k->wk_hp_per = WK_HP_PER; k->wk_idle_p1 = WK_IDLE_P1; k->wk_idle_p2 = WK_IDLE_P2;
    k->wk_opening = WK_OPENING; k->soup_credits = WK_SOUP_CREDITS; k->weapon = DMG_IRON;
    k->fight_ticks_mobs = 150 * TPS; k->fight_ticks_wick = 15 * 60 * TPS;
    k->max_attempts = 1; k->reclimb_ticks = 60 * TPS;
}

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static void norm2(float *x, float *z) { float L = sqrtf(*x * *x + *z * *z); if (L > 1e-6f) { *x /= L; *z /= L; } }

// ======================= physics =======================
static int cell_ij(const Arena *a, int i, int j) {
    if (i < 0 || j < 0 || i >= GRID || j >= GRID) return C_VOID;
    return a->cell[i][j];
}
// Is a body (radius r, height h, feet y) blocked at (x,z)? stepup: how high it may step.
static int blocked(const Arena *a, float x, float z, float r, float h, float feet, float stepup) {
    int i0 = (int)floorf(x - r) + GOFF, i1 = (int)floorf(x + r) + GOFF;
    int j0 = (int)floorf(z - r) + GOFF, j1 = (int)floorf(z + r) + GOFF;
    for (int i = i0; i <= i1; i++)
        for (int j = j0; j <= j1; j++) {
            if (cell_ij(a, i, j) == C_VOID) continue;
            if (a->top[i][j] > feet + stepup + 0.01f) return 1;
            int rf = a->roof[i][j];
            if (rf && feet < rf + 1 && feet + h > rf) return 1;
        }
    return 0;
}
static float support(const Arena *a, float x, float z, float r, float feet, float stepup) {
    float best = -100;
    int i0 = (int)floorf(x - r) + GOFF, i1 = (int)floorf(x + r) + GOFF;
    int j0 = (int)floorf(z - r) + GOFF, j1 = (int)floorf(z + r) + GOFF;
    for (int i = i0; i <= i1; i++)
        for (int j = j0; j <= j1; j++) {
            if (cell_ij(a, i, j) == C_VOID) continue;
            float t = a->top[i][j];
            if (t <= feet + stepup + 0.05f && t > best) best = t;
        }
    return best;
}
// horizontal move with collision; returns 1 if fully moved
static int move_h(const Arena *a, Body *b, float r, float h, float dx, float dz, float stepup) {
    int ok = 1;
    if (!blocked(a, b->x + dx, b->z, r, h, b->y, stepup)) b->x += dx; else { ok = 0; b->vx = 0; }
    if (!blocked(a, b->x, b->z + dz, r, h, b->y, stepup)) b->z += dz; else { ok = 0; b->vz = 0; }
    if (stepup > 0) { float s = support(a, b->x, b->z, r, b->y, stepup); if (s > b->y && s <= b->y + stepup + 0.05f) b->y = s; }
    return ok;
}
static void body_step(const Arena *a, Body *b, float r, float h, float grav, float ax, float az, float stepup) {
    b->vx += ax; b->vz += az;
    move_h(a, b, r, h, b->vx, b->vz, stepup);
    float sup = support(a, b->x, b->z, r, b->y, stepup > 0.6f ? stepup : 0.0f);
    float ny = b->y + b->vy;
    // ceiling
    if (b->vy > 0 && blocked(a, b->x, b->z, r, h, ny, 0)) { ny = b->y; b->vy = 0; }
    if (sup > -50 && ny <= sup) { b->y = sup; b->vy = 0; b->ground = 1; }
    else {
        if (b->ground) b->peak = b->y;
        b->y = ny; b->ground = 0; b->vy = (b->vy - grav) * 0.98f;
        if (b->y > b->peak) b->peak = b->y;
    }
    float f = b->ground ? 0.546f : 0.91f;
    b->vx *= f; b->vz *= f;
}

// ======================= helpers =======================
static float eye(const Player *p) { return p->b.y + 1.62f; }
static float torso(const Player *p) { return p->b.y + 1.0f; }
static int deck(const World *w) { return w->ar.type == AR_DECK; }

static void end_fight(World *w, int winner) {
    if (w->res.done) return;
    w->res.done = 1; w->res.winner = winner; w->res.ticks = w->tick;
}

// distance from player's eye to nearest point of a vertical cylinder
static float reach_to(const Player *p, float cx, float cz, float r, float y0, float h, float *nx, float *ny, float *nz) {
    float dx = cx - p->b.x, dz = cz - p->b.z, d = sqrtf(dx * dx + dz * dz);
    float hd = fmaxf(0, d - r);
    float e = eye(p), yy = clampf(e, y0, y0 + h);
    if (nx) { float k = d > 1e-6f ? hd / d : 0; *nx = p->b.x + dx * k; *nz = p->b.z + dz * k; *ny = yy; }
    float vy = yy - e;
    return sqrtf(hd * hd + vy * vy);
}

static int player_targetable(const World *w, const Player *p) {
    return p->present && p->alive && !p->creative && w->tick >= p->shield_until && w->tick >= p->inactive_until;
}

// Damage to a player. src < A_GALE: ordinary mob (i-frames 16 t). Wick attacks ignore i-frames.
// kb: swept knockback distance in blocks along (kx,kz).
static int hurt_player(World *w, int pi, float dmg, int src, float kx, float kz, float kb) {
    Player *p = &w->p[pi];
    if (!p->present || !p->alive || p->creative) return 0;
    int ordinary = src < A_GALE;
    if (ordinary && w->tick < p->iframe_until) return 0;
    p->hp -= dmg;
    p->dmg_from[src] += dmg;
    if (ordinary) p->iframe_until = w->tick + T_PLAYER_IFRAMES;
    if (kb > 0 && w->tick >= p->kb_gate_until) {
        norm2(&kx, &kz);
        p->kb_left = 10; p->kbx = kx * kb / 10; p->kbz = kz * kb / 10;
        p->kb_gate_until = w->tick + T_KB_GATE;
    }
    if (p->hp <= 0) {
        p->hp = 0; p->alive = 0; p->deaths++; w->res.deaths++;
        if (src == SRC_VOID || src == SRC_RETURN) w->res.edge_kill++;
        p->dead_at = w->tick;
    }
    return 1;
}

static void check_telegraph(World *w, int start, int len, int done) {
    if (len < 12 || w->tick - start < len || done < len) {
        w->res.telegraph_violations++;
        fprintf(stderr, "TELEGRAPH VIOLATION len=%d elapsed=%d done=%d\n", len, w->tick - start, done);
        abort();
    }
}

// ======================= ordinary mobs =======================
static float mob_feet(const Mob *m) { return m->b.y; }
static float mob_speed(const Mob *m) {
    switch (m->kind) { case K_DECKHAND: return DH_SPEED / TPS; case K_CAULKER: return CK_SPEED / TPS;
    case K_BOLTER: return BO_SPEED / TPS; default: return ST_SPEED / TPS; }
}
static float mob_aggro(const Mob *m) {
    switch (m->kind) { case K_DECKHAND: return DH_AGGRO; case K_CAULKER: return CK_AGGRO; case K_BOLTER: return BO_AGGRO; default: return ST_AGGRO; }
}
static int mob_vulnerable(const Mob *m) {
    if (m->kind == K_CAULKER && CFG.r.caulker_invuln)
        return m->state == MS_TELL || m->state == MS_RECOVER || m->state == MS_OPEN || m->state == MS_DORMANT || m->state == MS_STUN;
    return 1;
}
static Player *mob_target(World *w, Mob *m) {
    if (m->target >= 0 && w->p[m->target].alive && w->p[m->target].present) return &w->p[m->target];
    float best = 1e9; int bi = -1;
    for (int i = 0; i < w->np; i++) {
        Player *p = &w->p[i];
        if (!player_targetable(w, p)) continue;
        float d = dist2d(m->b.x, m->b.z, p->b.x, p->b.z);
        if (d < best && d <= mob_aggro(m) + 6) { best = d; bi = i; }
    }
    m->target = bi;
    return bi >= 0 ? &w->p[bi] : 0;
}
static int mob_ray(World *w, Mob *m, Player *p) {
    return ray_clear(&w->ar, m->b.x, m->b.y + m->h * 0.6f, m->b.z, p->b.x, torso(p), p->b.z);
}
static int tokens_used(World *w, int pi, int except) {
    int n = 0;
    for (int k = 0; k < w->nm; k++)
        if (k != except && w->m[k].alive && w->m[k].target == pi && w->m[k].state == MS_TELL) n++;
    return n;
}

// docs steering: 8 headings, take the one that most reduces distance to the goal; floor within a 3-block drop,
// step up <= 1, never over void.
static void mob_steer(World *w, Mob *m, float gx, float gz, float spd) {
    float bestd = dist2d(m->b.x, m->b.z, gx, gz);
    if (bestd < 0.3f) return;
    float bx = 0, bz = 0; int found = 0;
    for (int k = 0; k < 8; k++) {
        float th = k * 0.7854f, ux = cosf(th), uz = sinf(th);
        float nx = m->b.x + ux * spd, nz = m->b.z + uz * spd;
        float px = m->b.x + ux * (m->r + 0.4f), pz = m->b.z + uz * (m->r + 0.4f);
        float t = col_top(&w->ar, px, pz);
        if (t < -50 || t < m->b.y - 3) continue;
        if (m->kind != K_STOKER && t > m->b.y + 1.01f) continue;
        if (blocked(&w->ar, nx, nz, m->r, m->h, m->b.y, m->kind == K_STOKER ? 0 : 1.0f)) continue;
        float d = dist2d(nx, nz, gx, gz);
        if (d < bestd - 1e-4f) { bestd = d; bx = ux; bz = uz; found = 1; }
    }
    if (!found) return;
    move_h(&w->ar, &m->b, m->r, m->h, bx * spd, bz * spd, m->kind == K_STOKER ? 0 : 1.0f);
    m->b.yaw = atan2f(bz, bx);
}

static void stagger_mob(World *w, Mob *m) {
    w->res.staggers++;
    if (m->kind == K_CAULKER) { m->state = MS_OPEN; m->timer = CFG.k.weapon >= DMG_BLADE ? 80 : CK_OPEN_STAGGER; m->dormant_next = 1; }
    else { m->state = MS_STUN; m->timer = CFG.k.weapon >= DMG_BLADE ? T_STAGGER_BLADE : T_STAGGER; }
    m->ready[m->atk_slot] = w->tick + 40;
}

static int mob_staggerable(const Mob *m) {
    if (m->state != MS_TELL) return 0;
    if (m->atk == A_VOLLEY) return 0;
    return 1;
}

// a counted player hit on a mob
static void hit_mob(World *w, int mi, int pi) {
    Mob *m = &w->m[mi];
    Player *p = &w->p[pi];
    if (!mob_vulnerable(m)) { w->res.clangs++; return; }
    float dmg = CFG.k.weapon;
    m->hp -= dmg; p->dealt += dmg;
    if (mob_staggerable(m) && w->tick >= m->immune_until) { stagger_mob(w, m); p->staggers++; }
    float kb = m->kind == K_DECKHAND ? DH_PLAYER_KB : m->kind == K_STOKER ? ST_PLAYER_KB : m->kind == K_BOLTER ? BO_PLAYER_KB : 0;
    if (kb > 0) {
        float dx = m->b.x - p->b.x, dz = m->b.z - p->b.z; norm2(&dx, &dz);
        m->kb_left = 10; m->kbx = dx * kb / 10; m->kbz = dz * kb / 10;
    }
    m->stall = 0;
    if (m->hp <= 0) { m->alive = 0; w->res.mobs_killed++; }
}

typedef struct { float lx, lz; } Unused;

static void mob_start(World *w, Mob *m, int atk, int slot, int len) {
    m->state = MS_TELL; m->atk = atk; m->atk_slot = slot; m->seq++;
    m->wind_start = w->tick; m->wind_len = len; m->wind_done = 0; m->hitmask = 0;
    w->res.uses[atk]++;
    m->stall = 0;
}

static int in_cone(float fx, float fz, float dx, float dz, float cosmin) {
    float L = sqrtf(dx * dx + dz * dz);
    if (L < 0.4f) return 1;
    return (fx * dx + fz * dz) / L >= cosmin;
}

// ---- learned macro choice ----
static void mob_features(World *w, int mi, Player *t, int8_t f[AI_NF]) {
    Mob *m = &w->m[mi];
    float dx = t->b.x - m->b.x, dz = t->b.z - m->b.z, d = sqrtf(dx * dx + dz * dz) + 1e-6f;
    float ox, oz; inland(&w->ar, t->b.x, t->b.z, &ox, &oz);
    int nally = 0, ally_tell = 0; float best = 1e9, sep = 0;
    for (int k = 0; k < w->nm; k++) {
        Mob *o = &w->m[k];
        if (k == mi || !o->alive) continue;
        nally++;
        if (o->state == MS_TELL || o->state == MS_ACTIVE) ally_tell = 1;
        float od = dist2d(o->b.x, o->b.z, m->b.x, m->b.z);
        if (od < best) {
            best = od;
            float ax = o->b.x - t->b.x, az = o->b.z - t->b.z, al = sqrtf(ax * ax + az * az) + 1e-6f;
            sep = (ax * -dx + az * -dz) / (al * d);
        }
    }
    float face = (cosf(t->b.yaw) * -dx + sinf(t->b.yaw) * -dz) / d;
    f[0] = 127;
    f[1] = ai_q((int32_t)(d * 100), 1600);
    f[2] = ai_q((int32_t)(face * 100), 100);
    f[3] = ai_q((int32_t)m->hp, (int32_t)m->maxhp);
    f[4] = ai_q((int32_t)t->hp, 20);
    f[5] = mob_ray(w, m, t) ? 127 : 0;
    f[6] = ai_q((int32_t)(clampf(6 - edge_dist(&w->ar, t->b.x, t->b.z), 0, 6) * 100), 600);
    f[7] = ai_q((int32_t)(clampf(4 - edge_dist(&w->ar, m->b.x, m->b.z), 0, 4) * 100), 400);
    f[8] = ai_q((int32_t)(-(dx * ox + dz * oz) / d * 100), 100);
    f[9] = ai_q(nally, 2);
    f[10] = ally_tell ? 127 : 0;
    f[11] = ai_q((int32_t)(sep * 100), 100);
    f[12] = (w->tick - t->last_counted >= T_COUNTED_GATE) ? 127 : 0;
    f[13] = (w->tick < t->iframe_until || !t->b.ground) ? 127 : 0;
    f[14] = ai_q(w->tick - m->last_attack, 100);
    f[15] = m->watched ? 127 : 0;
}

// can this mob start its primary (slot 0) / secondary (slot 1) attack now?
static int mob_trigger(World *w, int mi, Player *t, int slot) {
    Mob *m = &w->m[mi];
    int pi = (int)(t - w->p);
    if (w->tick < m->ready[slot]) return 0;
    if (tokens_used(w, pi, mi) >= MAX_TOKENS) return 0;
    float dx = t->b.x - m->b.x, dz = t->b.z - m->b.z, d = sqrtf(dx * dx + dz * dz);
    float d3 = sqrtf(d * d + (t->b.y - m->b.y) * (t->b.y - m->b.y));
    switch (m->kind) {
    case K_DECKHAND:
        if (slot == 0) return d3 <= DH_SHOVE_TRIGGER;
        return CFG.r.deckhand_gaff && m->gaff_hold >= DH_GAFF_HOLD;
    case K_CAULKER:
        return slot == 0 && d3 <= CK_LUNGE_TRIGGER && (m->state == MS_SEEK || m->state == MS_PRESSURE);
    case K_BOLTER:
        if (slot == 0) return d >= BO_CHARGE_MIN && d <= BO_CHARGE_MAX && mob_ray(w, m, t) && fabsf(t->b.y - m->b.y) < 1.5f;
        return d3 <= BO_GORE_RANGE && w->tick < m->ready[0];
    case K_STOKER:
        if (slot == 0) return d >= ST_VOLLEY_MIN && d <= ST_VOLLEY_MAX && mob_ray(w, m, t);
        { int n = 0; for (int k = 0; k < 80; k++) n += m->prox[k]; return CFG.r.stoker_puff && n >= ST_PUFF_NEED; }
    }
    return 0;
}

static void mob_begin_attack(World *w, int mi, Player *t, int slot) {
    Mob *m = &w->m[mi];
    float dx = t->b.x - m->b.x, dz = t->b.z - m->b.z; norm2(&dx, &dz);
    m->ldx = dx; m->ldz = dz; m->b.yaw = atan2f(dz, dx);
    switch (m->kind) {
    case K_DECKHAND: if (slot == 0) mob_start(w, m, A_SHOVE, 0, DH_SHOVE_WIND); else mob_start(w, m, A_GAFF, 1, DH_GAFF_WIND); break;
    case K_CAULKER: mob_start(w, m, A_LUNGE, 0, CK_LUNGE_WIND); break;
    case K_BOLTER: if (slot == 0) mob_start(w, m, A_CHARGE, 0, BO_CHARGE_WIND); else mob_start(w, m, A_GORE, 1, BO_GORE_WIND); break;
    case K_STOKER: if (slot == 0) mob_start(w, m, A_VOLLEY, 0, ST_VOLLEY_WIND); else mob_start(w, m, A_PUFF, 1, ST_PUFF_WIND); break;
    }
}

static void mob_goal(World *w, Mob *m, Player *t, int act, float *gx, float *gz) {
    float tx = t->b.x, tz = t->b.z, dx = m->b.x - tx, dz = m->b.z - tz, d = sqrtf(dx * dx + dz * dz) + 1e-6f;
    float ux = dx / d, uz = dz / d;
    float ix, iz; inland(&w->ar, tx, tz, &ix, &iz);
    float pref = m->kind == K_BOLTER ? 8 : m->kind == K_STOKER ? 9 : 1.5f;
    *gx = tx; *gz = tz;
    switch (act) {
    case MA_APPROACH:
        if (m->kind == K_BOLTER || m->kind == K_STOKER) { *gx = tx + ux * pref; *gz = tz + uz * pref; }
        break;
    case MA_RETREAT: *gx = m->b.x + ux * 3; *gz = m->b.z + uz * 3; break;
    case MA_FLANK_L: case MA_FLANK_R: {
        float s = act == MA_FLANK_L ? 1.0f : -1.0f, R = m->kind == K_DECKHAND || m->kind == K_CAULKER ? 2.5f : pref;
        *gx = m->b.x - uz * s * 2 + ux * (R - d) * 0.5f; *gz = m->b.z + ux * s * 2 + uz * (R - d) * 0.5f;
        break;
    }
    case MA_INLAND: *gx = tx + ix * 2; *gz = tz + iz * 2; break;
    case MA_BEHIND: *gx = tx - cosf(t->b.yaw) * 2; *gz = tz - sinf(t->b.yaw) * 2; break;
    case MA_HOLD: *gx = m->b.x; *gz = m->b.z; break;
    }
    if (col_top(&w->ar, *gx, *gz) < -50) { *gx = tx + ux * 1.5f; *gz = tz + uz * 1.5f; }
}

static void mob_decide(World *w, int mi, Player *t) {
    Mob *m = &w->m[mi];
    int8_t f[AI_NF]; mob_features(w, mi, t, f);
    int8_t rowf[AI_MAX_ACT][AI_NROW]; memset(rowf, 0, sizeof rowf);
    for (int a = 0; a < MA_N; a++) rowf[a][0] = m->prev_act == a ? 127 : 0;
    uint16_t mask = (1u << MA_N) - 1;
    int t0 = mob_trigger(w, mi, t, 0), t1 = mob_trigger(w, mi, t, 1);
    if (m->kind == K_DECKHAND && t1) t0 = 0;           // Gaff takes precedence
    if (m->kind == K_STOKER && t1) t0 = 0;             // Puff takes priority over Volley
    if (!t0) mask &= ~(1u << MA_ATTACK);
    if (!t1) mask &= ~(1u << MA_ATTACK_LEAD);
    if (m->kind == K_DECKHAND && t1) mask &= ~((1u << MA_N) - 1 - (1u << MA_ATTACK_LEAD));
    if (m->kind == K_STOKER && t1) mask = 1u << MA_ATTACK_LEAD;
    if (w->tick - m->last_attack > 160) mask &= ~((1u << MA_RETREAT) | (1u << MA_HOLD) | (1u << MA_FLANK_L) | (1u << MA_FLANK_R));
    const Policy *pol = w->pol[m->kind];
    ai_net_t net = {(uint8_t)pol->type, MA_N, (uint8_t)pol->nh, pol->w};
    int act = ai_decide(&net, f, rowf, mask, 0);
    if (act < 0) act = MA_INLAND;
    m->prev_act = act;
    if (act == MA_ATTACK) mob_begin_attack(w, mi, t, 0);
    else if (act == MA_ATTACK_LEAD) mob_begin_attack(w, mi, t, 1);
    else m->action = act;
}

static void mob_resolve(World *w, int mi) {
    Mob *m = &w->m[mi];
    check_telegraph(w, m->wind_start, m->wind_len, m->wind_done);
    m->last_attack = w->tick;
    Player *t = m->target >= 0 ? &w->p[m->target] : 0;
    int ti = m->target;
    float dx = 0, dz = 0, d = 99;
    if (t) { dx = t->b.x - m->b.x; dz = t->b.z - m->b.z; d = sqrtf(dx * dx + dz * dz + (t->b.y - m->b.y) * (t->b.y - m->b.y)); }
    int ok_t = t && player_targetable(w, t);
    switch (m->atk) {
    case A_SHOVE:
        if (ok_t && d <= DH_SHOVE_RANGE && in_cone(m->ldx, m->ldz, dx, dz, 0.7071f) && mob_ray(w, m, t))
            hurt_player(w, ti, DH_SHOVE_DMG, A_SHOVE, m->ldx, m->ldz, DH_SHOVE_KB);
        m->state = MS_RECOVER; m->timer = DH_SHOVE_REC; m->ready[0] = w->tick + DH_SHOVE_CD;
        break;
    case A_GAFF:
        if (ok_t && dist2d(t->b.x, t->b.z, m->b.x, m->b.z) <= DH_GAFF_RANGE && mob_ray(w, m, t)) {
            hurt_player(w, ti, DH_GAFF_DMG, A_GAFF, -dx, -dz, 0);
            float ux = -dx, uz = -dz; norm2(&ux, &uz);
            t->kb_left = 10; t->kbx = ux * DH_GAFF_PULL / 10; t->kbz = uz * DH_GAFF_PULL / 10;
            t->b.vy = 0.1f; t->b.ground = 0;
        }
        m->state = MS_RECOVER; m->timer = DH_GAFF_REC; m->ready[1] = w->tick + DH_GAFF_CD; m->gaff_hold = 0;
        break;
    case A_LUNGE:
        if (ok_t && d <= CK_LUNGE_RANGE && in_cone(m->ldx, m->ldz, dx, dz, 0.5f) && mob_ray(w, m, t)) {
            hurt_player(w, ti, CK_LUNGE_DMG, A_LUNGE, m->ldx, m->ldz, 0);
            m->state = MS_RECOVER; m->timer = 20;
        } else { m->state = MS_OPEN; m->timer = CK_OPEN_MISS; m->dormant_next = 0; }
        m->ready[0] = w->tick + CK_LUNGE_CD;
        break;
    case A_CHARGE:
        m->state = MS_ACTIVE; m->charge_left = BO_CHARGE_TICKS; m->hitmask = 0;
        break;
    case A_GORE:
        if (ok_t && d <= BO_GORE_RANGE + 0.6f && mob_ray(w, m, t)) hurt_player(w, ti, BO_GORE_DMG, A_GORE, dx, dz, BO_GORE_KB);
        m->state = MS_RECOVER; m->timer = BO_GORE_REC; m->ready[1] = w->tick + BO_GORE_CD;
        break;
    case A_VOLLEY:
        m->volley_left = 3; m->volley_next = w->tick;
        m->state = MS_VENT; m->timer = ST_VENT + 16;
        break;
    case A_PUFF:
        if (ok_t && dist2d(t->b.x, t->b.z, m->b.x, m->b.z) <= ST_PUFF_NEAR) hurt_player(w, ti, ST_PUFF_DMG, A_PUFF, dx, dz, 1.5f);
        if (t) { float ux = -dx, uz = -dz; norm2(&ux, &uz); m->hop_left = 12; m->hopx = ux * ST_PUFF_HOP / 12; m->hopz = uz * ST_PUFF_HOP / 12; }
        memset(m->prox, 0, sizeof m->prox);
        m->state = MS_RECOVER; m->timer = ST_PUFF_REC; m->ready[1] = w->tick + ST_PUFF_CD;
        break;
    }
}

static void fire_bolt(World *w, int mi) {
    Mob *m = &w->m[mi];
    if (m->target < 0) return;
    Player *t = &w->p[m->target];
    for (int k = 0; k < MAXPROJ; k++)
        if (!w->pr[k].alive) {
            Proj *p = &w->pr[k];
            float sx = m->b.x, sy = m->b.y + 0.9f, sz = m->b.z;
            float dx = t->b.x - sx, dy = torso(t) - sy, dz = t->b.z - sz, L = sqrtf(dx * dx + dy * dy + dz * dz) + 1e-6f;
            p->alive = 1; p->x = sx; p->y = sy; p->z = sz; p->ox = sx; p->oz = sz;
            p->vx = dx / L * ST_BOLT_SPEED; p->vz = dz / L * ST_BOLT_SPEED; p->vy = dy / L * ST_BOLT_SPEED;
            p->ttl = ST_BOLT_LIFE; p->owner = mi;
            w->res.uses[A_VOLLEY]++;
            return;
        }
}

static void mob_update(World *w, int mi) {
    Mob *m = &w->m[mi];
    Player *t = mob_target(w, m);
    // knockback / hop sweeps
    if (m->kb_left > 0) { move_h(&w->ar, &m->b, m->r, m->h, m->kbx, m->kbz, m->kind == K_STOKER ? 0 : 1.0f); m->kb_left--; }
    if (m->hop_left > 0) { move_h(&w->ar, &m->b, m->r, m->h, m->hopx, m->hopz, 0); m->hop_left--; }
    // Caulker watch test every 4 t
    if (m->kind == K_CAULKER && w->tick % CK_WATCH_EVERY == 0) {
        m->watched = 0;
        for (int i = 0; i < w->np; i++) {
            Player *p = &w->p[i];
            if (!player_targetable(w, p)) continue;
            float dx = m->b.x - p->b.x, dz = m->b.z - p->b.z, L = sqrtf(dx * dx + dz * dz);
            if (L > CK_WATCH_RANGE) continue;
            float c = L < 0.5f ? 1 : (dx * cosf(p->b.yaw) + dz * sinf(p->b.yaw)) / L;
            if (c >= CK_WATCH_COS && ray_clear(&w->ar, p->b.x, eye(p), p->b.z, m->b.x, m->b.y + 1.6f, m->b.z)) m->watched = 1;
        }
    }
    // Stoker proximity history
    if (m->kind == K_STOKER && t) {
        m->prox[w->tick % 80] = dist2d(t->b.x, t->b.z, m->b.x, m->b.z) <= ST_PUFF_NEAR;
    }
    // Deckhand gaff height hold
    if (m->kind == K_DECKHAND && t) {
        if (t->b.y >= m->b.y + DH_GAFF_HEIGHT && dist2d(t->b.x, t->b.z, m->b.x, m->b.z) <= DH_GAFF_RANGE && mob_ray(w, m, t)) m->gaff_hold++;
        else m->gaff_hold = 0;
    }
    // volley emission
    if (m->volley_left > 0 && w->tick >= m->volley_next) { fire_bolt(w, mi); m->volley_left--; m->volley_next = w->tick + ST_VOLLEY_GAP; }

    switch (m->state) {
    case MS_TELL: {
        m->wind_done++;
        if (t && ((m->atk == A_SHOVE && m->wind_done <= DH_SHOVE_LOCK) || (m->atk == A_CHARGE && m->wind_done <= BO_CHARGE_LOCK) ||
                  m->atk == A_GAFF || m->atk == A_VOLLEY)) {
            float dx = t->b.x - m->b.x, dz = t->b.z - m->b.z; norm2(&dx, &dz);
            m->ldx = dx; m->ldz = dz; m->b.yaw = atan2f(dz, dx);
        }
        if (m->wind_done >= m->wind_len) mob_resolve(w, mi);
        break;
    }
    case MS_ACTIVE: { // Bolter charge
        float sp = BO_CHARGE_SPEED;
        float px = m->b.x + m->ldx * (m->r + sp), pz = m->b.z + m->ldz * (m->r + sp);
        float top = col_top(&w->ar, px, pz);
        for (int i = 0; i < w->np; i++) {
            Player *p = &w->p[i];
            if (!player_targetable(w, p) || (m->hitmask >> i & 1)) continue;
            float rx = p->b.x - m->b.x, rz = p->b.z - m->b.z;
            float along = rx * m->ldx + rz * m->ldz, perp = fabsf(-rx * m->ldz + rz * m->ldx);
            if (along > -0.5f && along < m->r + 0.8f && perp < BO_CHARGE_WIDTH / 2 + 0.3f && fabsf(p->b.y - m->b.y) < 1.5f) {
                hurt_player(w, i, BO_CHARGE_DMG, A_CHARGE, m->ldx, m->ldz, BO_CHARGE_KB);
                m->hitmask |= 1 << i; m->charge_left = 0;
            }
        }
        if (top > m->b.y + 0.5f) {  // stone, log, pillar or placed block
            if (w->tick >= m->immune_until) { m->state = MS_STUN; m->timer = BO_SELF_STUN; }
            else { m->state = MS_RECOVER; m->timer = BO_CHARGE_REC; }
            m->ready[0] = w->tick + BO_CHARGE_CD;
            break;
        }
        m->b.x += m->ldx * sp; m->b.z += m->ldz * sp;
        if (col_top(&w->ar, m->b.x, m->b.z) < -50 && support(&w->ar, m->b.x, m->b.z, m->r * 0.5f, m->b.y, 0) < -50) {
            m->b.ground = 0; m->state = MS_RECOVER; m->timer = 200;  // falls (does not stop at cliffs)
            break;
        }
        if (--m->charge_left <= 0) { m->state = MS_RECOVER; m->timer = BO_CHARGE_REC; m->ready[0] = w->tick + BO_CHARGE_CD; }
        break;
    }
    case MS_RECOVER: case MS_STUN: case MS_OPEN: case MS_VENT:
        if (--m->timer <= 0) {
            if (m->state == MS_STUN) m->immune_until = w->tick + T_STAGGER_IMMUNE;
            if (m->state == MS_OPEN && m->dormant_next) { m->state = MS_DORMANT; m->timer = CK_DORMANT; m->immune_until = w->tick + T_STAGGER_IMMUNE; break; }
            if (m->state == MS_VENT) m->ready[0] = w->tick;
            m->state = MS_SEEK; m->decide_at = w->tick;
        }
        if (m->state == MS_VENT && t) {  // Stokers may drift while venting
            float gx, gz; mob_goal(w, m, t, MA_APPROACH, &gx, &gz); mob_steer(w, m, gx, gz, mob_speed(m));
        }
        break;
    case MS_DORMANT:
        if (--m->timer <= 0) { m->state = MS_SEEK; m->decide_at = w->tick; }
        break;
    case MS_FROZEN:
        if (!m->watched) { m->state = MS_GRACE; m->timer = CK_GRACE; m->watched_for = 0; }
        else if (t && dist2d(t->b.x, t->b.z, m->b.x, m->b.z) <= 6 && ++m->watched_for >= CK_PRESSURE_WATCH) {
            m->state = MS_PRESSURE; m->timer = CK_PRESSURE_TELL + CK_PRESSURE_ADV; m->watched_for = 0;
        }
        break;
    case MS_GRACE:
        if (m->watched) { m->state = MS_FROZEN; break; }
        if (--m->timer <= 0) { m->state = MS_SEEK; m->decide_at = w->tick; }
        break;
    case MS_PRESSURE:
        if (t && m->timer <= CK_PRESSURE_ADV) {
            float dx = t->b.x - m->b.x, dz = t->b.z - m->b.z; norm2(&dx, &dz);
            move_h(&w->ar, &m->b, m->r, m->h, dx * 0.1f, dz * 0.1f, 1.0f);
            if (mob_trigger(w, mi, t, 0)) { mob_begin_attack(w, mi, t, 0); break; }
        }
        if (--m->timer <= 0) { m->state = MS_GRACE; m->timer = CK_GRACE; }
        break;
    case MS_HOME:
        mob_steer(w, m, m->home_x, m->home_z, mob_speed(m));
        if (++m->stall >= T_STALL_DESPAWN) { m->alive = 0; w->res.mobs_despawned++; }
        if (t && mob_trigger(w, mi, t, 0)) { m->state = MS_SEEK; m->stall = 0; }
        break;
    case MS_SEEK:
        if (!t) break;
        if (m->kind == K_CAULKER && m->watched) { m->state = MS_FROZEN; m->watched_for = 0; break; }
        if (w->tick >= m->decide_at) { mob_decide(w, mi, t); m->decide_at = w->tick + 5; }
        if (m->state == MS_SEEK) {
            float gx, gz; mob_goal(w, m, t, m->action, &gx, &gz);
            float before = dist2d(m->b.x, m->b.z, t->b.x, t->b.z);
            mob_steer(w, m, gx, gz, mob_speed(m));
            float after = dist2d(m->b.x, m->b.z, t->b.x, t->b.z);
            // stall: no attack available and no 1-block gain for 60 t
            int d10 = (int)(after);
            if (d10 < m->best_d10 || (!mob_trigger(w, mi, t, 0) && 0)) { m->best_d10 = d10; m->stall = 0; }
            else if (!mob_trigger(w, mi, t, 0) && !mob_trigger(w, mi, t, 1)) m->stall++;
            (void)before;
            if (CFG.r.mob_disengage && m->stall >= T_STALL_HOME) { m->state = MS_HOME; }
        }
        break;
    }
    // gravity for walkers
    if (m->kind != K_STOKER && m->state != MS_ACTIVE) {
        float sup = support(&w->ar, m->b.x, m->b.z, m->r, m->b.y, 0);
        if (sup > -50 && m->b.y <= sup + 0.01f && m->b.vy <= 0) { m->b.y = sup; m->b.vy = 0; m->b.ground = 1; }
        else { m->b.ground = 0; m->b.vy = (m->b.vy - 0.08f) * 0.98f; m->b.y += m->b.vy; if (sup > -50 && m->b.y < sup) { m->b.y = sup; m->b.vy = 0; } }
    } else if (m->kind == K_STOKER) {
        float s = support(&w->ar, m->b.x, m->b.z, 0.3f, 20, 0);
        if (s > -50) m->b.y = s + ST_HOVER;
        else { m->b.y -= 0.3f; } // pushed over the void: it sinks away
    } else if (m->state == MS_ACTIVE && !m->b.ground) { m->b.vy -= 0.08f; m->b.y += m->b.vy; }
    if (m->state == MS_RECOVER && m->kind == K_BOLTER && !m->b.ground && col_top(&w->ar, m->b.x, m->b.z) < -50) { m->b.vy -= 0.08f; m->b.y += m->b.vy; }
    if (m->b.y < -6) {
        if (m->alive) { m->alive = 0; w->res.mob_void_deaths++; w->res.mobs_killed++; }
    }
}

static void proj_update(World *w) {
    for (int k = 0; k < MAXPROJ; k++) {
        Proj *pr = &w->pr[k];
        if (!pr->alive) continue;
        for (int sub = 0; sub < 2 && pr->alive; sub++) {
            pr->x += pr->vx / 2; pr->y += pr->vy / 2; pr->z += pr->vz / 2;
            if (!ray_clear(&w->ar, pr->x, pr->y, pr->z, pr->x, pr->y, pr->z) || col_top(&w->ar, pr->x, pr->z) > pr->y) { pr->alive = 0; break; }
            if (dist2d(pr->x, pr->z, pr->ox, pr->oz) < ST_DEAD_ZONE) continue;
            for (int i = 0; i < w->np; i++) {
                Player *p = &w->p[i];
                if (!player_targetable(w, p)) continue;
                float dy = pr->y - torso(p);
                if (dist2d(p->b.x, p->b.z, pr->x, pr->z) < 0.3f + 0.3f && fabsf(dy) < 1.0f) {
                    hurt_player(w, i, ST_BOLT_DMG, A_VOLLEY, pr->vx, pr->vz, 0.5f);
                    pr->alive = 0; break;
                }
            }
        }
        if (--pr->ttl <= 0) pr->alive = 0;
    }
}

// ======================= Wick =======================
static uint32_t wrand(World *w) { uint32_t x = w->wrng; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return w->wrng = x ? x : 1; }

static const float PILLAR_C[4][2] = {{-7, -7}, {7, -7}, {-7, 7}, {7, 7}};

static int wick_wind_len(World *w, int act) {
    int p2 = w->wk.phase >= 2;
    switch (act) {
    case WA_GALE: return p2 ? WK_GALE_WIND_P2 : WK_GALE_WIND_P1;
    case WA_UPDRAFT: return p2 ? WK_UPD_WIND_P2 : WK_UPD_WIND_P1;
    case WA_DIVE: return p2 ? WK_DIVE_WIND_P2 : WK_DIVE_WIND_P1;
    case WA_SCORCH: return WK_SCORCH_GLIDE + WK_SCORCH_TELL;
    default: return WK_INH_WIND;
    }
}
static int wick_atk_src(int act) { return A_GALE + act; }

static int roster_alive(World *w) {
    int n = 0;
    for (int i = 0; i < w->np; i++) { Player *p = &w->p[i]; if (p->roster && p->alive && p->present) n++; }
    return n;
}

static int eligible(World *w, int i) {
    Player *p = &w->p[i];
    if (!p->roster || !p->alive || !p->present || p->creative || w->tick < p->shield_until) return 0;
    return 1;
}

// docs features (0..15) for an (action, target) pair
static void wick_feats(World *w, int act, int ti, int x[8]) {
    Wick *k = &w->wk; Player *t = &w->p[ti];
    float d = dist2d(k->b.x, k->b.z, t->b.x, t->b.z);
    x[0] = clampi((int)(d / 2), 0, 15);
    float gd = 99;
    for (int g = 0; g < 4; g++) {
        float gx = g == 0 ? 16 : g == 1 ? -16 : 0, gz = g == 2 ? 16 : g == 3 ? -16 : 0;
        float dd = dist2d(t->b.x, t->b.z, gx, gz); if (dd < gd) gd = dd;
    }
    x[1] = clampi(15 - (int)gd, 0, 15);
    int near = 0;
    for (int j = 0; j < w->np; j++) if (j != ti && eligible(w, j) && dist2d(w->p[j].b.x, w->p[j].b.z, t->b.x, t->b.z) < 6) near++;
    x[2] = clampi(5 * near, 0, 15);
    x[3] = ray_clear(&w->ar, k->b.x, k->b.y + 1.5f, k->b.z, t->b.x, torso(t), t->b.z) ? 0 : 15;
    x[4] = clampi((w->tick - k->age[act]) / 20, 0, 15);
    x[5] = clampi((int)((20 - t->hp) * 15 / 20), 0, 15);
    x[6] = (!t->b.ground && t->b.y > 0.1f) ? 15 : 0;
    int dmg = 0; for (int i = 0; i < 100; i++) dmg += k->dmg_ring[i];
    x[7] = clampi(dmg / 8, 0, 15);
}

static void wick_score_damage(World *w, int dmg) { w->wk.dmg_ring[w->tick % 100] += dmg; }

static void wick_glide_point(World *w) {
    Wick *k = &w->wk;
    if (k->target < 0) { k->gx = 0; k->gz = 0; return; }
    Player *t = &w->p[k->target];
    const Policy *pol = w->pol[K_NKIND];
    int rot = wrand(w) & 7, best = -1; long bs = -1000000;
    float bx = 0, bz = 0;
    int learned = 0;
    int go = wick_glide_off(pol);
    for (int i = go; i < go + 8; i++) if (pol->w[i]) learned = 1;
    for (int c = 0; c < 8; c++) {
        int idx = (c + rot) & 7;
        float th = idx * 0.7854f - 1.5708f;  // N first
        float cx = t->b.x + cosf(th) * WK_GLIDE_DIST, cz = t->b.z + sinf(th) * WK_GLIDE_DIST;
        if (cx * cx + cz * cz > 13 * 13) continue;
        int okp = 1;
        for (int q = 0; q < 4; q++) {
            float ex = fmaxf(0, fabsf(cx - PILLAR_C[q][0]) - 1), ez = fmaxf(0, fabsf(cz - PILLAR_C[q][1]) - 1);
            if (ex * ex + ez * ez < 9) okp = 0;
        }
        if (!okp) continue;
        if (!ray_clear(&w->ar, cx, 4, cz, t->b.x, torso(t), t->b.z)) continue;
        if (!learned) { bx = cx; bz = cz; best = c; break; }
        // learned positioning: features 0..15
        int g[8];
        float tr = sqrtf(t->b.x * t->b.x + t->b.z * t->b.z) + 1e-6f;
        float ux = t->b.x - cx, uz = t->b.z - cz; norm2(&ux, &uz);
        float out = (ux * t->b.x + uz * t->b.z) / tr;
        float vx = t->b.vx, vz = t->b.vz, vl = sqrtf(vx * vx + vz * vz);
        float ahead = vl > 0.02f ? ((cx - t->b.x) * vx + (cz - t->b.z) * vz) / (vl * WK_GLIDE_DIST) : 0;
        float od = 99;
        for (int j = 0; j < w->np; j++) if (j != k->target && eligible(w, j)) { float dd = dist2d(cx, cz, w->p[j].b.x, w->p[j].b.z); if (dd < od) od = dd; }
        float pd = 99;
        for (int q = 0; q < 4; q++) { float dd = dist2d(t->b.x, t->b.z, PILLAR_C[q][0], PILLAR_C[q][1]); if (dd < pd) pd = dd; }
        g[0] = clampi((int)sqrtf(cx * cx + cz * cz), 0, 15);
        g[1] = clampi((int)(15 * fmaxf(0, out) * tr / 16), 0, 15);
        g[2] = clampi((int)(15 * fmaxf(0, ahead)), 0, 15);
        g[3] = clampi((int)(15 * fmaxf(0, -ahead)), 0, 15);
        g[4] = clampi((int)(od / 2), 0, 15);
        g[5] = clampi((int)dist2d(cx, cz, k->b.x, k->b.z), 0, 15);
        g[6] = clampi((int)pd, 0, 15);
        g[7] = wrand(w) & 15;
        long s = 0;
        for (int f = 0; f < 8; f++) s += (long)pol->w[go + f] * g[f];
        if (best < 0 || s > bs) { bs = s; best = c; bx = cx; bz = cz; }
    }
    if (best < 0) {  // fallback: 6 toward centre
        float ux = -t->b.x, uz = -t->b.z; norm2(&ux, &uz);
        bx = t->b.x + ux * WK_GLIDE_DIST; bz = t->b.z + uz * WK_GLIDE_DIST;
        float r = sqrtf(bx * bx + bz * bz); if (r > 13) { bx *= 13 / r; bz *= 13 / r; }
    }
    k->gx = bx; k->gz = bz;
}

static void wick_refill_bag(World *w) { w->wk.bag = w->wk.phase >= 2 ? 0x1F : 0x07; }

static void wick_start(World *w, int act, int ti) {
    Wick *k = &w->wk;
    k->act = act; k->target = ti; k->seq++;
    if (ti == k->last_target) k->same_target++; else { k->same_target = 1; k->last_target = ti; }
    k->state = WS_WIND; k->wind_start = w->tick; k->wind_len = wick_wind_len(w, act); k->timer = 0;
    k->hitmask = 0; k->age[act] = w->tick; k->uses[act]++;
    w->res.uses[wick_atk_src(act)]++;
    Player *t = &w->p[ti];
    k->px = t->b.x; k->pz = t->b.z; k->py = t->b.y;
    float dx = k->px - k->b.x, dz = k->pz - k->b.z; norm2(&dx, &dz);
    k->dirx = dx; k->dirz = dz;
    for (int i = 0; i < MAXP; i++) k->forfeit[i] = 0, w->p[i].lifted = 0, w->p[i].lift_hit = 0;
    k->stuck = 0;
}

static void wick_pick(World *w) {
    Wick *k = &w->wk;
    const Policy *pol = w->pol[K_NKIND];
    // overrides first (judge_sol: one between ordinary picks; perch before hug)
    if (k->override_act >= 0 && !k->last_was_override) {
        int a = k->override_act, ti = k->override_tgt;
        k->override_act = -1; k->last_was_override = 1; k->overrides++;
        if (k->bag & (1 << a)) k->bag &= ~(1 << a);
        if (ti >= 0 && w->p[ti].alive && w->p[ti].roster) { wick_start(w, a, ti); k->forced = 1; return; }
    }
    k->last_was_override = 0; k->forced = 0;
    if (!k->bag) wick_refill_bag(w);
    // eligible targets: active in last 160 t, not shielded; fallback all living
    int el[MAXP], ne = 0;
    for (int i = 0; i < w->np; i++) if (eligible(w, i) && w->tick - w->p[i].last_active <= WK_ELIGIBLE_T) el[ne++] = i;
    if (!ne) for (int i = 0; i < w->np; i++) if (eligible(w, i)) el[ne++] = i;
    if (!ne) { k->timer = 1; return; }  // everyone shielded: wait a tick
    if (ne > 1 && k->same_target >= 2) {  // third consecutive pick can't repeat a target
        int m = 0; for (int i = 0; i < ne; i++) if (el[i] != k->last_target) el[m++] = el[i];
        ne = m;
    }
    int fresh = k->bag == (k->phase >= 2 ? 0x1F : 0x07);
    long bs = -1000000; int ba = -1, bt = -1;
    for (int pass = 0; pass < 2 && ba < 0; pass++)
        for (int a = 0; a < WA_N; a++) {
            if (!(k->bag & (1 << a))) continue;
            if (pass == 0 && fresh && a == k->last_draw && __builtin_popcount(k->bag) > 1) continue;
            for (int e = 0; e < ne; e++) {
                int x[8]; wick_feats(w, a, el[e], x);
                long s;
                if (pol->type == AI_MLP) {
                    int8_t f[AI_NF] = {0};
                    f[0] = 127; for (int q = 0; q < 8; q++) f[1 + q] = (int8_t)(x[q] * 8);
                    f[9 + a] = 127;
                    ai_net_t net = {AI_MLP, 1, (uint8_t)pol->nh, pol->w};
                    int32_t sc[1]; ai_decide(&net, f, 0, 1, sc);
                    s = sc[0] / 64;
                } else {
                    s = 0; for (int q = 0; q < 8; q++) s += (long)pol->w[a * 8 + q] * x[q];
                }
                s += wrand(w) & 31;
                if (s > bs) { bs = s; ba = a; bt = el[e]; }
            }
        }
    if (ba < 0) { wick_refill_bag(w); k->timer = 1; return; }
    k->bag &= ~(1 << ba); k->last_draw = ba;
    wick_start(w, ba, bt);
}

static void wick_stun(World *w, int len, int kind) {
    Wick *k = &w->wk;
    k->state = WS_STUN; k->timer = len; k->b.y = 0;
    for (int i = 0; i < MAXP; i++) k->hits_left[i] = WK_STUN_HITS;
    if (kind == 0) k->stuns_upd++; else if (kind == 1) k->stuns_bell++; else k->stuns_parry++;
    for (int i = 0; i < w->np; i++) if (w->p[i].lifted) w->p[i].lift_hit = 1;
}
static void wick_open(World *w) {
    Wick *k = &w->wk;
    k->state = WS_OPEN_SINK; k->timer = WK_OPEN_SINK; k->openings++;
}

static void wick_take(World *w, int pi, int dmg) {
    Wick *k = &w->wk;
    if (k->state == WS_TRANSITION) return;
    float p2 = WK_P2_FRAC * k->maxhp, p3 = WK_P3_FRAC * k->maxhp;
    float before = k->hp;
    k->hp -= dmg;
    w->p[pi].dealt += dmg;
    wick_score_damage(w, dmg);
    if (k->phase == 1 && before > p2 && k->hp <= p2) {
        k->hp = p2; k->phase = 2; k->state = WS_TRANSITION; k->timer = WK_TRANSITION;
        w->ar.bell_used = 0; wick_refill_bag(w); k->b.y = WK_HOVER;
        w->res.phase_reached = 2; w->phase_hi = 2;
        // roster members who died or retreated rejoin at the next phase start (already counted in HP)
        for (int i = 0; i < w->np; i++) {
            Player *p = &w->p[i];
            if (!p->present_ok || !CFG.r.roster_fixed || !p->was_roster) continue;
            if (p->alive && p->roster) continue;
            if (!p->alive) { p->alive = 1; p->hp = 20; }
            p->roster = 1; p->present = 1;
            p->b.x = 12; p->b.z = 0; p->b.y = 0; p->shield_until = w->tick + WK_RETURN_SHIELD;
        }
    } else if (k->phase == 2 && k->hp <= p3) {
        k->hp = p3; k->phase = 3; w->res.phase_reached = 3;
        w->res.wick_frac = k->hp / k->maxhp;
        end_fight(w, 1);
    }
}

// a counted player hit on Wick
static void hit_wick(World *w, int pi) {
    Wick *k = &w->wk;
    Player *p = &w->p[pi];
    int immune = w->tick < k->immune_until;
    if (!CFG.r.dmg_windows) {  // as first written: damage any time, any hit parries
        if (k->state == WS_WIND && k->act == WA_INHALE && k->wind_len - k->timer <= WK_INH_PARRY && !immune) {
            wick_stun(w, WK_INH_STUN, 2); p->parries++; return;
        }
        int dmg = k->state == WS_STUN ? (int)(CFG.k.weapon * WK_STUN_MULT) : CFG.k.weapon;
        wick_take(w, pi, dmg);
        return;
    }
    switch (k->state) {
    case WS_WIND:
        if (k->act == WA_INHALE && k->wind_len - k->timer <= WK_INH_PARRY && !k->forfeit[pi] && !immune) {
            wick_stun(w, WK_INH_STUN, 2); p->parries++;
        } else w->res.clangs++;
        break;
    case WS_RESOLVE:
        if (k->act == WA_UPDRAFT && p->b.y > 1.0f && !immune && k->lift_open) { wick_stun(w, WK_UPD_STUN, 0); p->lift_hit = 1; }
        else w->res.clangs++;
        break;
    case WS_OPEN:
        if (k->hits_left[pi] > 0) { k->hits_left[pi]--; wick_take(w, pi, CFG.k.weapon); } else w->res.clangs++;
        break;
    case WS_STUN:
        if (k->hits_left[pi] > 0) { k->hits_left[pi]--; wick_take(w, pi, (int)floorf(CFG.k.weapon * WK_STUN_MULT)); } else w->res.clangs++;
        break;
    default: w->res.clangs++;
    }
}

// pose used when resolving an attack against player i (pending hits after leaving the volume)
static int wick_pose(World *w, int i, float *x, float *y, float *z) {
    Player *p = &w->p[i];
    if (!p->present || !p->alive || p->creative) return 0;
    if (p->exited_seq == w->wk.seq && CFG.r.pending_hits) { *x = p->ex; *y = p->ey; *z = p->ez; return 1; }
    if (w->tick < p->shield_until || w->tick < p->inactive_until) return 0;
    if (!p->roster && CFG.r.roster_fixed) return 0;
    *x = p->b.x; *y = p->b.y; *z = p->b.z;
    return 1;
}
static void wick_hit(World *w, int i, float dmg, int act, float kx, float kz, float kb) {
    Wick *k = &w->wk;
    if (k->hitmask >> i & 1) return;
    k->hitmask |= 1 << i;
    Player *p = &w->p[i];
    if (p->exited_seq == k->seq) { p->exited_seq = -1; float sh = p->shield_until; p->shield_until = 0; hurt_player(w, i, dmg, wick_atk_src(act), 0, 0, 0); p->shield_until = sh; return; }
    hurt_player(w, i, dmg, wick_atk_src(act), kx, kz, kb);
}

static void wick_resolve_start(World *w) {
    Wick *k = &w->wk;
    check_telegraph(w, k->wind_start, k->wind_len, k->timer);
    k->state = WS_RESOLVE; k->timer = 0;
    switch (k->act) {
    case WA_GALE: k->res_len = 4; break;
    case WA_UPDRAFT: {
        k->res_len = WK_UPD_LIFT_T + WK_UPD_FALL_T; k->lift_open = 1;
        int any = 0; float lx = 0, lz = 0;
        for (int i = 0; i < w->np; i++) {
            float x, y, z;
            if (!wick_pose(w, i, &x, &y, &z)) continue;
            if (dist2d(x, z, k->px, k->pz) <= WK_UPD_R + 0.3f && y < 2.0f) {
                Player *p = &w->p[i];
                // a ceiling or roof stops the lift: no landing damage
                if (blocked(&w->ar, p->b.x, p->b.z, 0.3f, 1.8f, p->b.y + 1.0f, 0)) continue;
                if (p->exited_seq == k->seq) { wick_hit(w, i, WK_UPD_DMG, WA_UPDRAFT, 0, 0, 0); continue; }
                p->lifted = 1; p->lift_hit = 0; p->lift_t = WK_UPD_LIFT_T + WK_UPD_FALL_T; p->b.vx = p->b.vz = 0;
                any++; lx = p->b.x; lz = p->b.z;
            }
        }
        if (any) {  // Wick rises to 2.5-3 blocks from the lifted player, toward its own position, at +5
            float ux = k->b.x - lx, uz = k->b.z - lz; norm2(&ux, &uz);
            if (fabsf(ux) + fabsf(uz) < 0.1f) { ux = -lx; uz = -lz; norm2(&ux, &uz); }
            k->b.x = lx + ux * 2.75f; k->b.z = lz + uz * 2.75f; k->b.y = 5;
        }
        break;
    }
    case WA_DIVE: {
        k->res_len = WK_DIVE_TRAVEL;
        Player *t = &w->p[k->target];
        k->px = t->b.x; k->pz = t->b.z; k->py = t->b.y;  // locks when the whistle ends
        k->sx = k->b.x; k->sz = k->b.z; k->sy = k->b.y;
        break;
    }
    case WA_SCORCH:
        for (int i = 0; i < w->np; i++) {
            float x, y, z;
            if (!wick_pose(w, i, &x, &y, &z)) continue;
            if (!w->p[i].roster) continue;
            if (sqrtf(x * x + z * z) > WK_SCORCH_SAFE) wick_hit(w, i, WK_SCORCH_DMG, WA_SCORCH, 0, 0, 0);
        }
        k->res_len = 1;
        break;
    case WA_INHALE:
        for (int i = 0; i < w->np; i++) {
            float x, y, z;
            if (!wick_pose(w, i, &x, &y, &z)) continue;
            if (ray_clear(&w->ar, k->b.x, k->b.y + 1.5f, k->b.z, x, y + 1.0f, z)) wick_hit(w, i, WK_INH_DMG, WA_INHALE, 0, 0, 0);
        }
        k->res_len = 1;
        break;
    }
}

static void wick_update(World *w) {
    Wick *k = &w->wk;
    if (!k->active || w->res.done) return;
    if (roster_alive(w) == 0) {
        // wipe: attempt over
        w->res.wick_frac = k->hp / k->maxhp;
        end_fight(w, 0);
        return;
    }
    switch (k->state) {
    case WS_TRANSITION:
        { float dx = -k->b.x, dz = -k->b.z, L = sqrtf(dx * dx + dz * dz); if (L > 0.3f) { k->b.x += dx / L * fminf(L, WK_GLIDE); k->b.z += dz / L * fminf(L, WK_GLIDE); } }
        if (--k->timer <= 0) { k->state = WS_IDLE; k->timer = CFG.k.wk_idle_p2; wick_glide_point(w); }
        break;
    case WS_IDLE: {
        float dx = k->gx - k->b.x, dz = k->gz - k->b.z, L = sqrtf(dx * dx + dz * dz);
        if (L > 0.05f) { float s = fminf(L, WK_GLIDE); k->b.x += dx / L * s; k->b.z += dz / L * s; }
        k->b.y = WK_HOVER;
        if (--k->timer <= 0) wick_pick(w);
        break;
    }
    case WS_WIND:
        k->timer++;
        if (k->act == WA_DIVE) k->b.y = WK_HOVER + 3.0f * k->timer / k->wind_len;
        if (k->act == WA_SCORCH && k->timer <= WK_SCORCH_GLIDE) {  // glide to centre over 20 t
            float f = 1.0f / (WK_SCORCH_GLIDE - k->timer + 1);
            k->b.x -= k->b.x * f; k->b.z -= k->b.z * f;
        }
        if (k->act == WA_INHALE) {
            k->b.y = k->timer > k->wind_len - WK_INH_PARRY ? 1.0f : WK_HOVER;
            for (int i = 0; i < w->np; i++) {
                Player *p = &w->p[i];
                if (!player_targetable(w, p) || p->lifted) continue;
                if (!ray_clear(&w->ar, k->b.x, k->b.y + 1.5f, k->b.z, p->b.x, torso(p), p->b.z)) continue;
                float dx = k->b.x - p->b.x, dz = k->b.z - p->b.z, L = sqrtf(dx * dx + dz * dz);
                if (L > 1.5f) move_h(&w->ar, &p->b, 0.3f, 1.8f, dx / L * WK_INH_PULL, dz / L * WK_INH_PULL, 0);
            }
        }
        if (k->timer >= k->wind_len) wick_resolve_start(w);
        break;
    case WS_RESOLVE:
        k->timer++;
        if (k->act == WA_GALE) {
            for (int i = 0; i < w->np; i++) {
                float x, y, z;
                if (!wick_pose(w, i, &x, &y, &z)) continue;
                float rx = x - k->b.x, rz = z - k->b.z;
                float along = rx * k->dirx + rz * k->dirz, perp = fabsf(-rx * k->dirz + rz * k->dirx);
                if (along < 0 || along > WK_GALE_LEN || perp > WK_GALE_HALF + 0.3f || y > 3.0f) continue;
                if (!ray_clear(&w->ar, k->b.x, 1.0f, k->b.z, x, y + 1.0f, z)) continue;  // pillars give cover
                wick_hit(w, i, WK_GALE_DMG, WA_GALE, k->dirx, k->dirz, WK_GALE_PUSH * WK_GALE_PUSH_T);
            }
        } else if (k->act == WA_DIVE) {
            float f = (float)k->timer / WK_DIVE_TRAVEL;
            float nx = k->sx + (k->px - k->sx) * f, nz = k->sz + (k->pz - k->sz) * f, ny = k->sy + (k->py - k->sy) * f;
            // pillar crossing
            for (int q = 0; q < 4 && k->state == WS_RESOLVE; q++) {
                float ex = fabsf(nx - PILLAR_C[q][0]), ez = fabsf(nz - PILLAR_C[q][1]);
                if (ex < 1.5f && ez < 1.5f && ny < DECK_PILLAR_H + 0.5f) {
                    Player *t = &w->p[k->target];
                    float moved = dist2d(t->b.x, t->b.z, k->px, k->pz);
                    if (moved >= WK_DIVE_MOVED && !(w->ar.bell_used >> q & 1) && w->tick >= k->immune_until && !k->forced) {
                        w->ar.bell_used |= 1 << q;
                        k->b.x = nx; k->b.z = nz;
                        wick_stun(w, WK_DIVE_STUN, 1);
                        return;
                    }
                    ny = DECK_PILLAR_H + 0.5f;  // skims over the pillar
                }
            }
            k->b.x = nx; k->b.z = nz; k->b.y = ny;
            if (k->timer >= WK_DIVE_TRAVEL) {
                for (int i = 0; i < w->np; i++) {
                    float x, y, z;
                    if (!wick_pose(w, i, &x, &y, &z)) continue;
                    if (dist2d(x, z, k->px, k->pz) <= WK_DIVE_R + 0.3f && fabsf(y - k->py) <= 2.0f) wick_hit(w, i, WK_DIVE_DMG, WA_DIVE, 0, 0, 0);
                }
                k->b.y = 0.2f;
            }
        } else if (k->act == WA_UPDRAFT) {
            if (k->timer >= WK_UPD_LIFT_T + WK_UPD_FALL_T) {
                for (int i = 0; i < w->np; i++) if (w->p[i].lifted && !w->p[i].lift_hit) wick_hit(w, i, WK_UPD_DMG, WA_UPDRAFT, 0, 0, 0);
                for (int i = 0; i < w->np; i++) w->p[i].lifted = 0;
                k->lift_open = 0;
            }
        }
        if (k->state == WS_RESOLVE && k->timer >= k->res_len) {
            // ground the opening at a valid point
            float r = sqrtf(k->b.x * k->b.x + k->b.z * k->b.z);
            if (r > WK_LEASH) { k->b.x *= WK_LEASH / r; k->b.z *= WK_LEASH / r; }
            wick_open(w);
        }
        break;
    case WS_OPEN_SINK:
        k->b.y = fmaxf(0.2f, k->b.y - 1.0f);
        if (--k->timer <= 0) { k->state = WS_OPEN; k->timer = CFG.k.wk_opening; for (int i = 0; i < MAXP; i++) k->hits_left[i] = WK_OPEN_HITS; k->b.y = 0.2f; }
        break;
    case WS_OPEN:
        if (--k->timer <= 0) { k->state = WS_IDLE; k->timer = k->phase >= 2 ? CFG.k.wk_idle_p2 : CFG.k.wk_idle_p1; wick_glide_point(w); }
        break;
    case WS_STUN:
        if (--k->timer <= 0) {
            k->immune_until = w->tick + WK_STUN_IMMUNE;
            k->state = WS_IDLE; k->timer = k->phase >= 2 ? CFG.k.wk_idle_p2 : CFG.k.wk_idle_p1; wick_glide_point(w);
            for (int i = 0; i < w->np; i++) w->p[i].lifted = 0;
        }
        break;
    }
    // leash
    float r = sqrtf(k->b.x * k->b.x + k->b.z * k->b.z);
    if (r > WK_LEASH) { k->b.x *= WK_LEASH / r; k->b.z *= WK_LEASH / r; }
    k->b.y = clampf(k->b.y, 0, 8);
    // anti-hug / anti-perch counters
    int counting = k->state == WS_WIND || k->state == WS_RESOLVE || k->state == WS_IDLE;
    if (k->act == WA_SCORCH && k->state != WS_IDLE) counting = 0;
    for (int i = 0; i < w->np; i++) {
        Player *p = &w->p[i];
        if (!p->roster || !p->alive) continue;
        if (dist2d(p->b.x, p->b.z, k->b.x, k->b.z) < WK_HUG_R) { if (counting) p->hug++; p->away = 0; }
        else if (++p->away >= WK_HUG_CLEAR) p->hug = 0;
        if (p->b.y > WK_PERCH_Y && !p->lifted && p->lift_t <= 0) p->perch++; else p->perch = 0;
        if (k->override_act < 0) {
            if (p->perch >= WK_PERCH_T) { k->override_act = WA_DIVE; k->override_tgt = i; p->perch = 0; }
            else if (p->hug >= WK_HUG_T && w->tick - k->last_hug_override >= WK_HUG_LIMIT) {
                k->override_act = WA_UPDRAFT; k->override_tgt = i; p->hug = 0; k->last_hug_override = w->tick;
            }
        }
    }
}

// ======================= players =======================
static void deck_return(World *w, int pi) {
    Player *p = &w->p[pi];
    w->res.void_events++; p->falls++;
    if (!CFG.r.landing_return) {
        // as the server works today: 32 blocks above the highest block in the column -> back onto the deck
        float th = atan2f(p->b.z, p->b.x);
        p->b.x = 15.0f * cosf(th); p->b.z = 15.0f * sinf(th); p->b.y = 1;
        float dmg = 3.0f * (float)(1 << clampi(p->void_streak, 0, 4)); p->void_streak++;
        p->inactive_until = w->tick + 30;  // falling back from the sky
        p->b.vx = p->b.vy = p->b.vz = 0; p->kb_left = 0;
        hurt_player(w, pi, dmg, SRC_VOID, 0, 0, 0);
        return;
    }
    // pending hit: remember the pose at the moment of leaving
    Wick *k = &w->wk;
    if (k->state == WS_WIND || (k->state == WS_RESOLVE && k->act != WA_UPDRAFT)) {
        p->exited_seq = k->seq; p->ex = clampf(p->b.x, -16, 16); p->ez = clampf(p->b.z, -16, 16); p->ey = 0;
    }
    // inner landing farthest from Wick
    float best = -1; int bl = 0;
    for (int l = 0; l < 4; l++) {
        float lx = l == 0 ? 12 : l == 1 ? -12 : 0, lz = l == 2 ? 12 : l == 3 ? -12 : 0;
        float d = dist2d(lx, lz, k->b.x, k->b.z);
        if (d > best) { best = d; bl = l; }
    }
    p->b.x = bl == 0 ? 12 : bl == 1 ? -12 : 0; p->b.z = bl == 2 ? 12 : bl == 3 ? -12 : 0; p->b.y = 0;
    p->b.vx = p->b.vy = p->b.vz = 0; p->b.ground = 1; p->kb_left = 0; p->lift_t = 0; p->lifted = 0; p->hook_left = 0;
    hurt_player(w, pi, WK_RETURN_DMG, SRC_RETURN, 0, 0, 0);
    p->shield_until = w->tick + WK_RETURN_SHIELD;
}

static void island_void(World *w, int pi) {
    Player *p = &w->p[pi];
    w->res.void_events++; p->falls++;
    float dmg = 3.0f * (float)(1 << clampi(p->void_streak, 0, 4));
    p->void_streak++;
    float ix, iz; inland(&w->ar, p->safe_x, p->safe_z, &ix, &iz);
    p->b.x = p->safe_x + ix * 1.5f; p->b.z = p->safe_z + iz * 1.5f; p->b.y = 0;
    p->b.vx = p->b.vy = p->b.vz = 0; p->b.ground = 1; p->kb_left = 0; p->hook_left = 0;
    p->inactive_until = w->tick + 30;  // falling back from the sky, landing safe
    hurt_player(w, pi, dmg, SRC_VOID, 0, 0, 0);
}

static void player_swing(World *w, int pi, int target) {
    Player *p = &w->p[pi];
    p->last_swing = w->tick; p->swings++;
    Wick *k = &w->wk;
    if (deck(w) && k->active && k->state == WS_WIND && k->act == WA_INHALE && CFG.r.parry_forfeit &&
        k->wind_len - k->timer > WK_INH_PARRY)
        k->forfeit[pi] = 1;   // an early swing clangs and forfeits this player's parry
    if (target < 0) return;
    if (w->tick < p->shield_until || w->tick < p->eat_until) return;
    if (CFG.r.counted_gate && w->tick - p->last_counted < T_COUNTED_GATE) return;
    if (!CFG.r.counted_gate && w->tick - p->last_counted < 10) return;  // vanilla i-frames
    if (!p->roster && deck(w) && CFG.r.roster_fixed) return;
    float cx, cz, r, y0, h;
    if (target == TGT_WICK) { if (!k->active) return; cx = k->b.x; cz = k->b.z; r = WK_R; y0 = k->b.y; h = WK_H; }
    else {
        if (target >= w->nm || !w->m[target].alive) return;
        Mob *m = &w->m[target]; cx = m->b.x; cz = m->b.z; r = m->r; y0 = m->b.y; h = m->h;
    }
    float nx, ny, nz;
    float d = reach_to(p, cx, cz, r, y0, h, &nx, &ny, &nz);
    if (d > REACH) return;
    float dx = cx - p->b.x, dz = cz - p->b.z, L = sqrtf(dx * dx + dz * dz);
    if (L > r + 0.5f && (dx * cosf(p->b.yaw) + dz * sinf(p->b.yaw)) / L < 0.5f) return;
    if (!ray_clear(&w->ar, p->b.x, eye(p), p->b.z, nx, ny, nz)) return;
    if (rng_f(&w->rng) < p->bp.miss) return;
    p->last_counted = w->tick; p->counted++; p->last_active = w->tick;
    if (target == TGT_WICK) hit_wick(w, pi); else hit_mob(w, target, pi);
}

static int hook_anchor_ok(World *w, float x, float y, float z) {
    float t = col_top(&w->ar, x, z);
    if (t < -50) return 0;
    if (deck(w) && CFG.r.anchor_limit && y > 2.0f) return 0;
    return 1;
}

static void player_apply(World *w, int pi) {
    Player *p = &w->p[pi];
    BotState *s = &p->s;
    if (!p->present) {
        if (p->strat == STRAT_LATE_JOIN && w->tick >= 600 && w->tick < 610) {   // arrives after the roster snapshot
            p->present = 1; p->alive = 1; p->roster = !CFG.r.roster_fixed; p->b.x = 0; p->b.z = 12; p->b.y = 0;
        }
        if (p->relog_at && w->tick >= p->relog_at) {   // the server as first written: rejoin at full health
            p->present = 1; p->alive = 1; p->hp = 20; p->relog_at = 0; p->void_streak = 0;
        }
        return;
    }
    if (!p->alive) {
        // the server as first written: respawn and walk back in at full health
        if (deck(w) && !CFG.r.roster_fixed && w->tick - p->dead_at > 200) {
            p->alive = 1; p->hp = 20; p->b.x = 12; p->b.z = 0; p->b.y = 0; p->shield_until = w->tick + 20;
        }
        return;
    }
    int active = w->tick >= p->inactive_until;
    float ax = 0, az = 0;
    float px0 = p->b.x, pz0 = p->b.z;
    if (active) {
        float dy = s->in_yaw - p->b.yaw;
        while (dy > 3.14159f) dy -= 6.28318f;
        while (dy < -3.14159f) dy += 6.28318f;
        dy = clampf(dy, -1.05f, 1.05f);
        p->b.yaw += dy;
        int eating = w->tick < p->eat_until;
        float L = sqrtf(s->in_dx * s->in_dx + s->in_dz * s->in_dz);
        if (L > 1e-3f) {
            float a = p->b.ground ? (s->in_sprint && !eating ? 0.1274f : 0.098f) : (s->in_sprint ? 0.026f : 0.02f);
            if (eating) a *= 0.2f;
            ax = s->in_dx / L * a; az = s->in_dz / L * a;
        }
        if (s->in_jump && p->b.ground && p->lift_t <= 0) { p->b.vy = 0.42f; p->b.peak = p->b.y; p->b.ground = 0; }
        if (s->in_swing != -1 && !eating) player_swing(w, pi, s->in_swing == TGT_AIR ? -1 : s->in_swing);
        if (s->in_eat && !eating && p->soup_credits > 0 && w->tick >= p->soup_ready && p->hp < 20) {
            p->eat_until = w->tick + WK_SOUP_EAT; p->soup_credits--; p->soup_ready = w->tick + WK_SOUP_CD; p->soups++;
            p->pending_heal = 1;
        }
        if (p->pending_heal && w->tick >= p->eat_until) { p->hp = fminf(20, p->hp + WK_SOUP_HEAL); p->pending_heal = 0; }
        if (s->in_hook && w->tick >= p->hook_ready) {
            int inhale = deck(w) && w->wk.state == WS_WIND && w->wk.act == WA_INHALE;
            if (!inhale && dist2d(px0, pz0, s->hook_tx, s->hook_tz) <= 20 && hook_anchor_ok(w, s->hook_tx, s->hook_ty, s->hook_tz)) {
                p->hook_left = 12; p->hook_x = s->hook_tx; p->hook_y = s->hook_ty; p->hook_z = s->hook_tz; p->hook_ready = w->tick + 60;
            }
        }
        // sky-catch: an airborne player over the void hooks empty sky (islands; arena only if the rule is off)
        if (s->in_hook == 2 && !p->b.ground && p->skycatch_ready && (!deck(w) || !CFG.r.skycatch_off) && w->tick >= p->hook_ready) {
            p->hook_left = 12; p->hook_x = p->last_gx; p->hook_y = p->last_gy; p->hook_z = p->last_gz;
            p->skycatch_ready = 0; p->hook_ready = w->tick + 60; p->skycatches++;
            if (!deck(w)) { p->void_streak++; hurt_player(w, pi, 2, SRC_VOID, 0, 0, 0); }
        }
        if (s->in_edit) {
            int ok = 0;
            switch (s->in_edit) {
            case EDIT_PILLAR: ok = edit_cell(w, pi, p->b.x, p->b.z, 1, 0); if (ok) p->b.y += 1; break;
            case EDIT_DIG: ok = edit_cell(w, pi, p->b.x, p->b.z, -1, 0); break;
            case EDIT_BOX:
                ok = edit_cell(w, pi, p->b.x + 1, p->b.z, 2, 0) & edit_cell(w, pi, p->b.x - 1, p->b.z, 2, 0) &
                     edit_cell(w, pi, p->b.x, p->b.z + 1, 2, 0) & edit_cell(w, pi, p->b.x, p->b.z - 1, 2, 0) &
                     edit_cell(w, pi, p->b.x, p->b.z, 0, (int)p->b.y + 2);
                break;
            case EDIT_WALL: {
                float dx = s->hook_tx - p->b.x, dz = s->hook_tz - p->b.z; norm2(&dx, &dz);
                for (int k2 = -1; k2 <= 1; k2++) ok |= edit_cell(w, pi, p->b.x + dx * 1.5f - dz * k2, p->b.z + dz * 1.5f + dx * k2, 3, 0);
                break;
            }
            }
            (void)ok;
        }
        if (s->in_retreat) p->retreat_t++; else p->retreat_t = 0;
        if (s->in_creative && !(deck(w) && CFG.r.fight_lock)) p->creative = 1;
        if (s->in_relog) {
            if (CFG.r.health_persist) { p->alive = 0; p->deaths++; p->dead_at = w->tick; return; }  // counts as a death; health kept
            p->present = 0; p->relog_at = w->tick + 100; return;
        }
        if (deck(w) && p->retreat_t >= 60) {
            p->retreat_t = 0;
            if (CFG.r.roster_fixed) { p->roster = 0; p->inactive_until = 1 << 30; }       // out until the phase is won
            else { p->hp = 20; p->inactive_until = w->tick + 300; p->shield_until = w->tick + 300; }  // heal off-deck, come back
        }
    }
    if (p->kb_left > 0) { move_h(&w->ar, &p->b, 0.3f, 1.8f, p->kbx, p->kbz, 0); p->kb_left--; }
    if (p->lift_t > 0) {  // Updraft: up to +6 over 10 t, then descend at 0.15 b/t
        int up = p->lift_t > WK_UPD_FALL_T;
        float ny = p->b.y + (up ? 0.6f : -0.15f);
        if (up && blocked(&w->ar, p->b.x, p->b.z, 0.3f, 1.8f, ny, 0)) ny = p->b.y;
        float sup = support(&w->ar, p->b.x, p->b.z, 0.3f, p->b.y, 0);
        if (!up && ny <= sup) { ny = sup; p->lift_t = 1; }
        p->b.y = ny; p->b.ground = 0; p->b.vy = 0; p->b.peak = p->b.y;
        move_h(&w->ar, &p->b, 0.3f, 1.8f, ax * 2, az * 2, 0);
        p->lift_t--;
        if (p->lift_t == 0) { p->b.ground = sup > -50 && p->b.y <= sup + 0.01f; p->b.peak = p->b.y; }
    } else if (p->hook_left > 0) {
        float dx = p->hook_x - p->b.x, dy = p->hook_y - p->b.y, dz = p->hook_z - p->b.z, L = sqrtf(dx * dx + dy * dy + dz * dz);
        if (L <= 0.8f + 1.0f) {
            p->hook_left = 0;
            if (p->hook_y > p->b.y && fabsf(p->hook_y - col_top(&w->ar, p->hook_x, p->hook_z)) < 0.1f) { p->b.x = p->hook_x; p->b.z = p->hook_z; p->b.y = p->hook_y; }
        } else {
            float sdx = dx / L, sdy = dy / L, sdz = dz / L;
            move_h(&w->ar, &p->b, 0.3f, 1.8f, sdx, sdz, 0);
            float ny = p->b.y + sdy;
            if (!blocked(&w->ar, p->b.x, p->b.z, 0.3f, 1.8f, ny, 0)) p->b.y = ny;
            p->b.vy = 0; p->b.ground = 0; p->b.peak = p->b.y;
            p->hook_left--;
        }
    } else {
        int was_ground = p->b.ground;
        body_step(&w->ar, &p->b, 0.3f, 1.8f, 0.07f, ax, az, 0);
        if (p->b.ground && !was_ground && !deck(w)) {
            float fall = p->b.peak - p->b.y;
            if (fall > 5.0f) hurt_player(w, pi, ceilf((fall - 5.0f) * 0.75f), SRC_FALL, 0, 0, 0);
        }
    }
    if (p->b.ground) {
        p->b.peak = p->b.y; p->skycatch_ready = 1;
        p->last_gx = p->b.x; p->last_gy = p->b.y; p->last_gz = p->b.z;
        if (edge_dist(&w->ar, p->b.x, p->b.z) > 1.0f) { p->safe_x = p->b.x; p->safe_z = p->b.z; }
    }
    // activity (eligibility): >= 0.25 block in 20 t
    if (w->tick - p->act_tick >= 20) {
        if (dist2d(p->b.x, p->b.z, p->act_x, p->act_z) >= 0.25f) p->last_active = w->tick;
        p->act_x = p->b.x; p->act_z = p->b.z; p->act_tick = w->tick;
    }
    if (p->idle) p->last_active = -10000;
    // leaving the fight volume / the void
    if (deck(w)) {
        float r = sqrtf(p->b.x * p->b.x + p->b.z * p->b.z);
        if (p->b.y < DECK_VOL_LO || r > DECK_VOL_R || p->b.y > DECK_VOL_HI + 0.01f) deck_return(w, pi);
    } else if (p->b.y < -3) island_void(w, pi);
    // regen: outside fights (islands) always; on the deck only if the no-regen rule is off
    int regen = !deck(w) || !CFG.r.no_regen;
    if (p->alive && regen && w->tick % REGEN_TICKS == 0 && p->hp < 20) p->hp = fminf(20, p->hp + 1);
}

// ======================= setup / loop =======================
static void init_player(World *w, int i, float x, float z, const BotParams *bp, int strat) {
    Player *p = &w->p[i];
    memset(p, 0, sizeof *p);
    p->present = 1; p->alive = 1; p->roster = 1; p->hp = 20;
    p->b.x = x; p->b.z = z; p->b.ground = 1;
    p->last_counted = -100; p->bp = *bp; p->strat = strat;
    p->safe_x = x; p->safe_z = z; p->skycatch_ready = 1;
    p->soup_credits = CFG.k.soup_credits; p->exited_seq = -1;
    p->s.in_swing = -1; p->s.focus = -1;
    for (int k = 0; k <= MAXM; k++) p->s.seen_seq[k] = -1;
    p->b.yaw = atan2f(-z, -x);
    p->act_x = x; p->act_z = z; p->present_ok = 1; p->was_roster = 1;
}

static void init_mob(World *w, int i, int kind, float x, float z) {
    Mob *m = &w->m[i];
    memset(m, 0, sizeof *m);
    m->alive = 1; m->kind = kind; m->b.x = x; m->b.z = z; m->b.ground = 1; m->target = -1; m->prev_act = -1;
    m->home_x = x; m->home_z = z; m->best_d10 = 1000; m->last_attack = 0;
    switch (kind) {
    case K_DECKHAND: m->maxhp = DH_HP; m->r = 0.3f; m->h = 1.95f; break;
    case K_CAULKER: m->maxhp = CK_HP; m->r = 0.45f; m->h = 2.7f; break;
    case K_BOLTER: m->maxhp = BO_HP; m->r = 0.7f; m->h = 1.4f; break;
    case K_STOKER: m->maxhp = ST_HP; m->r = 0.3f; m->h = 1.8f; m->b.y = ST_HOVER; break;
    }
    m->hp = m->maxhp;
    m->state = MS_SEEK;
}

void world_wick(World *w, uint64_t seed, int np, const BotParams *bp, const int *strat, const Policy *wick) {
    memset(w, 0, sizeof *w);
    w->rng.s = seed * 0x9E3779B97F4A7C15ULL + 12345;
    w->wrng = (uint32_t)(seed * 2654435761u) ^ 0x5bd1e995u;
    if (!w->wrng) w->wrng = 1;
    arena_deck(&w->ar);
    w->np = np; w->wick_fight = 1;
    w->pol[K_NKIND] = wick;
    for (int i = 0; i < np; i++) {
        float lx = i == 0 ? 12 : i == 1 ? -12 : 0, lz = i == 2 ? 12 : i == 3 ? -12 : 0;
        init_player(w, i, lx * 0.9f, lz * 0.9f, &bp[i], strat ? strat[i] : STRAT_HONEST);
    }
    int roster = 0;
    for (int i = 0; i < np; i++) {
        if (w->p[i].strat == STRAT_LATE_JOIN) { w->p[i].roster = 0; w->p[i].present = 0; w->p[i].was_roster = 0; }
        if (w->p[i].strat == STRAT_IDLE_ALT) w->p[i].idle = 1;
        if (w->p[i].roster) roster++;
    }
    Wick *k = &w->wk;
    k->active = 1; k->phase = 1;
    k->maxhp = k->hp = (float)(CFG.k.wk_hp_base + CFG.k.wk_hp_per * (roster - 1));
    k->b.y = WK_HOVER; k->state = WS_IDLE; k->timer = 40; k->target = 0; k->last_target = -1;
    k->override_act = -1; k->last_draw = -1; k->last_hug_override = -1000;
    for (int a = 0; a < WA_N; a++) k->age[a] = -300;
    wick_refill_bag(w);
    w->res.phase_reached = 1; w->phase_hi = 1;
}

void world_mobs(World *w, uint64_t seed, const int *kinds, int nk, const BotParams *bp, int strat, Policy *const *mobpol) {
    memset(w, 0, sizeof *w);
    w->rng.s = seed * 0x9E3779B97F4A7C15ULL + 777;
    arena_island(&w->ar, &w->rng);
    w->np = 1;
    init_player(w, 0, 0.5f, 0.5f, bp, strat);
    w->p[0].roster = 0;
    w->p[0].soup_credits = 0;
    for (int k = 0; k < K_NKIND; k++) w->pol[k] = mobpol[k];
    w->nm = nk;
    for (int i = 0; i < nk; i++) {
        float x = 0, z = 0;
        for (int tries = 0; tries < 300; tries++) {
            float th = rng_f(&w->rng) * 6.2832f, d = 9 + rng_f(&w->rng) * 8;
            x = cosf(th) * d; z = sinf(th) * d;
            if (cell_at(&w->ar, x, z) == C_FLOOR && edge_dist(&w->ar, x, z) > 1.5f) break;
        }
        init_mob(w, i, kinds[i], x, z);
        w->m[i].decide_at = rng_i(&w->rng, 5);
    }
    w->p[0].b.yaw = rng_f(&w->rng) * 6.2832f;
}

void world_step(World *w) {
    w->tick++;
    for (int i = 0; i < w->np; i++) player_apply(w, i);
    for (int i = 0; i < w->np; i++) bot_think(w, i);
    for (int i = 0; i < w->nm; i++) if (w->m[i].alive) mob_update(w, i);
    proj_update(w);
    if (w->wick_fight) wick_update(w);
    if (w->res.done) return;
    if (!w->wick_fight) {
        int any = 0;
        for (int i = 0; i < w->nm; i++) any |= w->m[i].alive;
        if (!w->p[0].alive) end_fight(w, 0);
        else if (!any) end_fight(w, 1);
        else if (w->tick >= CFG.k.fight_ticks_mobs) end_fight(w, 2);
    } else if (w->tick >= CFG.k.fight_ticks_wick) end_fight(w, 2);
}

static void new_attempt(World *w) {
    Wick *k = &w->wk;
    w->attempt++;
    w->res.done = 0; w->res.winner = 0;
    k->phase = w->phase_hi;
    k->hp = k->maxhp * (k->phase >= 2 ? WK_P2_FRAC : 1.0f);
    k->state = WS_IDLE; k->timer = 40; k->immune_until = 0; k->override_act = -1; k->last_draw = -1;
    k->b.x = 0; k->b.z = 0; k->b.y = WK_HOVER; memset(k->dmg_ring, 0, sizeof k->dmg_ring);
    for (int a = 0; a < WA_N; a++) k->age[a] = w->tick - 300;
    wick_refill_bag(w);
    w->ar.bell_used = 0;
    w->wrng ^= (uint32_t)(w->attempt << 8) ^ (uint32_t)k->phase;
    if (!w->wrng) w->wrng = 1;
    for (int i = 0; i < w->np; i++) {
        Player *p = &w->p[i];
        if (!p->was_roster) continue;
        float lx = i == 0 ? 12 : i == 1 ? -12 : 0, lz = i == 2 ? 12 : i == 3 ? -12 : 0;
        p->alive = 1; p->present = 1; p->roster = 1; p->hp = 20; p->soup_credits = CFG.k.soup_credits;
        p->b.x = lx * 0.9f; p->b.z = lz * 0.9f; p->b.y = 0; p->b.vx = p->b.vy = p->b.vz = 0; p->b.ground = 1;
        p->inactive_until = 0; p->shield_until = 0; p->kb_left = 0; p->lift_t = 0; p->lifted = 0; p->hook_left = 0;
        p->hug = p->perch = 0; p->creative = 0; p->exited_seq = -1;
    }
}

void world_run(World *w) {
    for (;;) {
        while (!w->res.done) world_step(w);
        if (w->attempt == 0) {
            w->res.first_win = w->res.winner == 1;
            w->res.first_ticks = w->tick;
            float h = 0; int n = 0;
            for (int i = 0; i < w->np; i++) if (w->p[i].was_roster) { h += w->p[i].alive ? w->p[i].hp : 0; n++; }
            w->res.first_end_hp = n ? h / n : 0;
        }
        if (!w->wick_fight || w->res.winner != 0 || w->attempt + 1 >= CFG.k.max_attempts || w->tick >= CFG.k.fight_ticks_wick) break;
        new_attempt(w);
    }
    w->res.attempts = w->attempt + 1;
    w->res.total_ticks = w->tick + w->attempt * CFG.k.reclimb_ticks;
    for (int i = 0; i < w->np; i++) w->res.end_hp[i] = w->p[i].alive ? w->p[i].hp : 0;
    if (w->wick_fight && w->res.wick_frac == 0) w->res.wick_frac = w->wk.hp / w->wk.maxhp;
}
