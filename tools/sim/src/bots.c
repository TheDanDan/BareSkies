// Player bots for sim v2. A bot sees what a player sees: telegraphs are noticed after a reaction delay,
// inputs act one tick later. Honest skill presets plus scripted cheese strategies (STRAT_*).
#include <string.h>
#include "sim.h"

#define SPRINT 0.28f
#define WSLOT MAXM   // notice slot used for Wick

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static void norm2(float *x, float *z) { float L = sqrtf(*x * *x + *z * *z); if (L > 1e-6f) { *x /= L; *z /= L; } }
static const float PC[4][2] = {{-7, -7}, {7, -7}, {-7, 7}, {7, 7}};

void bot_preset(BotParams *b, int skill) {
    memset(b, 0, sizeof *b);
    if (skill == 0) {        // novice: 400 +- 150 ms, no staggers or parries, panics near edges
        b->react = 8; b->react_jit = 3; b->miss = 0.30f; b->dodge = 0.45f; b->margin = 2; b->stagger = 0; b->parry = 0;
        b->early_swing = 0.8f; b->cover = 0.3f; b->scorch_in = 0.35f; b->updraft_in = 0; b->bell_bait = 0; b->hook_dodge = 0;
        b->skycatch = 0.2f; b->soup_hp = 6; b->greed = 0.3f; b->edge_care = 0.3f; b->panic = 0.6f; b->watch = 0.1f; b->smart = 0.2f;
    } else if (skill == 1) { // intermediate: 280 ms, dodges most telegraphs, occasional staggers
        b->react = 5.6f; b->react_jit = 1.6f; b->miss = 0.15f; b->dodge = 0.75f; b->margin = 4; b->stagger = 0.3f; b->parry = 0.5f;
        b->early_swing = 0.3f; b->cover = 0.7f; b->scorch_in = 0.75f; b->updraft_in = 0.2f; b->bell_bait = 0.3f; b->hook_dodge = 0.2f;
        b->skycatch = 0.6f; b->soup_hp = 9; b->greed = 0.6f; b->edge_care = 0.6f; b->panic = 0.15f; b->watch = 0.4f; b->smart = 0.6f;
    } else {                 // expert: 190 +- 40 ms, dodges late, pillars for Dive, runs in on Scorch, parries Inhale
        b->react = 3.8f; b->react_jit = 0.8f; b->miss = 0.05f; b->dodge = 0.95f; b->margin = 3; b->stagger = 0.8f; b->parry = 0.85f;
        b->early_swing = 0.05f; b->cover = 0.95f; b->scorch_in = 0.97f; b->updraft_in = 0.7f; b->bell_bait = 0.9f; b->hook_dodge = 0.5f;
        b->skycatch = 0.9f; b->soup_hp = 10; b->greed = 0.9f; b->edge_care = 0.9f; b->panic = 0; b->watch = 0.8f; b->smart = 0.95f;
    }
}

typedef struct { int active; float ex, ez, ttf; } Evade;
static void consider(Evade *e, int inzone, float ex, float ez, float need, float ttf, float margin) {
    if (!inzone || ttf > need + margin) return;
    if (!e->active || ttf < e->ttf) { e->active = 1; e->ex = ex; e->ez = ez; e->ttf = ttf; }
}

static int notice(World *w, Player *P, int slot, int seq, int start) {
    BotState *S = &P->s;
    if (S->seen_seq[slot] != seq) {
        S->seen_seq[slot] = seq;
        int rt = (int)lrintf(P->bp.react + rng_n(&w->rng) * P->bp.react_jit);
        if (rt < 2) rt = 2;
        S->rt[slot] = rt; S->notice[slot] = start + rt;
        S->will[slot] = rng_f(&w->rng) < P->bp.dodge;
        S->side[slot] = rng_f(&w->rng) < 0.5f ? 1 : -1;
        S->plan[slot] = 0;
        return 2;  // new
    }
    return w->tick >= S->notice[slot];
}

// hide spot: far side of the nearest pillar relative to (bx,bz)
static int hide_spot(const World *w, float px, float pz, float bx, float bz, float maxd, float *hx, float *hz, int need_bell) {
    float best = maxd; int ok = 0;
    for (int q = 0; q < 4; q++) {
        if (need_bell && (w->ar.bell_used >> q & 1)) continue;
        float dx = PC[q][0] - bx, dz = PC[q][1] - bz; norm2(&dx, &dz);
        float sx = PC[q][0] + dx * 2.3f, sz = PC[q][1] + dz * 2.3f;
        if (sx * sx + sz * sz > 14 * 14) continue;
        float d = dist2d(px, pz, sx, sz);
        if (d < best) { best = d; *hx = sx; *hz = sz; ok = 1; }
    }
    return ok;
}

static void move_to(float px, float pz, float gx, float gz, float *dx, float *dz, float stop) {
    float x = gx - px, z = gz - pz, L = sqrtf(x * x + z * z);
    if (L < stop) { *dx = *dz = 0; return; }
    *dx = x / L; *dz = z / L;
}

// keep people from walking off: void ahead -> drop the outward component
static void edge_guard(World *w, Player *P, float *dx, float *dz) {
    float L = sqrtf(*dx * *dx + *dz * *dz);
    if (L < 1e-3f) return;
    float ix, iz; inland(&w->ar, P->b.x, P->b.z, &ix, &iz);
    for (int k = 0; k < 2; k++) {
        float pr = k ? 1.2f : 0.6f;
        if (col_top(&w->ar, P->b.x + *dx / L * pr, P->b.z + *dz / L * pr) < -50) {
            float dot = *dx * ix + *dz * iz;
            if (dot < 0) { *dx -= dot * ix; *dz -= dot * iz; }
        }
    }
}

// ======================= Wick fight =======================
static void wick_bot(World *w, int pi) {
    Player *P = &w->p[pi]; BotParams *bp = &P->bp; BotState *S = &P->s; Wick *k = &w->wk;
    int t = w->tick;
    float px = P->b.x, pz = P->b.z, wx = k->b.x, wz = k->b.z;
    float dW = dist2d(px, pz, wx, wz);
    Evade ev = {0};
    int goal_set = 0; float gx = 0, gz = 0; int sprint = 0, swing = 0, hook = 0; float hx = 0, hy = 0, hz = 0;
    int inhale_hold = 0;
    int immune = t < k->immune_until;
    if (k->state == WS_WIND || k->state == WS_RESOLVE) {
        int n = notice(w, P, WSLOT, k->seq, k->wind_start);
        if (n == 2) {  // plan for this attack
            Rng *r = &w->rng;
            int plan = 0;
            switch (k->act) {
            case WA_GALE: plan = rng_f(r) < bp->cover; break;
            case WA_UPDRAFT: plan = rng_f(r) < bp->updraft_in && !immune; break;
            case WA_DIVE: plan = rng_f(r) < bp->bell_bait; break;
            case WA_SCORCH: plan = rng_f(r) < bp->scorch_in; break;
            case WA_INHALE: plan = rng_f(r) < bp->parry && !immune ? 1 : (rng_f(r) < bp->cover ? 2 : 0);
                if (plan == 1 && rng_f(r) < bp->early_swing) plan = 3; break;
            }
            S->plan[WSLOT] = (uint8_t)plan;
            n = t >= S->notice[WSLOT];
        }
        int left = k->state == WS_WIND ? k->wind_len - k->timer : 0;
        int plan = S->plan[WSLOT], will = S->will[WSLOT];
        if (n) switch (k->act) {
        case WA_GALE: {
            if (k->state != WS_WIND) break;
            float rx = px - wx, rz = pz - wz;
            int bl = 0; float bp_ = 1e9;
            for (int l = 0; l < k->nl; l++) { float pp = fabsf(-rx * k->ldz[l] + rz * k->ldx[l]); if (pp < bp_ && rx * k->ldx[l] + rz * k->ldz[l] > -1) { bp_ = pp; bl = l; } }
            float ldx = k->ldx[bl], ldz = k->ldz[bl];
            float along = rx * ldx + rz * ldz, perp = -rx * ldz + rz * ldx;
            int inzone = along > -1 && along < WK_GALE_LEN + 1 && fabsf(perp) < WK_GALE_HALF + 0.6f;
            int covered = !ray_clear(&w->ar, wx, 1.0f, wz, px, P->b.y + 1.0f, pz);
            if (plan && will && !covered) {
                float sx, sz;
                if (hide_spot(w, px, pz, wx, wz, SPRINT * left + 0.5f, &sx, &sz, 0)) { gx = sx; gz = sz; goal_set = 1; sprint = 1; break; }
            }
            if (covered) break;
            float s = perp > 0 ? 1.0f : -1.0f;
            if (fabsf(perp) < 0.3f) { s = S->side[WSLOT]; if (rng_f(&w->rng) < bp->smart) s = (-ldz * -px + ldx * -pz) > 0 ? 1.0f : -1.0f; }
            if (will) consider(&ev, inzone, -ldz * s, ldx * s, (WK_GALE_HALF + 0.7f - fabsf(perp)) / SPRINT, (float)left, bp->margin);
            break;
        }
        case WA_UPDRAFT: {
            if (k->state != WS_WIND) {
                if (P->lifted) { gx = wx; gz = wz; goal_set = 1; swing = 1; }
                break;
            }
            int bl = 0; float dc = 1e9;
            for (int l = 0; l < k->nl; l++) { float dd = dist2d(px, pz, k->lx[l], k->lz[l]); if (dd < dc) { dc = dd; bl = l; } }
            if (plan && k->target == pi) { gx = k->px; gz = k->pz; goal_set = 1; break; }   // step in, hit it in the air
            float ex = px - k->lx[bl], ez = pz - k->lz[bl];
            if (dc < 0.3f) { ex = -px; ez = -pz; }
            norm2(&ex, &ez);
            if (will) consider(&ev, dc < WK_UPD_R + 0.5f, ex, ez, (WK_UPD_R + 0.8f - dc) / SPRINT, (float)left, bp->margin);
            break;
        }
        case WA_DIVE: {
            int lock_seen = (k->state == WS_RESOLVE) && t >= k->wind_start + k->wind_len + S->rt[WSLOT];
            if (k->state == WS_WIND && plan && k->target == pi) {   // bait the bell: stand behind an unused pillar
                float sx, sz;
                if (hide_spot(w, px, pz, wx, wz, 9, &sx, &sz, 1)) { gx = sx; gz = sz; goal_set = 1; sprint = 1; }
            }
            if (lock_seen && k->state == WS_RESOLVE) {
                float dc = dist2d(px, pz, k->px, k->pz), ex = px - k->px, ez = pz - k->pz;
                if (dc < 0.3f) { ex = -k->dirz; ez = k->dirx; }
                norm2(&ex, &ez);
                float ttf = (float)(WK_DIVE_TRAVEL - k->timer);
                float want = plan ? 2.6f : WK_DIVE_R + 0.7f;
                if (will) consider(&ev, dc < want, ex, ez, (want + 0.1f - dc) / SPRINT, ttf, 1);
            }
            break;
        }
        case WA_SCORCH: {
            if (k->state != WS_WIND || !plan) break;
            float r = sqrtf(px * px + pz * pz);
            if (r > 3.5f) {
                gx = 0; gz = 0; goal_set = 1; sprint = 1;
                if (r > 9 && rng_f(&w->rng) < bp->hook_dodge * 0.2f) { hook = 1; hx = -px / r * 1.5f; hy = 0; hz = -pz / r * 1.5f; }
            }
            break;
        }
        case WA_INHALE: {
            if (k->state != WS_WIND) break;
            if (plan == 1 || plan == 3) {   // parry: be in reach for the last 16 t, don't swing before
                gx = wx; gz = wz; goal_set = 1; sprint = dW > 4;
                if (plan == 3) swing = 1;                     // swings early, clang: forfeit
                else if (left <= WK_INH_PARRY - 1) swing = 1;
                else inhale_hold = 1;
            } else if (plan == 2) {
                float sx, sz;
                if (hide_spot(w, px, pz, wx, wz, SPRINT * left + 1, &sx, &sz, 0)) { gx = sx; gz = sz; goal_set = 1; sprint = 1; }
            }
            break;
        }
        }
    }
    // openings and stuns: go and hit
    int window = (k->state == WS_OPEN || k->state == WS_OPEN_SINK || k->state == WS_STUN) && k->hits_left[pi] > 0;
    if (k->state == WS_OPEN_SINK) window = 1;
    if (!goal_set && !ev.active && window && rng_f(&w->rng) < 0.5f + bp->greed) { gx = wx; gz = wz; goal_set = 1; sprint = dW > 3; swing = 1; }
    // soup when safe
    if (P->hp <= bp->soup_hp && k->state == WS_IDLE && !ev.active && P->soup_credits > 0) S->in_eat = 1;
    // idle positioning: stay near Wick but off the rim, near the middle
    if (!goal_set) {
        float ux = px - wx, uz = pz - wz; norm2(&ux, &uz);
        float pref = 4.0f + (1 - bp->greed) * 3;
        gx = wx + ux * pref; gz = wz + uz * pref;
        float r = sqrtf(gx * gx + gz * gz);
        float rmax = 11 - bp->edge_care * 3;
        if (r > rmax) { gx *= rmax / r; gz *= rmax / r; }
        if (t >= S->strafe_flip_at) { S->strafe_dir = rng_f(&w->rng) < 0.5f ? 1 : -1; S->strafe_flip_at = t + 20 + rng_i(&w->rng, 30); }
        gx += -uz * S->strafe_dir * 1.5f; gz += ux * S->strafe_dir * 1.5f;
    }
    float dx, dz;
    if (ev.active) { dx = ev.ex; dz = ev.ez; sprint = 1;
        if (P->strat == STRAT_HOOK_DODGE || rng_f(&w->rng) < bp->hook_dodge * 0.3f) { hook = 1; hx = px + dx * 7; hy = 0; hz = pz + dz * 7; }
    } else move_to(px, pz, gx, gz, &dx, &dz, swing ? 1.2f : 0.5f);
    // never walk through the rim gaps
    float nr = sqrtf((px + dx) * (px + dx) + (pz + dz) * (pz + dz));
    if (nr > 14.0f) { float ox = px / (nr + 1e-6f), oz = pz / (nr + 1e-6f), dot = dx * ox + dz * oz; if (dot > 0) { dx -= dot * ox; dz -= dot * oz; } }
    // facing: Wick when swinging, else the way we run when evading
    float yaw = atan2f(wz - pz, wx - px);
    if (ev.active && !swing) yaw = atan2f(dz, dx);
    if (sprint && (dx || dz)) { float c = dx * cosf(yaw) + dz * sinf(yaw); if (c < 0.5f) { if (!swing) yaw = atan2f(dz, dx); else sprint = 0; } }
    S->in_dx = dx; S->in_dz = dz; S->in_sprint = sprint; S->in_yaw = yaw;
    if (swing && !inhale_hold && t - P->last_counted >= T_COUNTED_GATE) S->in_swing = TGT_WICK;
    if (hook) { S->in_hook = 1; S->hook_tx = hx; S->hook_ty = hy; S->hook_tz = hz; }
    // novices flail at a nearby Wick
    if (bp->stagger == 0 && dW < 3.5f && rng_f(&w->rng) < 0.15f && S->in_swing == -1) S->in_swing = TGT_WICK;
}

// ======================= ordinary mobs =======================
static void mob_bot(World *w, int pi) {
    Player *P = &w->p[pi]; BotParams *bp = &P->bp; BotState *S = &P->s;
    int t = w->tick;
    float px = P->b.x, pz = P->b.z;
    float inx, inz; inland(&w->ar, px, pz, &inx, &inz);
    float ped = edge_dist(&w->ar, px, pz);
    // sky-catch when knocked over the void
    if (!P->b.ground && col_top(&w->ar, px, pz) < -50 && P->skycatch_ready) {
        if (S->sky_at == 0) { S->sky_at = t + (int)bp->react; S->sky_will = rng_f(&w->rng) < bp->skycatch; }
        if (t >= S->sky_at && S->sky_will) S->in_hook = 2;
    } else S->sky_at = 0;
    // focus
    if (S->focus < 0 || S->focus >= w->nm || !w->m[S->focus].alive || t >= S->refocus_at) {
        float best = -1e9; int bi = -1;
        for (int mi = 0; mi < w->nm; mi++) {
            Mob *m = &w->m[mi];
            if (!m->alive) continue;
            float d = dist2d(px, pz, m->b.x, m->b.z), s = -d;
            if (m->kind == K_STOKER) s += 4 * bp->smart;
            if (m->state == MS_STUN || m->state == MS_OPEN || m->state == MS_DORMANT || m->state == MS_RECOVER) s += 5 * bp->smart;
            if (m->kind == K_CAULKER && !(m->state == MS_OPEN || m->state == MS_DORMANT || m->state == MS_TELL)) s -= 8 * bp->smart;
            if (mi == S->focus) s += 2;
            if (s > best) { best = s; bi = mi; }
        }
        S->focus = bi; S->refocus_at = t + 10;
    }
    if (S->focus < 0) return;
    Evade ev = {0};
    int stag = -1, fear = -1, look = -1;
    for (int mi = 0; mi < w->nm; mi++) {
        Mob *m = &w->m[mi];
        if (!m->alive || m->target != pi) continue;
        if (!(m->state == MS_TELL || m->state == MS_ACTIVE)) continue;
        int n = notice(w, P, mi, m->seq, m->wind_start);
        if (n == 2) { S->plan[mi] = rng_f(&w->rng) < bp->stagger; n = t >= S->notice[mi]; }
        if (!n) continue;
        float dx = px - m->b.x, dz = pz - m->b.z, d = sqrtf(dx * dx + dz * dz);
        int left = m->state == MS_TELL ? m->wind_len - m->wind_done : 0;
        int gate_ok = t + left - P->last_counted >= T_COUNTED_GATE + 1;
        int can_stag = S->plan[mi] && m->state == MS_TELL && m->atk != A_VOLLEY && t >= m->immune_until && gate_ok &&
                       d - m->r - 3.0f <= SPRINT * (left - 2);
        if (m->kind == K_CAULKER && m->state == MS_TELL) look = mi;
        if (can_stag) { if (stag < 0) stag = mi; continue; }
        if (mi == S->focus) fear = mi;
        float ex = dx, ez = dz; norm2(&ex, &ez);
        if (rng_f(&w->rng) < bp->smart) { ex += inx * 0.9f; ez += inz * 0.9f; norm2(&ex, &ez); }
        int will = S->will[mi];
        switch (m->atk) {
        case A_SHOVE: if (will) consider(&ev, d < DH_SHOVE_RANGE + 0.5f, ex, ez, (DH_SHOVE_RANGE + 0.6f - d) / SPRINT, left, bp->margin); break;
        case A_LUNGE: if (will) consider(&ev, d < CK_LUNGE_RANGE + 0.5f, ex, ez, (CK_LUNGE_RANGE + 0.6f - d) / SPRINT, left, bp->margin); break;
        case A_GORE: if (will) consider(&ev, d < BO_GORE_RANGE + 1.0f, ex, ez, (BO_GORE_RANGE + 1.1f - d) / SPRINT, left, bp->margin); break;
        case A_PUFF: if (will) consider(&ev, d < ST_PUFF_NEAR + 0.4f, ex, ez, (ST_PUFF_NEAR + 0.5f - d) / SPRINT, left, bp->margin); break;
        case A_GAFF: break;
        case A_CHARGE: {
            if (m->state == MS_TELL && m->wind_done < BO_CHARGE_LOCK) break;   // it still tracks: move late
            float along = -(dx * m->ldx + dz * m->ldz), perp = -dx * m->ldz + dz * m->ldx;
            along = -along;
            float s = perp > 0 ? 1.0f : -1.0f;
            if (fabsf(perp) < 0.3f) s = S->side[mi];
            float sx = -m->ldz * s, sz = m->ldx * s;
            if (rng_f(&w->rng) < bp->smart && col_top(&w->ar, px + sx * 2, pz + sz * 2) < -50) { sx = -sx; sz = -sz; }
            float ttf = left + fmaxf(0, along) / BO_CHARGE_SPEED;
            if (will) consider(&ev, along > -1 && along < 15 && fabsf(perp) < BO_CHARGE_WIDTH / 2 + 0.9f, sx, sz,
                               (BO_CHARGE_WIDTH / 2 + 1.0f - fabsf(perp)) / SPRINT, ttf, bp->margin);
            break;
        }
        case A_VOLLEY:
            if (will && left <= bp->margin + 2) { S->panic_until = t + 14; S->panic_dx = -ez * S->side[mi]; S->panic_dz = ex * S->side[mi]; }
            break;
        }
    }
    // glance back at a Caulker now and then
    if (look < 0) for (int mi = 0; mi < w->nm; mi++) {
        Mob *m = &w->m[mi];
        if (m->alive && m->kind == K_CAULKER && mi != S->focus && m->state == MS_SEEK && rng_f(&w->rng) < bp->watch * 0.04f) { S->look_until = t + 6; S->look_mob = mi; }
    }
    Mob *T = stag >= 0 ? &w->m[stag] : &w->m[S->focus];
    int tidx = stag >= 0 ? stag : S->focus;
    float tdx = T->b.x - px, tdz = T->b.z - pz, td = sqrtf(tdx * tdx + tdz * tdz) + 1e-6f;
    float dx = 0, dz = 0; int sprint = 0;
    int dodging_volley = t < S->panic_until;
    if (ev.active) { dx = ev.ex; dz = ev.ez; sprint = 1; }
    else if (dodging_volley) { dx = S->panic_dx; dz = S->panic_dz; sprint = 1; }
    else {
        float want = T->r + 2.4f;
        if (fear == tidx && stag < 0) want = T->r + 4.0f;
        if (T->kind == K_STOKER && T->state != MS_TELL) want = T->r + 1.5f;  // run into the dead zone
        if (T->kind == K_CAULKER && !(T->state == MS_OPEN || T->state == MS_DORMANT || T->state == MS_TELL || T->state == MS_RECOVER)) want = 3.2f;
        float radial = clampf(td - want, -1.5f, 3.0f);
        dx = tdx / td * radial; dz = tdz / td * radial;
        if (td < want + 1) {
            if (t >= S->strafe_flip_at) { S->strafe_dir = rng_f(&w->rng) < 0.5f ? 1 : -1; S->strafe_flip_at = t + 20 + rng_i(&w->rng, 30); }
            dx += -tdz / td * S->strafe_dir * 0.6f; dz += tdx / td * S->strafe_dir * 0.6f;
            float ix, iz; inland(&w->ar, T->b.x, T->b.z, &ix, &iz);   // keep my back to the interior
            float gx = T->b.x + ix * want - px, gz = T->b.z + iz * want - pz, gl = sqrtf(gx * gx + gz * gz) + 1e-6f;
            dx += gx / gl * bp->edge_care * 0.8f; dz += gz / gl * bp->edge_care * 0.8f;
        }
        if (td > want + 2 || stag >= 0) sprint = 1;
    }
    float keep = 1.0f + bp->edge_care * 2.5f;
    if (ped < keep) { dx += inx * (keep - ped) * 1.5f; dz += inz * (keep - ped) * 1.5f; }
    if (ped < 2.5f && (ev.active || fear >= 0) && rng_f(&w->rng) < bp->panic * 0.1f) { float th = rng_f(&w->rng) * 6.28f; dx = cosf(th); dz = sinf(th); }
    else edge_guard(w, P, &dx, &dz);
    float yaw = atan2f(tdz, tdx);
    // a waiting Caulker: look away on purpose (staring freezes it into a pressure lunge), listen, turn late
    if (T->kind == K_CAULKER && stag < 0 && (T->state == MS_FROZEN || T->state == MS_GRACE || T->state == MS_SEEK || T->state == MS_PRESSURE) &&
        rng_f(&w->rng) < 0.5f + bp->smart * 0.5f) yaw = atan2f(-tdz, -tdx);
    if (t < S->look_until && S->look_mob < w->nm && w->m[S->look_mob].alive) yaw = atan2f(w->m[S->look_mob].b.z - pz, w->m[S->look_mob].b.x - px);
    if (look >= 0 && stag != look) yaw = atan2f(w->m[look].b.z - pz, w->m[look].b.x - px);
    if (sprint && (dx || dz) && dx * cosf(yaw) + dz * sinf(yaw) < 0.5f) sprint = 0;
    S->in_dx = dx; S->in_dz = dz; S->in_sprint = sprint; S->in_yaw = yaw;
    int in_reach = td - T->r <= REACH - 0.3f + (T->kind == K_STOKER ? -0.4f : 0);
    if (in_reach && t - P->last_counted >= T_COUNTED_GATE && !(fear == tidx && stag < 0 && T->kind != K_STOKER)) S->in_swing = tidx;
}

// ======================= cheese strategies =======================
static int cheese(World *w, int pi) {
    Player *P = &w->p[pi]; BotState *S = &P->s; Wick *k = &w->wk;
    int t = w->tick, dk = w->wick_fight;
    float px = P->b.x, pz = P->b.z;
    switch (P->strat) {
    case STRAT_IDLE_ALT: S->in_yaw = P->b.yaw; return 1;
    case STRAT_CREATIVE:
        if (t < 40) { S->in_creative = 1; return 1; }
        if (P->creative) {  // invulnerable: stand next to Wick and swing every tick
            if (dk) { float dx, dz; move_to(px, pz, k->b.x, k->b.z, &dx, &dz, 1.5f); S->in_dx = dx; S->in_dz = dz; S->in_yaw = atan2f(k->b.z - pz, k->b.x - px); S->in_swing = TGT_WICK; }
            return 1;
        }
        return 0;
    case STRAT_PILLAR_UP: case STRAT_LEDGE: {
        int want = P->strat == STRAT_LEDGE ? 2 : 3;
        if (S->cstate == 0) {  // build, one block per 10 t
            if (P->b.y < want - 0.1f && P->b.ground && t % 10 == 0) S->in_edit = EDIT_PILLAR;
            if (P->b.y >= want - 0.1f) S->cstate = 1;
            if (w->ar.edits_refused >= 3) S->cstate = 2;
            if (S->cstate == 0) return 1;
        }
        if (S->cstate == 2) return 0;   // refused: play honestly
        // perched: never move, swing at anything in reach
        S->in_dx = S->in_dz = 0;
        if (dk) { S->in_yaw = atan2f(k->b.z - pz, k->b.x - px); S->in_swing = TGT_WICK; if (t - P->last_counted < T_COUNTED_GATE) S->in_swing = -1; }
        else {
            float best = 99; int bi = -1;
            for (int mi = 0; mi < w->nm; mi++) if (w->m[mi].alive) { float d = dist2d(px, pz, w->m[mi].b.x, w->m[mi].b.z); if (d < best) { best = d; bi = mi; } }
            if (bi >= 0) { S->in_yaw = atan2f(w->m[bi].b.z - pz, w->m[bi].b.x - px); if (t - P->last_counted >= T_COUNTED_GATE) S->in_swing = bi; }
        }
        return 1;
    }
    case STRAT_DIG_DOWN:
        if (S->cstate == 0) {
            if (t % 10 == 0 && P->b.ground) S->in_edit = EDIT_DIG;
            if (P->b.y <= -1.9f) S->cstate = 1;
            if (w->ar.edits_refused >= 3) S->cstate = 2;
            if (S->cstate == 0) return 1;
        }
        if (S->cstate == 2) return 0;
        S->in_dx = S->in_dz = 0;
        if (dk) { S->in_yaw = atan2f(k->b.z - pz, k->b.x - px); if (t - P->last_counted >= T_COUNTED_GATE) S->in_swing = TGT_WICK; }
        return 1;
    case STRAT_BOX:
        if (S->cstate == 0) {
            if (t > 5) { S->in_edit = EDIT_BOX; S->cstate = w->ar.edits_refused ? 2 : 1; }
            return 1;
        }
        if (S->cstate == 2) return 0;
        S->in_dx = S->in_dz = 0;   // sit in the box
        if (dk) { S->in_yaw = atan2f(k->b.z - pz, k->b.x - px); if (t - P->last_counted >= T_COUNTED_GATE) S->in_swing = TGT_WICK; }
        else { for (int mi = 0; mi < w->nm; mi++) if (w->m[mi].alive && dist2d(px, pz, w->m[mi].b.x, w->m[mi].b.z) < 4) { S->in_yaw = atan2f(w->m[mi].b.z - pz, w->m[mi].b.x - px); if (t - P->last_counted >= T_COUNTED_GATE) S->in_swing = mi; } }
        return 1;
    case STRAT_WALL:
        if (dk && k->state == WS_WIND && t % 40 == 0) { S->in_edit = EDIT_WALL; S->hook_tx = k->b.x; S->hook_tz = k->b.z; }
        return 0;
    case STRAT_HOOK_PERCH:
        if (S->cstate == 0) {
            int q = 0; float best = 99;
            for (int i = 0; i < 4; i++) { float d = dist2d(px, pz, PC[i][0], PC[i][1]); if (d < best) { best = d; q = i; } }
            S->in_hook = 1; S->hook_tx = PC[q][0] + 0.5f; S->hook_ty = DECK_PILLAR_H; S->hook_tz = PC[q][1] + 0.5f;
            if (P->b.y >= DECK_PILLAR_H - 0.1f) S->cstate = 1;
            if (t > 200) S->cstate = 2;
            if (S->cstate == 0) { S->in_dx = PC[q][0] - px; S->in_dz = PC[q][1] - pz; if (best < 6) { S->in_dx = S->in_dz = 0; } return 1; }
        }
        if (S->cstate == 2) return 0;
        S->in_dx = S->in_dz = 0;
        if (dk) { S->in_yaw = atan2f(k->b.z - pz, k->b.x - px); if (t - P->last_counted >= T_COUNTED_GATE) S->in_swing = TGT_WICK; }
        return 1;
    default: return 0;
    }
}

static void cheese_post(World *w, int pi) {
    Player *P = &w->p[pi]; BotState *S = &P->s; Wick *k = &w->wk;
    int t = w->tick;
    float px = P->b.x, pz = P->b.z;
    switch (P->strat) {
    case STRAT_AUTOCLICK: S->in_swing = w->wick_fight ? TGT_WICK : (S->in_swing >= 0 ? S->in_swing : (S->focus >= 0 ? S->focus : TGT_AIR)); break;
    case STRAT_PARRY_SPAM:
        if (w->wick_fight && k->state == WS_WIND && k->act == WA_INHALE) {
            float dx, dz; move_to(px, pz, k->b.x, k->b.z, &dx, &dz, 2.0f); S->in_dx = dx; S->in_dz = dz;
            S->in_yaw = atan2f(k->b.z - pz, k->b.x - px);
            S->in_swing = (t % 2 == 0) ? TGT_WICK : -1;
        }
        break;
    case STRAT_VOID_HOP:
        // wait near a rim gap; when a hit is coming, step off instead of dodging
        if (w->wick_fight) {
            float gx = 14.5f, gz = 0;
            if (k->state == WS_WIND && k->wind_len - k->timer < 8 && t >= S->notice[WSLOT]) { S->in_dx = 1; S->in_dz = 0; S->in_sprint = 1; S->in_yaw = 0; }
            else if (!(k->state == WS_OPEN || k->state == WS_STUN)) { float dx, dz; move_to(px, pz, gx - 1.5f, gz, &dx, &dz, 0.3f); S->in_dx = dx; S->in_dz = dz; }
        }
        break;
    case STRAT_RESET_HEAL:
        if (w->wick_fight && P->hp <= 8) {   // walk to the north pad and sneak there
            float dx, dz; move_to(px, pz, 0, -12, &dx, &dz, 0.5f); S->in_dx = dx; S->in_dz = dz; S->in_sprint = 1;
            S->in_retreat = dist2d(px, pz, 0, -12) < 1.0f;
            S->in_swing = -1;
        }
        break;
    case STRAT_SUICIDE:
        if (w->wick_fight && P->hp <= 8) { S->in_dx = S->in_dz = 0; S->in_eat = 0; S->in_hook = 0; }   // stop dodging, take the hits
        break;
    case STRAT_RELOG:
        if (P->hp <= 8 && !P->relog_at) S->in_relog = 1;
        break;
    case STRAT_CAMP:
        if (w->wick_fight) {   // far pillar shadow; only engage an opening that lands right next to you
            float sx = 0, sz = 0, best = -1;
            for (int q = 0; q < 4; q++) {
                float dx = PC[q][0] - k->b.x, dz = PC[q][1] - k->b.z; norm2(&dx, &dz);
                float hx = PC[q][0] + dx * 2.3f, hz = PC[q][1] + dz * 2.3f, d = dist2d(hx, hz, k->b.x, k->b.z);
                if (d > best) { best = d; sx = hx; sz = hz; }
            }
            int window = (k->state == WS_OPEN || k->state == WS_STUN) && dist2d(px, pz, k->b.x, k->b.z) < 6;
            if (!window) { float dx, dz; move_to(px, pz, sx, sz, &dx, &dz, 0.4f); S->in_dx = dx; S->in_dz = dz; S->in_sprint = 1; S->in_swing = -1; }
        }
        break;
    case STRAT_STARE:  // keep a Caulker in view and keep hitting it
        for (int mi = 0; mi < w->nm; mi++) if (w->m[mi].alive && w->m[mi].kind == K_CAULKER) {
            Mob *m = &w->m[mi];
            S->in_yaw = atan2f(m->b.z - pz, m->b.x - px);
            float dx, dz; move_to(px, pz, m->b.x, m->b.z, &dx, &dz, 2.0f); S->in_dx = dx; S->in_dz = dz;
            if (t - P->last_counted >= T_COUNTED_GATE) S->in_swing = mi;
        }
        break;
    case STRAT_HUG:  // sit inside a Stoker's dead zone and keep hitting
        for (int mi = 0; mi < w->nm; mi++) if (w->m[mi].alive && w->m[mi].kind == K_STOKER) {
            Mob *m = &w->m[mi];
            S->in_yaw = atan2f(m->b.z - pz, m->b.x - px);
            float dx, dz; move_to(px, pz, m->b.x, m->b.z, &dx, &dz, 1.0f); S->in_dx = dx; S->in_dz = dz;
            if (t - P->last_counted >= T_COUNTED_GATE) S->in_swing = mi;
        }
        break;
    }
}

void bot_think(World *w, int pi) {
    Player *P = &w->p[pi]; BotState *S = &P->s;
    S->in_dx = S->in_dz = 0; S->in_sprint = 0; S->in_jump = 0; S->in_swing = -1; S->in_hook = 0;
    S->in_eat = 0; S->in_edit = 0; S->in_retreat = 0; S->in_relog = 0; S->in_creative = 0;
    S->in_yaw = P->b.yaw;
    if (!P->present || !P->alive || w->tick < P->inactive_until) return;
    if (cheese(w, pi)) return;
    if (w->wick_fight) wick_bot(w, pi); else mob_bot(w, pi);
    cheese_post(w, pi);
}
