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
    if (skill == 0) {        // novice: 450 +- 150 ms, rarely strafes, can't time jumps, hugs and flails
        b->react = 9; b->react_jit = 3; b->miss = 0.30f; b->dodge = 0.45f; b->margin = 2; b->stagger = 0; b->parry = 0;
        b->early_swing = 0.8f; b->cover = 0.3f; b->scorch_in = 0.35f; b->updraft_in = 0; b->bell_bait = 0; b->hook_dodge = 0;
        b->skycatch = 0.2f; b->soup_hp = 6; b->greed = 0.3f; b->edge_care = 0.3f; b->panic = 0.6f; b->watch = 0.1f; b->smart = 0.2f;
        b->hug_aware = 0; b->jump = 0.15f; b->strafe = 0.25f; b->punish = 0.3f; b->armor_swing = 0.8f;
    } else if (skill == 1) { // intermediate: 350 +- 75 ms, strafes most volleys, knows some counters
        b->react = 6.5f; b->react_jit = 1.2f; b->miss = 0.10f; b->dodge = 0.88f; b->margin = 3; b->stagger = 0.3f; b->parry = 0.5f;
        b->early_swing = 0.3f; b->cover = 0.7f; b->scorch_in = 0.75f; b->updraft_in = 0.2f; b->bell_bait = 0.4f; b->hook_dodge = 0.2f;
        b->skycatch = 0.6f; b->soup_hp = 9; b->greed = 0.85f; b->edge_care = 0.75f; b->panic = 0.05f; b->watch = 0.4f; b->smart = 0.8f;
        b->hug_aware = 0.75f; b->jump = 0.75f; b->strafe = 0.85f; b->punish = 0.8f; b->armor_swing = 0.2f;
    } else {                 // expert: 250 +- 30 ms (4-6 t), strafes and jukes, times jumps, never hugs, punishes
        b->react = 5; b->react_jit = 0.6f; b->miss = 0.05f; b->dodge = 0.97f; b->margin = 3; b->stagger = 0.8f; b->parry = 0.85f;
        b->early_swing = 0.05f; b->cover = 0.95f; b->scorch_in = 0.97f; b->updraft_in = 0.7f; b->bell_bait = 0.8f; b->hook_dodge = 0.3f;
        b->skycatch = 0.9f; b->soup_hp = 10; b->greed = 0.95f; b->edge_care = 0.9f; b->panic = 0; b->watch = 0.8f; b->smart = 0.97f;
        b->hug_aware = 0.97f; b->jump = 0.92f; b->strafe = 0.97f; b->punish = 0.97f; b->armor_swing = 0.05f;
    }
}

typedef struct { int active; float ex, ez, ttf; } Evade;
static void consider(Evade *e, int inzone, float ex, float ez, float need, float ttf, float margin) {
    if (!inzone || ttf > need + margin) return;
    if (!e->active || ttf < e->ttf) { e->active = 1; e->ex = ex; e->ez = ez; e->ttf = ttf; }
}

static float reach_to_wick(const Player *P, const Wick *k) {
    float dx = k->b.x - P->b.x, dz = k->b.z - P->b.z, d = sqrtf(dx * dx + dz * dz);
    float hd = fmaxf(0, d - WK_R), e = P->b.y + 1.62f, yy = clampf(e, k->b.y, k->b.y + WK_H), vy = yy - e;
    return sqrtf(hd * hd + vy * vy);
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

// ======================= Wick fight (v3 kit) =======================
// A human-like player: sees a tell after its reaction delay, then answers with the move's counter.
// Default stance: stand at sword reach (about 3.3 from Wick, outside the hug radius), hit when the gate allows,
// strafe when wind charges fly, step out of telegraphed zones, punish stuns.
static int nearest_charge(World *w, int pi, float *cx, float *cz, float *cvx, float *cvz, float *cd) {
    Player *P = &w->p[pi]; int best = -1; float bd = 1e9;
    for (int s = 0; s < MAXPROJ; s++) {
        Proj *pr = &w->pr[s];
        if (!pr->alive || pr->kind != 1) continue;
        float dx = P->b.x - pr->x, dz = P->b.z - pr->z, d = sqrtf(dx * dx + dz * dz);
        float closing = (dx * pr->vx + dz * pr->vz) / (d + 1e-6f);
        if (closing < 0.05f && d > 1.5f) continue;       // flying away from me
        if (pr->target != pi && d > 4) continue;
        if (w->tick - pr->born < (int)P->bp.react) continue;   // not seen yet
        if (d < bd) { bd = d; best = s; *cx = pr->x; *cz = pr->z; *cvx = pr->vx; *cvz = pr->vz; }
    }
    *cd = bd;
    return best;
}

// which way to sidestep a lane (lx,lz): decided once per attack, toward the middle when that is clear
static float pick_side(World *w, Player *P, float lx, float lz) {
    BotState *S = &P->s;
    if (S->side_seq != w->wk.seq) {
        float px = P->b.x, pz = P->b.z;
        float dot = -lz * -px + lx * -pz;
        int s = S->side[WSLOT] ? S->side[WSLOT] : 1;
        if (fabsf(dot) > 1.0f && rng_f(&w->rng) < P->bp.smart) s = dot > 0 ? 1 : -1;
        float r = sqrtf(px * px + pz * pz);
        if (r > 9 && ((-lz * s) * px + (lx * s) * pz) > 0) s = -s;   // never sidestep toward the rim
        S->side_seq = w->wk.seq; S->side_val = s;
    }
    return (float)S->side_val;
}

static void wick_bot(World *w, int pi) {
    Player *P = &w->p[pi]; BotParams *bp = &P->bp; BotState *S = &P->s; Wick *k = &w->wk;
    int t = w->tick;
    float px = P->b.x, pz = P->b.z, wx = k->b.x, wz = k->b.z;
    float dW = dist2d(px, pz, wx, wz);
    float ux = px - wx, uz = pz - wz; if (fabsf(ux) + fabsf(uz) < 1e-3f) ux = 1; norm2(&ux, &uz);   // Wick -> me
    float pr_ = sqrtf(px * px + pz * pz);
    Evade ev = {0};
    int goal_set = 0; float gx = 0, gz = 0; int sprint = 0, swing = 0, jump = 0, hook = 0; float hx = 0, hz = 0;
    int armored = wick_armored(k);
    int strafing = 0;
    Rng *r = &w->rng;
    if (k->state == WS_WIND || k->state == WS_RESOLVE || (k->act == WA_SKYFALL && k->ring_r > 0)) {
        int n = notice(w, P, WSLOT, k->seq, k->wind_start);
        if (n == 2) {
            int plan = 0;
            switch (k->act) {
            case WA_GUST: plan = rng_f(r) < bp->strafe; break;
            case WA_RING: plan = rng_f(r) < bp->smart; break;                  // 1 = take the inside exit when it is closer
            case WA_RAM: plan = rng_f(r) < bp->bell_bait; break;
            case WA_SKYFALL: plan = rng_f(r) < bp->jump; break;
            case WA_PINWHEEL: plan = rng_f(r) < bp->smart ? 1 : (rng_f(r) < bp->jump ? 2 : 0); break;   // 1 gap, 2 jump, 0 back out
            case WA_UNDERTOW: plan = rng_f(r) < bp->smart; break;
            default: plan = 1;
            }
            S->plan[WSLOT] = (uint8_t)plan;
            S->jump_at = -1;
            n = t >= S->notice[WSLOT];
        }
        int left = k->state == WS_WIND ? k->wind_len - k->timer : 0;
        int plan = S->plan[WSLOT], will = S->will[WSLOT];
        if (n && will) switch (k->act) {
        case WA_GUST:
            if (plan) {
                strafing = 1;
                if (S->side[WSLOT]) {   // pick the burst's strafe direction once: inland near the rim
                    S->strafe_dir = S->side[WSLOT];
                    if (pr_ > 7 && ((-uz * S->strafe_dir) * px + (ux * S->strafe_dir) * pz) > 0 && rng_f(r) < bp->edge_care) S->strafe_dir = -S->strafe_dir;
                    S->side[WSLOT] = 0;
                }
            }
            break;
        case WA_SHOVE: {
            if (k->state != WS_WIND) break;
            consider(&ev, dW < WK_SHOVE_R + 0.6f, ux, uz, (WK_SHOVE_R + 0.7f - dW) / SPRINT, (float)left, bp->margin);
            break;
        }
        case WA_LINE: {
            if (k->state != WS_WIND) break;
            for (int l = 0; l < k->nl; l++) {
                float rx = px - k->lx[l], rz = pz - k->lz[l];
                float along = rx * k->ldx[l] + rz * k->ldz[l], perp = -rx * k->ldz[l] + rz * k->ldx[l];
                if (fabsf(along) > WK_LINE_LEN / 2 + 0.6f || fabsf(perp) > WK_LINE_HALF + 0.7f) continue;
                float s = perp > 0 ? 1.0f : -1.0f;
                if (fabsf(perp) < 0.3f) s = pick_side(w, P, k->ldx[l], k->ldz[l]);
                consider(&ev, 1, -k->ldz[l] * s, k->ldx[l] * s, (WK_LINE_HALF + 0.8f - fabsf(perp)) / SPRINT, (float)left, bp->margin);
            }
            break;
        }
        case WA_RING: {
            if (k->state != WS_WIND) break;
            // pick an exit once (inside if it is near and the hug meter allows), then hold it until the ring fires
            if (S->side_seq != k->seq) { S->side_seq = k->seq; S->side_val = plan && dW < 4.6f && P->hug < CFG.k.hug_t / 2 ? 1 : 2; }
            if (dW > WK_RING_OUT + 1.0f) break;
            float hold = S->side_val == 1 ? 2.2f : 7.2f;
            if (fabsf(dW - hold) > 0.4f) { gx = wx + ux * hold; gz = wz + uz * hold; goal_set = 1; sprint = 1; S->out_until = 0; }
            else { gx = px; gz = pz; goal_set = 1; }
            if (dW > WK_RING_IN - 0.4f && dW < WK_RING_OUT + 0.4f && left <= (S->side_val == 1 ? dW - 2.0f : 7.2f - dW) / SPRINT + bp->margin)
                consider(&ev, 1, S->side_val == 1 ? -ux : ux, S->side_val == 1 ? -uz : uz, 1, 0, 0);
            if (S->side_val == 1 && dW < 2.7f && dW > 1.6f) swing = 1;   // inside the ring: free hits
            break;
        }
        case WA_RAM: {
            if (k->state == WS_WIND && left <= S->rt[WSLOT] / 2 + (int)lrintf(2 * bp->smart) && k->target == pi) {
                // anticipate the lock at the end of the tell: start the sidestep a moment early
                float s = pick_side(w, P, k->dirx, k->dirz);
                consider(&ev, 1, -k->dirz * s, k->dirx * s, 99, 0, 0);
                break;
            }
            if (k->state == WS_WIND) {
                if (plan && k->target == pi) {   // stand in front of an unused pillar: the ram rings its bell
                    float best = 1e9; float bx = 0, bz = 0; int ok = 0;
                    for (int q = 0; q < 4; q++) {
                        if (w->ar.bell_used >> q & 1) continue;
                        float vx = PC[q][0] - wx, vz = PC[q][1] - wz, L = sqrtf(vx * vx + vz * vz);
                        if (L > WK_RAM_LEN + 0.5f || L < 4) continue;
                        float sx = PC[q][0] - vx / L * 2.4f, sz = PC[q][1] - vz / L * 2.4f;
                        float d = dist2d(px, pz, sx, sz);
                        if (d < best && d < SPRINT * left + 1.0f) { best = d; bx = sx; bz = sz; ok = 1; }
                    }
                    if (ok) { gx = bx; gz = bz; goal_set = 1; sprint = 1; }
                }
                break;
            }
            // locked: sidestep out of the lane
            float rx = px - wx, rz = pz - wz;
            float along = rx * k->dirx + rz * k->dirz, perp = -rx * k->dirz + rz * k->dirx;
            if (along < -1 || along > WK_RAM_LEN + 2) break;
            float s = perp > 0 ? 1.0f : -1.0f;
            if (fabsf(perp) < 0.5f || S->side_seq == k->seq) s = pick_side(w, P, k->dirx, k->dirz);
            consider(&ev, fabsf(perp) < WK_RAM_HALF + 0.6f, -k->dirz * s, k->dirx * s, 99, 0, 0);   // locked: get out now
            break;
        }
        case WA_UNDERTOW: {
            if (k->state == WS_WIND) {
                int los = ray_clear(&w->ar, wx, k->b.y + 1.2f, wz, px, P->b.y + 1.0f, pz);
                float need = WK_SHOVE_R + WK_UND_PULL + 1.0f;   // end the pull outside the chain Shove
                if (los && dW < need + 0.5f && dW < WK_UND_R + 0.5f) { gx = px + ux * 4; gz = pz + uz * 4; goal_set = 1; sprint = 1; S->out_until = t + 18; }
            } else if (dW < WK_SHOVE_R + 1.5f) { gx = px + ux * 4; gz = pz + uz * 4; goal_set = 1; sprint = 1; S->out_until = t + 12; }
            break;
        }
        case WA_SKYFALL: {
            // the ring starts at Wick's landing spot and grows; jump so the feet are high when it passes
            int passed = k->state != WS_WIND && (k->ring_r <= 0 || k->ring_r > dW + 0.4f);
            if (passed || dW > WK_SKY_R + 0.4f) break;
            if (!plan) {   // can't time the jump: get out past r 6, and don't walk back in through the ring
                if (k->state == WS_WIND) consider(&ev, 1, ux, uz, (WK_SKY_R + 0.8f - dW) / SPRINT, (float)left + 2, bp->margin);
                else { gx = px + ux * 2; gz = pz + uz * 2; goal_set = 1; }
                break;
            }
            // hold still and jump so the feet are high when the ring arrives
            float grow = wick_sky_grow(w);
            float ta = (k->state == WS_WIND ? left + (dW - 0.3f) / grow : (dW - 0.3f - k->ring_r) / grow) - 1;   // ticks until it reaches me
            if (S->jump_at < 0) S->jump_at = 6 + (int)lrintf(rng_n(r) * (1.5f - bp->jump) * 2.0f);   // feet are high 3..10 t after the press
            if (ta <= S->jump_at && P->b.ground && S->jump_at < 100) { jump = 1; S->jump_at = 1000; }
            gx = px; gz = pz; goal_set = 1;
            break;
        }
        case WA_PINWHEEL: {
            int beat = wick_pin_beat(w);
            if (plan == 0) {   // back out past the arm tips
                if (dW < WK_PIN_R1 + 0.8f && dW > 0.8f) { gx = px + ux * 3; gz = pz + uz * 3; goal_set = 1; sprint = 1; }
                break;
            }
            if (plan == 1) {   // stand in a gap: the arms strike on the same four lines every beat
                float arm = k->pin_a;
                if (k->state == WS_RESOLVE) arm -= (k->timer % beat) * 1.5708f / beat;   // the strike lines
                float phi = atan2f(pz - wz, px - wx);
                float rel = fmodf(fmodf(phi - arm, 1.5708f) + 1.5708f, 1.5708f);
                float tgt = phi + (0.7854f - rel);   // nearest gap centre
                float rr = clampf(dW, 2.6f, 3.6f);
                gx = wx + cosf(tgt) * rr; gz = wz + sinf(tgt) * rr; goal_set = 1;
                sprint = fabsf(0.7854f - rel) * dW > 0.6f;
                break;
            }
            // plan 2: jump so the feet are above the arms at each strike
            int to_strike = k->state == WS_WIND ? left + beat : (beat - (k->timer + 1) % beat) % beat;
            int want = 4 + (int)lrintf(rng_n(r) * (1.0f - bp->jump) * 1.2f);
            if (to_strike == want && P->b.ground && dW < WK_PIN_R1 + 0.6f) jump = 1;
            break;
        }
        }
    }
    // wind charges in flight: keep strafing across their path (don't reverse: they lag behind you)
    float cx, cz, cvx, cvz, cd;
    int ci = nearest_charge(w, pi, &cx, &cz, &cvx, &cvz, &cd);
    int mine = 0;
    for (int s = 0; s < MAXPROJ; s++) if (w->pr[s].alive && w->pr[s].kind == 1 && w->pr[s].target == pi) mine = 1;
    if ((ci >= 0 || mine) && k->act == WA_GUST && S->seen_seq[WSLOT] == k->seq && S->plan[WSLOT] && S->will[WSLOT]) strafing = 1;
    if (ci >= 0 && !strafing && cd < 8 && rng_f(r) < bp->strafe * 0.1f) strafing = 1;   // late reaction to a stray charge
    if (strafing && !ev.active) {
        if (!S->strafe_dir) S->strafe_dir = 1;
        float ax = ux, az = uz;                      // circle Wick: across the line the charges fly along
        float sx = -az * S->strafe_dir, sz = ax * S->strafe_dir;
        if (pr_ > 12.5f && (sx * px + sz * pz) > 0) { S->strafe_dir = -S->strafe_dir; sx = -sx; sz = -sz; }   // never into the void
        if (pr_ > 7.5f) {   // bend the strafe inward near the rim (a knockback there is a void fall)
            float kin = clampf((pr_ - 7.5f) / 4, 0, 1) * bp->edge_care;
            sx -= px / pr_ * kin; sz -= pz / pr_ * kin; norm2(&sx, &sz);
        }
        float radial = dW < 3.0f ? -0.4f : 0;        // don't close in while charges fly (shorter flight = harder to dodge)
        gx = px + (sx - ux * radial) * 3; gz = pz + (sz - uz * radial) * 3; goal_set = 1; sprint = 1;
    }
    // stuns and the Pinwheel opening: go and hit
    int bonus = k->bonus && k->state != WS_TRANSITION;
    if (!goal_set && !ev.active && bonus && rng_f(r) < bp->punish) {
        if (k->timer <= 5 && rng_f(r) < bp->hug_aware) { gx = wx + ux * 3.8f; gz = wz + uz * 3.8f; }   // the stun is ending: step back to reach
        else { gx = wx + ux * 1.8f; gz = wz + uz * 1.8f; }
        goal_set = 1; sprint = dW > 3;
    }
    // hug discipline: a player who knows the Shove rule backs out before the meter fills
    int hug_t = CFG.k.hug_t; if (k->phase >= 3) hug_t = hug_t * 7 / 10;
    if (P->hug >= hug_t - 8 && rng_f(r) < bp->hug_aware) S->out_until = t + 14;
    if (k->state == WS_WIND && k->act == WA_SHOVE) { /* handled above */ }
    if (!goal_set && !ev.active && t < S->out_until) { gx = wx + ux * 4.6f; gz = wz + uz * 4.6f; goal_set = 1; }
    // soup when safe
    if (P->hp <= bp->soup_hp && !ev.active && ci < 0 && (k->state == WS_IDLE || k->state == WS_RECOVER || k->state == WS_STUN) && P->soup_credits > 0) S->in_eat = 1;
    // default stance: circle Wick at sword reach, off the rim (a moving target beats Pressure Line and Gust)
    if (!goal_set) {
        float pref = 3.35f + (1 - bp->greed) * 3.5f;   // outside the Shove (2.8) and the hug meter (3.0), one step from the Ring inside exit (2.7)
        if (!S->strafe_dir) S->strafe_dir = 1;
        // stand on the inner side of Wick: knockback then pushes toward the middle, not the void
        float vx = ux, vz = uz, wr = sqrtf(wx * wx + wz * wz);
        if (wr > 0.5f) {
            float k2 = clampf((wr - 5) / 4, 0, 1) * bp->edge_care;   // Wick near the rim: get between it and the middle
            vx = ux * (1 - k2) - wx / wr * k2; vz = uz * (1 - k2) - wz / wr * k2;
            if (fabsf(vx) + fabsf(vz) < 0.05f) { vx = ux; vz = uz; }
            norm2(&vx, &vz);
        }
        if (t >= S->strafe_flip_at) { if (rng_f(r) < 0.5f) S->strafe_dir = -S->strafe_dir; S->strafe_flip_at = t + 30 + rng_i(r, 50); }
        if (pr_ > 10 && ((-uz * S->strafe_dir) * px + (ux * S->strafe_dir) * pz) > 0) S->strafe_dir = -S->strafe_dir;
        float circ = 1.6f * fminf(1, bp->strafe * 1.5f);
        gx = wx + vx * pref - uz * S->strafe_dir * circ; gz = wz + vz * pref + ux * S->strafe_dir * circ;

        sprint = dW > pref + 2;
    }
    { float rr = sqrtf(gx * gx + gz * gz), rmax = 13.5f - bp->edge_care * 3.5f; if (rr > rmax) { gx *= rmax / rr; gz *= rmax / rr; } }
    float dx, dz;
    if (ev.active) { dx = ev.ex; dz = ev.ez; sprint = 1;
        if (P->strat == STRAT_HOOK_DODGE || rng_f(r) < bp->hook_dodge * 0.3f) { hook = 1; hx = px + dx * 7; hz = pz + dz * 7; }
    } else move_to(px, pz, gx, gz, &dx, &dz, 0.4f);
    // never walk off the rim (novices sometimes panic)
    float nr = sqrtf((px + dx) * (px + dx) + (pz + dz) * (pz + dz));
    if (nr > 14.0f && rng_f(r) >= bp->panic * 0.1f) { float ox = px / (nr + 1e-6f), oz = pz / (nr + 1e-6f), dot = dx * ox + dz * oz; if (dot > 0) { dx -= dot * ox; dz -= dot * oz; } }
    // swing whenever in reach (experts don't swing into armor)
    float reach = reach_to_wick(P, k);
    // swing on the tick the counted-hit gate opens (one tick of facing Wick), sprint the other 11
    int gate = t - P->last_counted >= T_COUNTED_GATE;
    if (gate && reach <= REACH - 0.1f && (!armored || rng_f(r) < bp->armor_swing) && k->state != WS_TRANSITION) swing = 1;
    if (ev.active && ev.ttf < 3 && rng_f(r) > bp->greed) swing = 0;   // greedy players click anyway: a swing costs one tick of facing
    float yaw = atan2f(wz - pz, wx - px);
    if (sprint && (dx || dz)) {
        float c = dx * cosf(yaw) + dz * sinf(yaw);
        if (c < 0.5f) {
            if (swing && rng_f(r) < bp->smart) swing = 0;   // keep the sprint; the click below still lands if Wick is in front
            if (!swing) yaw = atan2f(dz, dx); else sprint = 0;
        }
    }
    S->in_dx = dx; S->in_dz = dz; S->in_sprint = sprint; S->in_yaw = yaw; S->in_jump = jump;
    if (swing && t - P->last_counted >= T_COUNTED_GATE) S->in_swing = TGT_WICK;
    // players click whenever the gate is open, even without turning to Wick: it lands if Wick happens to be in front
    else if (t - P->last_counted >= T_COUNTED_GATE && (!armored || rng_f(r) < bp->armor_swing) && rng_f(r) < bp->greed) S->in_swing = TGT_WICK;
    if (hook) { S->in_hook = 1; S->hook_tx = hx; S->hook_ty = 0; S->hook_tz = hz; }
    if (bp->hug_aware == 0 && dW < 3.5f && rng_f(r) < 0.15f && S->in_swing == -1) S->in_swing = TGT_WICK;   // novices flail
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
    case STRAT_TEST_STRAFE: {   // gust test: sprint perpendicular to Wick (bp->strafe = juke distance, 0 none; dodge<0: stand)
        if (P->bp.dodge < 0) return 1;
        float ux = px - k->b.x, uz = pz - k->b.z; norm2(&ux, &uz);
        if (!S->strafe_dir) S->strafe_dir = 1;
        float cx, cz, cvx, cvz, cd;
        if (P->bp.strafe > 0 && nearest_charge(w, pi, &cx, &cz, &cvx, &cvz, &cd) >= 0 && cd < P->bp.strafe && t - S->panic_until > 8) { S->strafe_dir = -S->strafe_dir; S->panic_until = t; }
        S->in_dx = -uz * S->strafe_dir; S->in_dz = ux * S->strafe_dir; S->in_sprint = 1; S->in_yaw = atan2f(S->in_dz, S->in_dx);
        return 1;
    }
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
    case STRAT_PARRY_SPAM:   // v3: swing through the armor of Keel Ram / Skyfall
        if (w->wick_fight && wick_armored(k)) {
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
            else if (!k->bonus) { float dx, dz; move_to(px, pz, gx - 1.5f, gz, &dx, &dz, 0.3f); S->in_dx = dx; S->in_dz = dz; }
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
            int window = k->bonus && dist2d(px, pz, k->b.x, k->b.z) < 6;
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
