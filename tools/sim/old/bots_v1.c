// Scripted / parameterised player bots. A bot only sees what a player sees:
// telegraphs are noticed after a reaction delay, and inputs reach the server one
// tick (50 ms) late. Skill presets fix physical limits (reaction, aim); learned
// players keep expert physical limits and evolve only their decisions.
#include <string.h>
#include "sim.h"

#define SPRINT 0.28f
#define REACH 3.0f

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

void bot_preset(BotParams *b, int skill) {
    memset(b, 0, sizeof *b);
    if (skill == 0) {        // novice
        b->react = 8; b->react_jit = 3; b->miss = 0.30f; b->swing_min = 0.5f; b->dodge = 0.35f; b->margin = 2;
        b->interrupt = 0; b->crit = 0.05f; b->sprint_hit = 0.1f; b->strafe = 0.1f; b->edge_care = 0.3f;
        b->panic = 0.6f; b->pillar = 0; b->scorch_in = 0.15f; b->inhale_ctr = 0.05f; b->aggression = 0.5f;
        b->punish = 0.3f; b->watch = 0.1f; b->smart = 0.2f; b->archer_pref = 0.2f;
    } else if (skill == 1) { // intermediate
        b->react = 5.6f; b->react_jit = 2; b->miss = 0.15f; b->swing_min = 0.8f; b->dodge = 0.75f; b->margin = 4;
        b->interrupt = 0.3f; b->crit = 0.3f; b->sprint_hit = 0.4f; b->strafe = 0.4f; b->edge_care = 0.6f;
        b->panic = 0.15f; b->pillar = 0.3f; b->scorch_in = 0.6f; b->inhale_ctr = 0.35f; b->aggression = 0.7f;
        b->punish = 0.7f; b->watch = 0.4f; b->smart = 0.6f; b->archer_pref = 0.5f;
    } else {                 // expert
        b->react = 4; b->react_jit = 1.5f; b->miss = 0.05f; b->swing_min = 0.95f; b->dodge = 0.95f; b->margin = 3;
        b->interrupt = 0.8f; b->crit = 0.6f; b->sprint_hit = 0.8f; b->strafe = 0.8f; b->edge_care = 0.9f;
        b->panic = 0; b->pillar = 0.9f; b->scorch_in = 0.95f; b->inhale_ctr = 0.85f; b->aggression = 0.8f;
        b->punish = 0.95f; b->watch = 0.8f; b->smart = 0.95f; b->archer_pref = 0.8f;
    }
}

void bot_from_vec(BotParams *b, const float *v) {
    float *f = (float *)b;
    for (int i = 0; i < BP_N; i++) f[i] = 1.0f / (1.0f + expf(-v[i]));
    b->react = 4; b->react_jit = 1.5f; b->miss = 0.05f;     // expert physical limits
    b->swing_min = 0.6f + 0.4f * b->swing_min;
    b->margin = 1 + 7 * b->margin;
    b->panic = 0;
}

static void norm(float *x, float *z) {
    float L = sqrtf(*x * *x + *z * *z);
    if (L > 1e-6f) { *x /= L; *z /= L; }
}

typedef struct { int active; float ex, ez, need, ttf; } Evade;

static void consider(Evade *e, int inzone, float ex, float ez, float need, float ttf, float margin) {
    if (!inzone) return;
    if (ttf > need + margin) return;          // not yet: experts wait and keep attacking
    if (!e->active || ttf < e->ttf) { e->active = 1; e->ex = ex; e->ez = ez; e->need = need; e->ttf = ttf; }
}

void bot_think(World *w, int pi) {
    Player *P = &w->p[pi];
    BotParams *bp = &P->bp;
    BotState *S = &P->s;
    Rng *r = &w->rng;
    const Arena *A = &w->ar;
    S->in_dx = S->in_dz = 0; S->in_sprint = 0; S->in_jump = 0; S->in_attack = -1;
    if (!P->alive || w->tick < P->inactive_until) return;
    int t = w->tick;
    float px = P->b.x, pz = P->b.z;
    float inx, inz; inland(A, px, pz, &inx, &inz);
    float ped = edge_dist(A, px, pz);

    // ---- notice telegraphs (after the reaction delay) ----
    for (int mi = 0; mi < w->nm; mi++) {
        Mob *m = &w->m[mi];
        if (!m->alive) continue;
        if (m->state == ST_WINDUP && m->seq != S->seen_seq[mi]) {
            S->seen_seq[mi] = m->seq;
            int rt = (int)lrintf(bp->react + rng_n(r) * bp->react_jit);
            if (rt < 2) rt = 2;
            S->rt[mi] = rt;
            S->notice[mi] = m->wind_start + rt;
            S->will_dodge[mi] = rng_f(r) < bp->dodge;
            S->will_int[mi] = rng_f(r) < bp->interrupt;
            float sp = m->atk == A_SCORCH ? bp->scorch_in : m->atk == A_INHALE ? bp->inhale_ctr
                     : m->atk == A_DIVE ? bp->pillar : m->atk == A_CLAW ? bp->watch : bp->smart;
            S->will_special[mi] = rng_f(r) < sp;
            S->side[mi] = rng_f(r) < 0.5f ? 1 : -1;
        }
    }

    // ---- focus target ----
    if (S->focus < 0 || S->focus >= w->nm || !w->m[S->focus].alive || t >= S->refocus_at) {
        float best = -1e9; int bi = -1, cur = S->focus;
        for (int mi = 0; mi < w->nm; mi++) {
            Mob *m = &w->m[mi];
            if (!m->alive) continue;
            float d = dist2d(px, pz, m->b.x, m->b.z);
            float s = -d;
            if (m->kind == K_ARCHER) s += 6 * bp->archer_pref;
            if (m->kind == K_WATCHER && d < 5) s += 5 * bp->watch;
            if (m->state == ST_STUN || m->state == ST_RECOVER) s += 3 * bp->punish;
            if (m->kind == K_CHARGER) s -= 2 * bp->smart;
            s += (1 - m->hp / m->maxhp) * 3 * bp->smart;
            if (mi == cur) s += 2;
            if (s > best) { best = s; bi = mi; }
        }
        S->focus = bi; S->refocus_at = t + 10;
    }
    if (S->focus < 0) return;
    Mob *F = &w->m[S->focus];

    // ---- threats ----
    Evade ev = {0};
    int int_target = -1, int_wait = 0, fear = -1;
    int hide = 0; float hx = 0, hz = 0;
    int look = -1;
    for (int mi = 0; mi < w->nm; mi++) {
        Mob *m = &w->m[mi];
        if (!m->alive || S->seen_seq[mi] != m->seq) continue;
        int boss = m->kind == K_BOSS;
        if (!boss && m->target != pi) continue;
        float mx = m->b.x, mz = m->b.z;
        float d = dist2d(px, pz, mx, mz);
        float dhit = d - m->r;
        int left = mob_wind_left(w, m);
        if (m->state == ST_WINDUP) {
            if (t < S->notice[mi]) continue;
            int cd_ok = P->since_swing + left >= (int)(CFG.sword_cd * 0.5f);
            int immune = boss && t < m->immune_until && bp->smart > 0.5f;
            int can_int = S->will_int[mi] && !immune && cd_ok && dhit - REACH <= SPRINT * (left - 2);
            if (m->atk == A_INHALE) can_int = can_int && S->will_special[mi];
            if (can_int && (m->atk != A_INHALE || dhit - REACH <= SPRINT * (left - 18))) {
                if (int_target < 0) { int_target = mi; int_wait = m->atk == A_INHALE && left > 15; }
                continue;
            }
            if (mi == S->focus && !S->will_int[mi]) fear = mi;
            switch (m->atk) {
            case A_GUST: {
                float rx = px - mx, rz = pz - mz;
                float along = rx * m->adx + rz * m->adz, perp = -rx * m->adz + rz * m->adx;
                float s = perp > 0 ? 1.0f : -1.0f;
                if (fabsf(perp) < 0.3f) {
                    s = S->side[mi];
                    if (rng_f(r) < bp->smart) s = (-m->adz * inx + m->adx * inz) > 0 ? 1.0f : -1.0f;
                }
                if (S->will_dodge[mi])
                    consider(&ev, along > -1 && along < 18.5f && fabsf(perp) < 1.9f, -m->adz * s, m->adx * s,
                             (1.9f - fabsf(perp)) / SPRINT, (float)left, bp->margin);
                break;
            }
            case A_UPDRAFT: {
                float dc = dist2d(px, pz, m->ax, m->az);
                float ex = px - m->ax, ez = pz - m->az;
                if (dc < 0.3f) { ex = inx; ez = inz; }
                norm(&ex, &ez);
                if (S->will_dodge[mi]) consider(&ev, dc < 3.7f, ex, ez, (3.8f - dc) / SPRINT, (float)left, bp->margin);
                break;
            }
            case A_DIVE: {
                int lock_seen = t >= m->wind_start + m->wind_len - DIVE_LOCK_BEFORE + S->rt[mi];
                if (!lock_seen && S->will_special[mi]) {
                    int ok; float sx, sz;
                    pillar_hide(A, px, pz, mx, mz, 7, &sx, &sz, &ok);
                    if (ok) { hide = 1; hx = sx; hz = sz; }
                }
                if (lock_seen && S->will_dodge[mi] && !(S->will_special[mi] && pillar_between(A, mx, mz, px, pz))) {
                    float dc = dist2d(px, pz, m->ax, m->az);
                    float ex = px - m->ax, ez = pz - m->az;
                    if (dc < 0.3f) { ex = -m->adz; ez = m->adx; }
                    norm(&ex, &ez);
                    float ttf = left + dist2d(mx, mz, m->ax, m->az) / 1.1f;
                    consider(&ev, dc < 2.8f, ex, ez, (2.9f - dc) / SPRINT, ttf, bp->margin);
                }
                break;
            }
            case A_SCORCH: {
                if (S->will_special[mi]) {
                    float ex = mx - px, ez = mz - pz; norm(&ex, &ez);
                    consider(&ev, d > 3.4f, ex, ez, (d - 3.0f) / SPRINT, (float)left, 40);
                }
                break;
            }
            case A_INHALE: {
                if (S->will_special[mi] && los(A, mx, mz, px, pz)) {
                    int ok; float sx, sz;
                    pillar_hide(A, px, pz, mx, mz, SPRINT * left * 0.8f, &sx, &sz, &ok);
                    if (ok) { hide = 1; hx = sx; hz = sz; }
                }
                break;
            }
            case A_SHOVE: case A_CLAW: {
                if (m->atk == A_CLAW && S->will_special[mi]) look = mi;
                float ex = px - mx, ez = pz - mz; norm(&ex, &ez);
                if (rng_f(r) < bp->smart) { ex += inx * 0.9f; ez += inz * 0.9f; norm(&ex, &ez); }
                if (S->will_dodge[mi]) consider(&ev, d < 3.0f, ex, ez, (3.1f - d) / SPRINT, (float)left, bp->margin);
                break;
            }
            case A_BOLT: {
                if (S->will_dodge[mi] && left <= bp->margin + 1 && t >= S->dodge_until && los(A, mx, mz, px, pz)) {
                    float ux = px - mx, uz = pz - mz; norm(&ux, &uz);
                    float s = S->side[mi];
                    if (rng_f(r) < bp->smart) s = (-uz * inx + ux * inz) > 0 ? 1.0f : -1.0f;
                    S->dodge_until = t + 10; S->dodge_dx = -uz * s; S->dodge_dz = ux * s;
                }
                break;
            }
            case A_CHARGE: {
                float rx = px - mx, rz = pz - mz;
                float along = rx * m->adx + rz * m->adz, perp = -rx * m->adz + rz * m->adx;
                float s = perp > 0 ? 1.0f : -1.0f;
                if (fabsf(perp) < 0.3f) s = rng_f(r) < bp->smart ? ((-m->adz * inx + m->adx * inz) > 0 ? 1.0f : -1.0f) : S->side[mi];
                float ttf = left + fmaxf(0, along) / (CFG.charge_speed / TPS);
                if (S->will_dodge[mi]) consider(&ev, along > -1 && along < 15 && fabsf(perp) < 1.4f, -m->adz * s, m->adx * s,
                                                (1.5f - fabsf(perp)) / SPRINT, ttf, bp->margin);
                break;
            }
            }
        } else if (m->state == ST_ACTIVE) {
            if (m->atk == A_DIVE) {
                if (t < m->wind_start + m->wind_len - DIVE_LOCK_BEFORE + S->rt[mi]) continue;   // must see the lock first
                float dc = dist2d(px, pz, m->ax, m->az);
                float ex = px - m->ax, ez = pz - m->az;
                if (dc < 0.3f) { ex = -m->adz; ez = m->adx; }
                norm(&ex, &ez);
                float ttf = dist2d(mx, mz, m->ax, m->az) / 1.1f;
                if (S->will_dodge[mi]) consider(&ev, dc < 2.8f, ex, ez, (2.9f - dc) / SPRINT, ttf, bp->margin);
            } else if (m->atk == A_CHARGE) {
                float rx = px - mx, rz = pz - mz;
                float along = rx * m->adx + rz * m->adz, perp = -rx * m->adz + rz * m->adx;
                float s = perp > 0 ? 1.0f : -1.0f;
                if (S->will_dodge[mi]) consider(&ev, along > -1 && along < 15 && fabsf(perp) < 1.4f, -m->adz * s, m->adx * s,
                                                (1.5f - fabsf(perp)) / SPRINT, along / (CFG.charge_speed / TPS), bp->margin);
            }
        }
    }

    // ---- watcher awareness ----
    if (look < 0 && t >= S->look_until) {
        for (int mi = 0; mi < w->nm; mi++) {
            Mob *m = &w->m[mi];
            if (m->alive && m->kind == K_WATCHER && mi != S->focus && rng_f(r) < bp->watch * 0.05f) {
                S->look_until = t + 6; S->look_mob = mi;
            }
        }
    }
    if (look < 0 && t < S->look_until && w->m[S->look_mob].alive) look = S->look_mob;

    // ---- panic near the edge (novices) ----
    if (t >= S->panic_until && ped < 2.5f && (ev.active || fear >= 0) && rng_f(r) < bp->panic * 0.15f) {
        float th = rng_f(r) * 6.2832f;
        S->panic_until = t + 8; S->panic_dx = cosf(th); S->panic_dz = sinf(th);
    }

    // ---- movement ----
    float dx = 0, dz = 0;
    int sprint = 0, swing_mob = -1, faced_move = 0;
    Mob *T = int_target >= 0 ? &w->m[int_target] : F;
    int swing_idx = int_target >= 0 ? int_target : S->focus;
    float tdx = T->b.x - px, tdz = T->b.z - pz, td = sqrtf(tdx * tdx + tdz * tdz) + 1e-6f;
    float tux = tdx / td, tuz = tdz / td;
    int panicking = t < S->panic_until;
    if (panicking) {
        dx = S->panic_dx; dz = S->panic_dz; sprint = 1; faced_move = 1;
    } else if (ev.active) {
        dx = ev.ex; dz = ev.ez; sprint = 1; faced_move = 1;
    } else if (t < S->dodge_until) {
        dx = S->dodge_dx; dz = S->dodge_dz; sprint = 1; faced_move = 1;
    } else if (hide) {
        dx = hx - px; dz = hz - pz;
        if (dx * dx + dz * dz < 0.2f) dx = dz = 0;
        sprint = 1; faced_move = 1;
    } else {
        int boss = T->kind == K_BOSS;
        int window = (T->state == ST_STUN || T->state == ST_RECOVER) && rng_f(r) < bp->punish + 0.5f;
        float want = T->r + 2.2f;
        if (boss && !window && int_target < 0) want = T->r + 2.2f + (1 - bp->aggression) * 5;
        if (fear == S->focus && int_target < 0) want = T->r + 4.0f;
        if (T->kind == K_CHARGER && T->state != ST_STUN && T->state != ST_RECOVER && int_target < 0) want = T->r + 2.6f;
        float radial = clampf(td - want, -1.5f, 3.0f);
        dx = tux * radial; dz = tuz * radial;
        if (td < want + 1.0f) {   // strafe around the target
            if (t >= S->strafe_flip_at) { S->strafe_dir = rng_f(r) < 0.5f ? 1 : -1; S->strafe_flip_at = t + 20 + rng_i(r, 30); }
            dx += -tuz * S->strafe_dir * bp->strafe; dz += tux * S->strafe_dir * bp->strafe;
            // keep my back to the island interior: drift toward the inland side of the target
            float ix, iz; inland(A, T->b.x, T->b.z, &ix, &iz);
            float gx = T->b.x + ix * want - px, gz = T->b.z + iz * want - pz;
            float gl = sqrtf(gx * gx + gz * gz) + 1e-6f;
            dx += gx / gl * bp->edge_care * 0.8f; dz += gz / gl * bp->edge_care * 0.8f;
        }
        if (td > want + 2) sprint = 1;
        if (int_target >= 0 && !int_wait) sprint = 1;
    }
    if (!panicking) {
        float keep = 1.0f + bp->edge_care * 2.5f;
        if (ped < keep) { dx += inx * (keep - ped) * 1.5f; dz += inz * (keep - ped) * 1.5f; }
    }
    float L = sqrtf(dx * dx + dz * dz);
    if (L > 1e-3f) {
        dx /= L; dz /= L;
        int guard = !panicking || ((S->panic_until + pi) & 1);
        if (guard) {
            // people do not walk off cliffs on purpose
            for (int k = 0; k < 2; k++) {
                float probe = k ? 1.2f : 0.6f;
                if (cell_at(A, px + dx * probe, pz + dz * probe) == C_VOID || edge_dist(A, px + dx * probe, pz + dz * probe) < 0.2f) {
                    float dot = dx * inx + dz * inz;
                    if (dot < 0) { dx -= dot * inx; dz -= dot * inz; }
                    float l2 = sqrtf(dx * dx + dz * dz);
                    if (l2 > 1e-3f) { dx /= l2; dz /= l2; } else { dx = dz = 0; }
                }
            }
        }
    }

    // ---- facing ----
    float yaw = atan2f(tuz, tux);
    if (look >= 0) {
        Mob *wm = &w->m[look];
        yaw = atan2f(wm->b.z - pz, wm->b.x - px);
    }
    if (faced_move && (dx != 0 || dz != 0) && look < 0) {
        // turning to run lets you sprint; you can still swing if the target is nearly in front
        if (!(td - T->r <= REACH && P->since_swing >= CFG.sword_cd)) yaw = atan2f(dz, dx);
    }
    // sprint only when moving roughly forward
    if (sprint && (dx != 0 || dz != 0)) {
        float c = dx * cosf(yaw) + dz * sinf(yaw);
        if (c < 0.5f) sprint = 0;
    }

    // ---- swing ----
    float cd = player_cd(P);
    float fc = (tdx * cosf(P->b.yaw) + tdz * sinf(P->b.yaw)) / td;
    int in_reach = td - T->r <= REACH - 0.05f && (fc > 0.5f || td < T->r + 0.8f);
    int may_swing = in_reach && look < 0 && !(fear == swing_idx && int_target < 0);
    if (int_target >= 0 && int_wait) may_swing = 0;
    if (P->since_swing == 1) S->crit_jump = rng_f(r) < bp->crit;
    if (may_swing) {
        float need = int_target >= 0 ? 0.5f : bp->swing_min;
        if (S->crit_jump && int_target < 0 && ped > 2.5f) {
            if (P->b.ground && cd > 0.45f && cd < 0.75f) S->in_jump = 1;
            if (!P->b.ground && P->b.vy < 0 && cd >= 0.9f) swing_mob = swing_idx;
            if (P->b.ground && cd >= 1.0f && P->since_swing > CFG.sword_cd + 6) swing_mob = swing_idx;
        } else if (cd >= need) swing_mob = swing_idx;
        if (swing_mob >= 0 && rng_f(r) < bp->sprint_hit && P->b.ground) sprint = 1;
    }
    S->in_dx = dx; S->in_dz = dz; S->in_sprint = sprint; S->in_yaw = yaw; S->in_attack = swing_mob;
    (void)faced_move;
}
