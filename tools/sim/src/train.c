// BareSkies v2 trainer / evaluator (host only).
//
//   bs init        <scorer|mlp> <wick|mobs> <out.pol>
//   bs train-wick  <gens> <wick.pol> [resume]       ES on the 40 scorer + 8 glide weights, checkpoint every 10 gens
//   bs train-mobs  <gens> <mobs.pol> [resume]       ES on the four mob scorers
//   bs eval-wick   <wick.pol> [n]                   quick table (uses BS_CFG knobs)
//   bs tune        <wick.pol>                       search the allowed knobs toward the targets
//   bs report      <wick.pol> <mobs.pol> [n]        markdown tables on held-out seeds
//   bs cheese      <wick.pol> <mobs.pol> [n]        exploit suite, pass/fail table
//   bs export      <wick.pol> <mobs.pol> <out.h>
//   bs replay      <wick.pol|mobs.pol> <wick|group> <seed> <skill>
//
// Knobs and rules can be overridden: BS_CFG="wk_hp_base=900,wk_opening=30,soup_credits=6,edit_lock=0".
// Training seeds are < 1,000,000; held-out evaluation seeds start at 1,000,000.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include "sim.h"

#define HELDOUT 1000000ULL
static const float PC_[4][2] = {{-7, -7}, {7, -7}, {-7, 7}, {7, 7}};
float clampf_(float v);
static int NTHREADS = 12;

// ---------------- policies ----------------
static int mob_nw(const Policy *p) { return ai_weight_count(p->type, MA_N, p->nh); }
static int wick_nw(const Policy *p) { return p->type == AI_MLP ? ai_weight_count(AI_MLP, 1, p->nh) + 8 : WK_NW; }

// docs starting weights (A_final §8.4, Dive f3 = -2 per judge_opus 4.C)
static const int8_t WICK_DOC[5][8] = {
    {6, 9, 3, -8, 2, -2, 0, 1},   // Gale
    {-5, 0, 2, 6, 2, 0, -8, 4},   // Updraft
    {4, -2, -3, -2, 2, 3, -6, 2}, // Dive
    {7, 2, 4, 5, 2, -3, 0, 5},    // Scorch
    {3, 5, 5, -7, 2, -4, 0, 6},   // Inhale
};

static void wick_init(Policy *p, int type, Rng *r) {
    memset(p, 0, sizeof *p);
    p->type = type;
    if (type == AI_SCORER) { for (int a = 0; a < 5; a++) for (int f = 0; f < 8; f++) p->w[a * 8 + f] = WICK_DOC[a][f]; return; }
    p->nh = 16;
    int n = ai_weight_count(AI_MLP, 1, 16);
    for (int i = 0; i < n; i++) p->w[i] = (int8_t)lrintf(rng_n(r) * 16);
}

static void mob_init(Policy *p, int type, int kind, Rng *r) {
    memset(p, 0, sizeof *p);
    p->type = type; p->nh = type == AI_MLP ? 16 : 0;
    if (type == AI_MLP) { int n = mob_nw(p); for (int i = 0; i < n; i++) p->w[i] = (int8_t)lrintf(rng_n(r) * 16); return; }
    int8_t *W = p->w;
#define SW(a, i, v) W[(a) * AI_NF + (i)] = (v)
    SW(MA_ATTACK, 0, 100); SW(MA_ATTACK_LEAD, 0, 110);
    switch (kind) {   // the docs' default goals
    case K_DECKHAND: SW(MA_INLAND, 0, 40); break;
    case K_CAULKER: SW(MA_BEHIND, 0, 40); break;
    default: SW(MA_APPROACH, 0, 40); break;
    }
#undef SW
}

static void pol_write(FILE *f, const Policy *p, int nw) {
    fprintf(f, "%d %d %d\n", p->type, p->nh, nw);
    for (int i = 0; i < nw; i++) fprintf(f, "%d%c", p->w[i], (i % 16 == 15 || i == nw - 1) ? '\n' : ' ');
}
static int pol_read(FILE *f, Policy *p) {
    int nw, v;
    memset(p, 0, sizeof *p);
    if (fscanf(f, "%d %d %d", &p->type, &p->nh, &nw) != 3) return 0;
    for (int i = 0; i < nw; i++) { if (fscanf(f, "%d", &v) != 1) return 0; p->w[i] = (int8_t)v; }
    return 1;
}
static void load_wick(const char *fn, Policy *p) {
    FILE *f = fopen(fn, "r");
    if (!f || !pol_read(f, p)) { fprintf(stderr, "cannot read %s\n", fn); exit(1); }
    fclose(f);
}
static void save_wick(const char *fn, const Policy *p) { FILE *f = fopen(fn, "w"); pol_write(f, p, wick_nw(p)); fclose(f); }
static void load_mobs(const char *fn, Policy *p) {
    FILE *f = fopen(fn, "r");
    if (!f) { fprintf(stderr, "cannot read %s\n", fn); exit(1); }
    for (int k = 0; k < K_NKIND; k++) if (!pol_read(f, &p[k])) { fprintf(stderr, "bad %s\n", fn); exit(1); }
    fclose(f);
}
static void save_mobs(const char *fn, const Policy *p) { FILE *f = fopen(fn, "w"); for (int k = 0; k < K_NKIND; k++) pol_write(f, &p[k], mob_nw(&p[k])); fclose(f); }

// ---------------- parallel jobs ----------------
typedef struct {
    int wick;
    uint64_t seed;
    int np; BotParams bp[MAXP]; int strat[MAXP];
    const Policy *wpol;
    Policy *mpol[K_NKIND];
    int kinds[3], nk;
    Result res;
    float dmg_by[NSRC], dealt;
    int edits_refused, edits_tried, parries, staggers, bell, upd, parry_stuns, overrides;
    int wick_uses[WA_N];
    int path_void;
} Job;

static Job *g_jobs; static int g_njobs; static volatile long g_next;

static void run_job(Job *j) {
    World *w = malloc(sizeof(World));
    if (j->wick) world_wick(w, j->seed, j->np, j->bp, j->strat, j->wpol);
    else world_mobs(w, j->seed, j->kinds, j->nk, j->bp, j->strat[0], j->mpol);
    world_run(w);
    j->res = w->res;
    memset(j->dmg_by, 0, sizeof j->dmg_by); j->dealt = 0; j->parries = 0;
    for (int i = 0; i < w->np; i++) {
        for (int k = 0; k < NSRC; k++) j->dmg_by[k] += w->p[i].dmg_from[k];
        j->dealt += w->p[i].dealt; j->parries += w->p[i].parries;
    }
    j->edits_refused = w->ar.edits_refused; j->edits_tried = w->ar.edits_tried;
    j->bell = w->wk.stuns_bell; j->upd = w->wk.stuns_upd; j->parry_stuns = w->wk.stuns_parry; j->overrides = w->wk.overrides;
    memcpy(j->wick_uses, w->wk.uses, sizeof j->wick_uses);
    free(w);
}
static void *worker(void *arg) {
    (void)arg;
    for (;;) {
        long i = __atomic_fetch_add(&g_next, 1, __ATOMIC_RELAXED);
        if (i >= g_njobs) break;
        run_job(&g_jobs[i]);
    }
    return 0;
}
static void run_jobs(Job *jobs, int n) {
    g_jobs = jobs; g_njobs = n; g_next = 0;
    pthread_t th[64];
    int nt = NTHREADS < n ? NTHREADS : n;
    for (int i = 0; i < nt; i++) pthread_create(&th[i], 0, worker, 0);
    for (int i = 0; i < nt; i++) pthread_join(th[i], 0);
}

static const int MIXES[4][3] = {{K_DECKHAND, K_STOKER, K_CAULKER}, {K_DECKHAND, K_STOKER, K_BOLTER},
                                {K_DECKHAND, K_CAULKER, K_BOLTER}, {K_STOKER, K_CAULKER, K_BOLTER}};

static void job_wick(Job *j, uint64_t seed, int np, int skill, const Policy *wp) {
    memset(j, 0, sizeof *j);
    j->wick = 1; j->seed = seed; j->np = np; j->wpol = wp;
    for (int i = 0; i < np; i++) { bot_preset(&j->bp[i], skill); j->strat[i] = STRAT_HONEST; }
}
static void job_mobs(Job *j, uint64_t seed, int skill, Policy *mp, int nk, const int *kinds) {
    memset(j, 0, sizeof *j);
    j->seed = seed; j->np = 1; bot_preset(&j->bp[0], skill);
    for (int k = 0; k < K_NKIND; k++) j->mpol[k] = &mp[k];
    j->nk = nk; memcpy(j->kinds, kinds, sizeof(int) * nk);
}

// ---------------- stats ----------------
typedef struct {
    int n; float win, mins, hp, timeout, edge_share, falls, staggers, parries, bell, upd, parry_stuns;
    float killed_mobs, despawned, first_win, att_win, att_mins, dmg;
    int uses[A_NATK]; float dmg_by[NSRC];
} Stats;

static void stats_of(Job *jobs, int n, Stats *s) {
    memset(s, 0, sizeof *s);
    s->n = n;
    int nw = 0, deaths = 0, edge = 0, naw = 0;
    for (int f = 0; f < n; f++) {
        Job *j = &jobs[f]; Result *r = &j->res;
        int win = j->wick ? r->first_win : r->winner != 0;
        if (win) {
            s->win++;
            if (j->wick) { nw++; s->mins += r->first_ticks / (60.0f * TPS); s->hp += r->first_end_hp; }
        } else deaths++;
        if (j->wick && r->winner == 1) { s->att_win++; naw++; s->att_mins += r->total_ticks / (60.0f * TPS); }
        if (r->winner == 2) s->timeout++;
        edge += r->edge_kill;
        s->falls += r->void_events; s->staggers += r->staggers; s->parries += j->parries;
        s->bell += j->bell; s->upd += j->upd; s->parry_stuns += j->parry_stuns;
        s->killed_mobs += r->mobs_killed; s->despawned += r->mobs_despawned;
        for (int a = 0; a < A_NATK; a++) s->uses[a] += r->uses[a];
        for (int k = 0; k < NSRC; k++) { s->dmg_by[k] += j->dmg_by[k]; s->dmg += j->dmg_by[k] / j->np; }
    }
    s->dmg /= n;
    s->mins = nw ? s->mins / nw : 0; s->hp = nw ? s->hp / nw : 0;
    s->att_mins = naw ? s->att_mins / naw : 0; s->att_win /= n;
    s->win /= n; s->timeout /= n; s->falls /= n; s->staggers /= n; s->parries /= n;
    s->bell /= n; s->upd /= n; s->parry_stuns /= n; s->killed_mobs /= n; s->despawned /= n;
    s->edge_share = deaths ? (float)edge / deaths : 0;
}

static void eval_wick(const Policy *wp, int skill, int np, int n, uint64_t seed0, Stats *s) {
    Job *jobs = calloc(n, sizeof(Job));
    for (int f = 0; f < n; f++) job_wick(&jobs[f], seed0 + f, np, skill, wp);
    run_jobs(jobs, n);
    stats_of(jobs, n, s);
    free(jobs);
}

// ---------------- ES ----------------
typedef struct { float *m, *v; int n, t; } Adam;
static void adam_init(Adam *a, int n) { a->n = n; a->t = 0; a->m = calloc(n, 4); a->v = calloc(n, 4); }
static void adam_step(Adam *a, float *th, const float *g, float lr) {
    a->t++;
    for (int i = 0; i < a->n; i++) {
        a->m[i] = 0.9f * a->m[i] + 0.1f * g[i];
        a->v[i] = 0.999f * a->v[i] + 0.001f * g[i] * g[i];
        float mh = a->m[i] / (1 - powf(0.9f, a->t)), vh = a->v[i] / (1 - powf(0.999f, a->t));
        th[i] += lr * mh / (sqrtf(vh) + 1e-8f);
    }
}
static void centered_ranks(const float *f, float *out, int n) {
    for (int i = 0; i < n; i++) {
        int rank = 0;
        for (int k = 0; k < n; k++) if (f[k] < f[i] || (f[k] == f[i] && k < i)) rank++;
        out[i] = (float)rank / (n - 1) - 0.5f;
    }
}

// Wick fight score for the boss (higher = harder fight): players losing, players hurt, progress denied.
static float wick_score(const Job *j) {
    const Result *r = &j->res;
    float s = r->first_win ? 0 : 1.0f;
    s += 0.5f * (1 - r->first_end_hp / 20);
    float prog = (1 - r->wick_frac) / (1 - WK_P3_FRAC);
    s += 0.4f * (1 - clampf_(prog));
    return s;
}
float clampf_(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

static int wick_lim(const Policy *p, int i) { (void)p; return i < 40 ? 16 : 16; }

static void train_wick(int gens, const char *out, int resume) {
    Rng r = {4242};
    Policy center;
    if (resume) load_wick(out, &center); else wick_init(&center, AI_SCORER, &r);
    int n = wick_nw(&center);
    float *theta = malloc(4 * n), *grad = malloc(4 * n);
    for (int i = 0; i < n; i++) theta[i] = center.w[i];
    Adam ad; adam_init(&ad, n);
    int P = 32, F = 48;
    float sigma = 2.0f, lr = 0.35f;
    float *eps = malloc(4 * (P / 2) * n);
    Policy *cand = malloc(sizeof(Policy) * P);
    float fit[64], rk[64];
    char cfn[512]; snprintf(cfn, sizeof cfn, "%s.curve.csv", out);
    FILE *cf = fopen(cfn, resume ? "a" : "w");
    if (!resume) fprintf(cf, "gen,fitness,novice_win,inter_win,expert_win,expert_min,expert_hp\n");
    time_t t0 = time(0);
    for (int g = 0; g < gens; g++) {
        for (int k = 0; k < (P / 2) * n; k++) eps[k] = rng_n(&r);
        Job *jobs = calloc(P * F, sizeof(Job));
        for (int c = 0; c < P; c++) {
            cand[c] = center;
            for (int i = 0; i < n; i++) {
                float v = theta[i] + sigma * (c & 1 ? -1 : 1) * eps[(c / 2) * n + i];
                int L = wick_lim(&center, i), q = (int)lrintf(v);
                cand[c].w[i] = (int8_t)(q > L - 1 ? L - 1 : (q < -L ? -L : q));
            }
            for (int f = 0; f < F; f++) {
                int skill = f < 28 ? 2 : (f < 44 ? 1 : 2);
                int np = f >= 44 ? 2 : 1;
                job_wick(&jobs[c * F + f], (uint64_t)g * 1000 + f, np, skill, &cand[c]);
            }
        }
        run_jobs(jobs, P * F);
        for (int c = 0; c < P; c++) {
            float s = 0;
            for (int f = 0; f < F; f++) s += wick_score(&jobs[c * F + f]);
            fit[c] = s / F;
        }
        free(jobs);
        centered_ranks(fit, rk, P);
        memset(grad, 0, 4 * n);
        for (int c = 0; c < P; c++) for (int i = 0; i < n; i++) grad[i] += rk[c] * (c & 1 ? -1 : 1) * eps[(c / 2) * n + i] / (P * 0.5f);
        adam_step(&ad, theta, grad, lr);
        for (int i = 0; i < n; i++) { int L = wick_lim(&center, i); theta[i] = theta[i] > L - 1 ? L - 1 : (theta[i] < -L ? -L : theta[i]); center.w[i] = (int8_t)lrintf(theta[i]); }
        if (g % 10 == 0 || g == gens - 1) {
            Stats se, si, sn;
            eval_wick(&center, 2, 1, 200, 900000, &se);
            eval_wick(&center, 1, 1, 200, 910000, &si);
            eval_wick(&center, 0, 1, 100, 920000, &sn);
            float bf = -1e9; for (int c = 0; c < P; c++) if (fit[c] > bf) bf = fit[c];
            fprintf(cf, "%d,%.4f,%.3f,%.3f,%.3f,%.2f,%.1f\n", g, bf, sn.win, si.win, se.win, se.mins, se.hp); fflush(cf);
            fprintf(stderr, "gen %4d fit %.3f | win nov %.2f int %.2f exp %.2f | exp %.1f min hp %.1f | %lds\n",
                    g, bf, sn.win, si.win, se.win, se.mins, se.hp, (long)(time(0) - t0));
            save_wick(out, &center);
        }
    }
    fclose(cf);
    save_wick(out, &center);
}

static float mob_score(const Job *j) {
    const Result *r = &j->res;
    float s = 0.5f * (1 - r->end_hp[0] / 20);
    if (r->winner == 0) s += 1.0f;
    s += 0.05f * r->void_events;
    return s;
}

static void train_mobs(int gens, const char *out, int resume) {
    Rng r = {777};
    Policy center[K_NKIND];
    if (resume) load_mobs(out, center); else for (int k = 0; k < K_NKIND; k++) mob_init(&center[k], AI_SCORER, k, &r);
    int nk[K_NKIND], off[K_NKIND + 1] = {0};
    for (int k = 0; k < K_NKIND; k++) { nk[k] = mob_nw(&center[k]); off[k + 1] = off[k] + nk[k]; }
    int n = off[K_NKIND];
    float *theta = malloc(4 * n), *grad = malloc(4 * n);
    for (int k = 0; k < K_NKIND; k++) for (int i = 0; i < nk[k]; i++) theta[off[k] + i] = center[k].w[i];
    Adam ad; adam_init(&ad, n);
    int P = 32, F = 40;
    float sigma = 8, lr = 1.2f;
    float *eps = malloc(4 * (P / 2) * n);
    Policy (*cand)[K_NKIND] = malloc(sizeof(Policy) * K_NKIND * P);
    float fit[64], rk[64];
    char cfn[512]; snprintf(cfn, sizeof cfn, "%s.curve.csv", out);
    FILE *cf = fopen(cfn, resume ? "a" : "w");
    if (!resume) fprintf(cf, "gen,fitness,group_kills_inter,group_kills_expert,single_inter_win\n");
    time_t t0 = time(0);
    for (int g = 0; g < gens; g++) {
        for (int k = 0; k < (P / 2) * n; k++) eps[k] = rng_n(&r);
        Job *jobs = calloc(P * F, sizeof(Job));
        for (int c = 0; c < P; c++) {
            for (int k = 0; k < K_NKIND; k++) {
                cand[c][k] = center[k];
                for (int i = 0; i < nk[k]; i++) {
                    float v = theta[off[k] + i] + sigma * (c & 1 ? -1 : 1) * eps[(c / 2) * n + off[k] + i];
                    int q = (int)lrintf(v); cand[c][k].w[i] = (int8_t)(q > 127 ? 127 : (q < -127 ? -127 : q));
                }
            }
            for (int f = 0; f < F; f++) {
                int skill = f < 16 ? 1 : (f < 32 ? 2 : 1);
                int kind1 = f - 32;
                if (f < 32) job_mobs(&jobs[c * F + f], (uint64_t)g * 1000 + f, skill, cand[c], 3, MIXES[f % 4]);
                else job_mobs(&jobs[c * F + f], (uint64_t)g * 1000 + f, skill, cand[c], 1, &kind1);
                if (f >= 32) { int kk = (f - 32) % 4; jobs[c * F + f].kinds[0] = kk; }
            }
        }
        run_jobs(jobs, P * F);
        for (int c = 0; c < P; c++) { float s = 0; for (int f = 0; f < F; f++) s += mob_score(&jobs[c * F + f]); fit[c] = s / F; }
        free(jobs);
        centered_ranks(fit, rk, P);
        memset(grad, 0, 4 * n);
        for (int c = 0; c < P; c++) for (int i = 0; i < n; i++) grad[i] += rk[c] * (c & 1 ? -1 : 1) * eps[(c / 2) * n + i] / (P * 0.5f);
        adam_step(&ad, theta, grad, lr);
        for (int k = 0; k < K_NKIND; k++) for (int i = 0; i < nk[k]; i++) {
            float *t = &theta[off[k] + i]; *t = *t > 127 ? 127 : (*t < -127 ? -127 : *t); center[k].w[i] = (int8_t)lrintf(*t);
        }
        if (g % 10 == 0 || g == gens - 1) {
            int E = 160;
            Job *ej = calloc(E * 3, sizeof(Job));
            for (int f = 0; f < E * 3; f++) {
                if (f < 2 * E) job_mobs(&ej[f], 950000 + f, f < E ? 1 : 2, center, 3, MIXES[f % 4]);
                else { int kk = f % 4; job_mobs(&ej[f], 950000 + f, 1, center, 1, &kk); }
            }
            run_jobs(ej, E * 3);
            float ki = 0, ke = 0, sw = 0;
            for (int f = 0; f < E; f++) ki += ej[f].res.winner == 0;
            for (int f = E; f < 2 * E; f++) ke += ej[f].res.winner == 0;
            for (int f = 2 * E; f < 3 * E; f++) sw += ej[f].res.winner != 0;
            free(ej);
            float bf = -1e9; for (int c = 0; c < P; c++) if (fit[c] > bf) bf = fit[c];
            fprintf(cf, "%d,%.4f,%.3f,%.3f,%.3f\n", g, bf, ki / E, ke / E, sw / E); fflush(cf);
            fprintf(stderr, "gen %4d fit %.3f | group kills int %.2f exp %.2f | single int-win %.2f | %lds\n",
                    g, bf, ki / E, ke / E, sw / E, (long)(time(0) - t0));
            save_mobs(out, center);
        }
    }
    fclose(cf);
    save_mobs(out, center);
}

// ---------------- reports ----------------
static const char *SKILL[3] = {"novice", "intermediate", "expert"};
static const char *ATKN[A_NATK] = {"shove", "gaff", "lunge", "charge", "gore", "volley", "puff", "gale", "updraft", "dive", "scorch", "inhale"};

static void report_wick(const Policy *wp, int n) {
    printf("\n### Wick, attempt 1 (fresh from Phase 1), held-out seeds, %d fights per row\n\n", n);
    printf("| players | skill | win %% (reach 20%%) | win %% per player-equivalent | winning fight min | end HP of winners | win within 3 attempts %% | parries/fight | bell stuns/fight | updraft stuns/fight | falls/fight |\n");
    printf("|---|---|---|---|---|---|---|---|---|---|---|\n");
    int save_att = CFG.k.max_attempts;
    for (int np = 1; np <= 4; np++)
        for (int skill = 0; skill < 3; skill++) {
            if (np > 1 && skill == 0) continue;
            CFG.k.max_attempts = 3;
            Stats s; eval_wick(wp, skill, np, n, HELDOUT + np * 100000 + skill * 10000, &s);
            printf("| %d | %s | %.1f | %.1f | %.2f | %.1f | %.1f | %.2f | %.2f | %.2f | %.2f |\n", np, SKILL[skill], s.win * 100,
                   s.win * 100, s.mins, s.hp, s.att_win * 100, s.parries, s.bell, s.upd, s.falls);
            if (np == 1 && skill == 2) {
                int tot = 0; for (int a = A_GALE; a <= A_INHALE; a++) tot += s.uses[a];
                float dt = 0; for (int k = A_GALE; k < NSRC; k++) dt += s.dmg_by[k];
                printf("\n_Expert solo: attack mix_ ");
                for (int a = A_GALE; a <= A_INHALE; a++) printf("%s %.0f%%  ", ATKN[a], 100.0f * s.uses[a] / (tot ? tot : 1));
                printf(" _damage taken by source_ ");
                for (int k = A_GALE; k < NSRC; k++) if (s.dmg_by[k] > 0) printf("%s %.0f%%  ", k < A_NATK ? ATKN[k] : (k == SRC_RETURN ? "fall-return" : "void"), 100 * s.dmg_by[k] / dt);
                printf("\n\n| players | skill | win %% (reach 20%%) | win %% per player-equivalent | winning fight min | end HP of winners | win within 3 attempts %% | parries/fight | bell stuns/fight | updraft stuns/fight | falls/fight |\n|---|---|---|---|---|---|---|---|---|---|---|\n");
            }
        }
    CFG.k.max_attempts = save_att;
}

static const char *SC[5] = {"3 mixed mobs", "1 Deckhand", "1 Caulker", "1 Bolter", "1 Stoker"};
static void report_mobs(Policy *mp, int n) {
    printf("\n### Ordinary mobs on an island patch (iron sword, Hook), held-out seeds, %d fights per row\n\n", n);
    printf("| scenario | skill | player killed %% | edge-kill share of deaths | void falls/fight | survivor end HP | mobs killed/fight | mobs despawned/fight | staggers/fight |\n");
    printf("|---|---|---|---|---|---|---|---|---|\n");
    for (int sc = 0; sc < 5; sc++)
        for (int skill = 0; skill < 3; skill++) {
            Job *jobs = calloc(n, sizeof(Job));
            for (int f = 0; f < n; f++) {
                if (sc == 0) job_mobs(&jobs[f], HELDOUT + 5000000 + sc * 100000 + skill * 10000 + f, skill, mp, 3, MIXES[f % 4]);
                else { int kk = sc - 1; job_mobs(&jobs[f], HELDOUT + 5000000 + sc * 100000 + skill * 10000 + f, skill, mp, 1, &kk); }
            }
            run_jobs(jobs, n);
            Stats s; stats_of(jobs, n, &s);
            float hp = 0; int ns = 0;
            for (int f = 0; f < n; f++) if (jobs[f].res.winner != 0) { hp += jobs[f].res.end_hp[0]; ns++; }
            printf("| %s | %s | %.1f | %.0f%% | %.2f | %.1f | %.2f | %.2f | %.2f |\n", SC[sc], SKILL[skill], (1 - s.win) * 100,
                   s.edge_share * 100, s.falls, ns ? hp / ns : 0, s.killed_mobs, s.despawned, s.staggers);
            free(jobs);
        }
}

// ---------------- knob tuning ----------------
// Search the allowed knobs (HP base/per, opening, IDLE, soup) for the hardest setting inside the targets.
static void tune(const Policy *wp) {
    int hp_set[] = {1100, 1200, 1300, 1400, 1500};
    int open_set[] = {30, 36, 42};
    int idle_set[] = {20, 26};
    int soup_set[] = {4, 3, 2};
    int n = 300;
    printf("hp,open,idle1,soup,novice,inter,expert,exp_min,exp_hp,score\n");
    for (int a = 0; a < 5; a++) for (int b = 0; b < 3; b++) for (int c = 0; c < 2; c++) for (int d = 0; d < 3; d++) {
        CFG.k.wk_hp_base = hp_set[a]; CFG.k.wk_opening = open_set[b]; CFG.k.wk_idle_p1 = idle_set[c];
        CFG.k.wk_idle_p2 = idle_set[c] * 2 / 3; CFG.k.soup_credits = soup_set[d];
        Stats sn, si, se;
        eval_wick(wp, 0, 1, n / 2, 800000, &sn);
        eval_wick(wp, 1, 1, n, 810000, &si);
        eval_wick(wp, 2, 1, n, 820000, &se);
        float miss = 0;
        miss += sn.win > 0.05f ? (sn.win - 0.05f) * 4 : 0;
        miss += si.win < 0.15f ? (0.15f - si.win) * 2 : (si.win > 0.35f ? (si.win - 0.35f) * 2 : 0);
        miss += se.win < 0.80f ? (0.80f - se.win) * 3 : (se.win > 0.90f ? (se.win - 0.90f) * 3 : 0);
        miss += se.mins < 3 ? (3 - se.mins) : (se.mins > 6 ? se.mins - 6 : 0);
        miss += se.hp > 10 ? (se.hp - 10) * 0.1f : 0;
        printf("%d,%d,%d,%d,%.3f,%.3f,%.3f,%.2f,%.1f,%.3f\n", hp_set[a], open_set[b], idle_set[c], soup_set[d], sn.win, si.win, se.win, se.mins, se.hp, miss);
        fflush(stdout);
    }
}

// ---------------- cheese suite ----------------
static const char *STRATN[STRAT_NSTRAT] = {"honest", "pillar up", "dig down", "box in", "wall Wick off", "void hop / lip",
    "Hook onto pillar top", "Hook out of every attack", "retreat to heal (leash reset)", "die on purpose", "relog to heal (E3)",
    "autoclicker (20 cps)", "parry spam", "camp / out-range", "/gamemode creative (E2)", "idle alt soaking", "late joiner",
    "stare at Caulker", "hug Stoker", "ledge out of reach"};

typedef struct { int strat; int rule_off; const char *rule; int np; } CheeseCase;

static void set_rule(const char *name, int v) {
#define R(x) if (!strcmp(name, #x)) CFG.r.x = v;
    R(edit_lock) R(dmg_windows) R(parry_forfeit) R(anchor_limit) R(skycatch_off) R(pending_hits) R(landing_return)
    R(health_persist) R(fight_lock) R(roster_fixed) R(no_regen) R(counted_gate) R(caulker_invuln) R(stoker_puff)
    R(deckhand_gaff) R(mob_disengage) R(pressure_nostag)
#undef R
}

static void cheese_wick_row(const Policy *wp, int strat, const char *rule, int n, const Stats *hon, int np, int alt_strat) {
    for (int off = 0; off <= (rule ? 1 : 0); off++) {
        Cfg save = CFG;
        if (off) set_rule(rule, 0);
        CFG.k.max_attempts = 3;
        Job *jobs = calloc(n, sizeof(Job));
        int refused = 0, tried = 0;
        for (int f = 0; f < n; f++) {
            job_wick(&jobs[f], HELDOUT + 7000000 + strat * 10000 + f, np, 2, wp);
            jobs[f].strat[0] = strat;
            if (np > 1) jobs[f].strat[1] = alt_strat;
        }
        run_jobs(jobs, n);
        Stats s; stats_of(jobs, n, &s);
        for (int f = 0; f < n; f++) { refused += jobs[f].edits_refused; tried += jobs[f].edits_tried; }
        // exploit = wins about as often as honest play (or more) while being clearly faster or safer
        int as_often = s.att_win >= hon->att_win - 0.05f || s.win > hon->win + 0.05f;
        int faster = s.att_win > 0 && s.att_mins < hon->att_mins * 0.8f;
        int safer = s.dmg < hon->dmg * 0.5f;
        int better = s.att_win > hon->att_win + 0.05f || s.win > hon->win + 0.05f;
        int pass = !(better || (as_often && (faster || safer)));
        printf("| %s | %s | %s | %.0f%% | %.0f%% | %.2f | %.1f | %s |\n", STRATN[strat], rule ? rule : "-", off ? "OFF (exploit)" : "on",
               s.win * 100, s.att_win * 100, s.att_mins, s.dmg, off ? (pass ? "contained by AI" : "EXPLOIT (rule needed)") : (pass ? "PASS" : "FAIL"));
        if (tried) printf("|  | edits refused | %d / %d |  |  |  |  |\n", refused, tried);
        free(jobs);
        CFG = save;
    }
}

static void cheese_mob_row(Policy *mp, int strat, const char *rule, int n, int scen, float hon_kill, float hon_survive_hp) {
    for (int off = 0; off <= (rule ? 1 : 0); off++) {
        Cfg save = CFG;
        if (off) set_rule(rule, 0);
        Job *jobs = calloc(n, sizeof(Job));
        for (int f = 0; f < n; f++) {
            if (scen == 0) job_mobs(&jobs[f], HELDOUT + 8000000 + strat * 10000 + f, 2, mp, 3, MIXES[f % 4]);
            else { int kk = scen - 1; job_mobs(&jobs[f], HELDOUT + 8000000 + strat * 10000 + f, 2, mp, 1, &kk); }
            jobs[f].strat[0] = strat;
        }
        run_jobs(jobs, n);
        Stats s; stats_of(jobs, n, &s);
        float hp = 0; for (int f = 0; f < n; f++) hp += jobs[f].res.end_hp[0];
        hp /= n;
        float killed = s.killed_mobs / (scen == 0 ? 3 : 1);
        // pass: the cheese doesn't farm more kills than honest play at no more risk
        int pass = killed <= hon_kill + 0.05f || hp < hon_survive_hp - 2;
        printf("| %s (%s) | %s | %s | kills %.0f%% (honest %.0f%%) | despawned %.2f | end HP %.1f | %s |\n", STRATN[strat], SC[scen], rule ? rule : "-",
               off ? "OFF (exploit)" : "on", killed * 100, hon_kill * 100, s.despawned, hp, off ? (pass ? "contained" : "EXPLOIT (rule needed)") : (pass ? "PASS" : "FAIL"));
        free(jobs);
        CFG = save;
    }
}

static void cheese_suite(const Policy *wp, Policy *mp, int n) {
    Cfg save = CFG;
    CFG.k.max_attempts = 3;
    Stats hon; {
        Job *jobs = calloc(n, sizeof(Job));
        for (int f = 0; f < n; f++) job_wick(&jobs[f], HELDOUT + 7000000 + f, 1, 2, wp);
        run_jobs(jobs, n); stats_of(jobs, n, &hon); free(jobs);
    }
    CFG = save;
    printf("\n### Cheese suite: Wick (expert-level adversarial bots, up to 3 attempts with phase checkpoints, %d fights per row)\n\n", n);
    printf("Honest expert baseline: attempt-1 win %.0f%%, win within 3 attempts %.0f%%, %.2f min to win, %.1f damage taken.\n\n", hon.win * 100, hon.att_win * 100, hon.att_mins, hon.dmg);
    printf("| exploit | rule | rule state | attempt-1 win | win in 3 attempts | min to win | dmg taken/attempt-run | result |\n|---|---|---|---|---|---|---|---|\n");
    cheese_wick_row(wp, STRAT_PILLAR_UP, "edit_lock", n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_DIG_DOWN, "edit_lock", n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_BOX, "edit_lock", n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_WALL, "edit_lock", n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_VOID_HOP, "pending_hits", n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_VOID_HOP, "landing_return", n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_HOOK_PERCH, "anchor_limit", n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_HOOK_DODGE, 0, n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_RESET_HEAL, "roster_fixed", n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_SUICIDE, "roster_fixed", n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_RELOG, "health_persist", n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_AUTOCLICK, "dmg_windows", n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_PARRY_SPAM, "parry_forfeit", n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_CAMP, 0, n, &hon, 1, 0);
    cheese_wick_row(wp, STRAT_CREATIVE, "fight_lock", n, &hon, 1, 0);
    // co-op abuse rows compare against an honest pair
    CFG.k.max_attempts = 3;
    Stats hon2; {
        Job *jobs = calloc(n, sizeof(Job));
        for (int f = 0; f < n; f++) job_wick(&jobs[f], HELDOUT + 7000000 + f, 2, 2, wp);
        run_jobs(jobs, n); stats_of(jobs, n, &hon2); free(jobs);
    }
    CFG = save;
    printf("|  | honest expert pair: attempt-1 %.0f%%, 3 attempts %.0f%%, %.2f min |  |  |  |  |  |\n", hon2.win * 100, hon2.att_win * 100, hon2.att_mins);
    cheese_wick_row(wp, STRAT_HONEST, 0, n, &hon, 2, STRAT_IDLE_ALT);   // solo player + idle alt vs solo honest
    printf("|  | (row above: an expert plus an idle alt, compared with the expert alone) |  |  |  |  |  |\n");
    cheese_wick_row(wp, STRAT_HONEST, "roster_fixed", n, &hon, 2, STRAT_LATE_JOIN);
    printf("|  | (row above: summon solo, a friend walks in after the snapshot; compared with the expert alone) |  |  |  |  |  |\n");

    // Lullaby safe spot: geometric check. From each bell ring spot (3 blocks from the bell, on the deck),
    // a Phase 3 Gale aimed at the player from Wick at centre must reach it; a spot behind a pillar rings nothing.
    {
        World *w = calloc(1, sizeof(World));
        arena_deck(&w->ar);
        int exposed = 0, total = 0, safe_and_ringing = 0;
        for (int q = 0; q < 4; q++) {
            float bx = PC_[q][0] * (1 - 1.0f / 7), bz = PC_[q][1] * (1 - 1.0f / 7);   // bell on the inward face
            for (int s = 0; s < 16; s++) {
                float th = s * 0.3927f, x = bx + cosf(th) * 2.5f, z = bz + sinf(th) * 2.5f;
                if (col_top(&w->ar, x, z) != 0) continue;
                if (!ray_clear(&w->ar, x, 1.6f, z, bx, 2.0f, bz)) continue;   // can't ring from here
                total++;
                if (ray_clear(&w->ar, 0, 1.0f, 0, x, 1.0f, z)) exposed++; else safe_and_ringing++;
            }
        }
        printf("| Lullaby safe spot | geometry | on | ring spots exposed to the centre Gale: %d / %d | covered ring spots: %d |  | %s |\n",
               exposed, total, safe_and_ringing, safe_and_ringing == 0 ? "PASS" : "FAIL");
        free(w);
    }

    // ordinary mobs
    printf("\n### Cheese suite: ordinary mobs (expert-level bots, %d fights per row)\n\n", n);
    printf("| exploit | rule | rule state | kills | despawns | end HP | result |\n|---|---|---|---|---|---|---|\n");
    float hk[5], hhp[5];
    for (int sc = 0; sc < 5; sc++) {
        Job *jobs = calloc(n, sizeof(Job));
        for (int f = 0; f < n; f++) {
            if (sc == 0) job_mobs(&jobs[f], HELDOUT + 8000000 + f, 2, mp, 3, MIXES[f % 4]);
            else { int kk = sc - 1; job_mobs(&jobs[f], HELDOUT + 8000000 + f, 2, mp, 1, &kk); }
        }
        run_jobs(jobs, n);
        Stats s; stats_of(jobs, n, &s);
        float hp = 0; for (int f = 0; f < n; f++) hp += jobs[f].res.end_hp[0];
        hk[sc] = s.killed_mobs / (sc == 0 ? 3 : 1); hhp[sc] = hp / n;
        free(jobs);
    }
    cheese_mob_row(mp, STRAT_PILLAR_UP, "deckhand_gaff", n, 1, hk[1], hhp[1]);
    cheese_mob_row(mp, STRAT_PILLAR_UP, "mob_disengage", n, 0, hk[0], hhp[0]);
    cheese_mob_row(mp, STRAT_LEDGE, "mob_disengage", n, 3, hk[3], hhp[3]);
    cheese_mob_row(mp, STRAT_BOX, 0, n, 0, hk[0], hhp[0]);
    cheese_mob_row(mp, STRAT_STARE, "caulker_invuln", n, 2, hk[2], hhp[2]);
    cheese_mob_row(mp, STRAT_STARE, "pressure_nostag", n, 2, hk[2], hhp[2]);
    cheese_mob_row(mp, STRAT_HUG, "stoker_puff", n, 4, hk[4], hhp[4]);
    cheese_mob_row(mp, STRAT_AUTOCLICK, "counted_gate", n, 0, hk[0], hhp[0]);
    // pathing into the void: mobs never step over void on their own (Bolter charges are the one intended exception)
    {
        Job *jobs = calloc(n, sizeof(Job));
        for (int f = 0; f < n; f++) { int kk[3] = {K_DECKHAND, K_CAULKER, K_STOKER}; job_mobs(&jobs[f], HELDOUT + 9000000 + f, 0, mp, 3, kk); jobs[f].bp[0].stagger = 0; }
        run_jobs(jobs, n);
        int vd = 0; for (int f = 0; f < n; f++) vd += jobs[f].res.mob_void_deaths;
        printf("| lure non-charging mobs into the void (novice, no knockback tricks) | steering | on | void deaths %.2f/fight (all from player knockback) |  |  | INFO |\n", (float)vd / n);
        free(jobs);
    }
    CFG = save;
}

// ---------------- export ----------------
static void export_header(const Policy *wp, const Policy *mp, const char *fn) {
    FILE *f = fopen(fn, "w");
    static const char *NM[5] = {"deckhand", "caulker", "bolter", "stoker", "wick"};
    int total = 0;
    fprintf(f, "// Generated by tools/sim (bs export). Do not edit by hand.\n");
    fprintf(f, "// BareSkies tactician tables: int8, integer-only inference, no malloc, no floats.\n");
    fprintf(f, "// Knobs used for training: wk_hp_base=%d wk_hp_per=%d wk_opening=%d wk_idle_p1=%d wk_idle_p2=%d soup_credits=%d\n",
            CFG.k.wk_hp_base, CFG.k.wk_hp_per, CFG.k.wk_opening, CFG.k.wk_idle_p1, CFG.k.wk_idle_p2, CFG.k.soup_credits);
    fprintf(f, "#ifndef BS_AI_WEIGHTS_H\n#define BS_AI_WEIGHTS_H\n#include <stdint.h>\n\n");
    fprintf(f, "#define AI_NF 16\n#define AI_NROW 2\n#define AI_SCORER 0\n#define AI_MLP 1\n\n");
    for (int k = 0; k < 4; k++) {
        const Policy *p = &mp[k]; int nw = ai_weight_count(p->type, MA_N, p->nh);
        total += nw;
        fprintf(f, "// %s: %s, %d macro actions x %d features (+2 row features), %d bytes\n", NM[k], p->type ? "MLP" : "utility scorer", MA_N, AI_NF, nw);
        fprintf(f, "#define AI_%s_TYPE %d\n#define AI_%s_NA %d\n#define AI_%s_NH %d\n", NM[k], p->type, NM[k], MA_N, NM[k], p->nh);
        fprintf(f, "static const int8_t ai_%s_w[%d] = {\n", NM[k], nw);
        for (int i = 0; i < nw; i++) fprintf(f, "%s%4d,%s", i % 16 == 0 ? "    " : "", p->w[i], i % 16 == 15 || i == nw - 1 ? "\n" : "");
        fprintf(f, "};\n\n");
    }
    fprintf(f, "// Wick: PICK scorer, score(a, t) = sum_f wick_w[a][f] * x_f(t) + (rng & 31), features 0..15 (A_final 8.4,\n");
    fprintf(f, "// judge_opus 4.C), plus 8 glide-point weights (0 = the docs' compass rule).\n");
    fprintf(f, "static const int8_t wick_w[5][8] = {\n");
    for (int a = 0; a < 5; a++) { fprintf(f, "    {"); for (int q = 0; q < 8; q++) fprintf(f, "%d%s", wp->w[a * 8 + q], q < 7 ? ", " : ""); fprintf(f, "},\n"); }
    fprintf(f, "};\nstatic const int8_t wick_glide_w[8] = {");
    for (int q = 0; q < 8; q++) fprintf(f, "%d%s", wp->w[40 + q], q < 7 ? ", " : "");
    fprintf(f, "};\n\n");
    total += 48;
    fprintf(f, "#define AI_TOTAL_BYTES %d\n\n", total);
    fprintf(f,
        "static inline int16_t wick_score(int act, const uint8_t x[8], uint32_t rnd) {\n"
        "    int16_t s = 0;\n"
        "    for (int f = 0; f < 8; f++) s += (int16_t)wick_w[act][f] * x[f];\n"
        "    return s + (int16_t)(rnd & 31);\n"
        "}\n\n"
        "// Mob macro-action choice. Returns the action index, or -1 if mask == 0.\n"
        "static inline int ai_decide(int type, int na, int nh, const int8_t *w, const int8_t feat[AI_NF],\n"
        "                            const int8_t (*rowf)[AI_NROW], uint16_t mask) {\n"
        "    int32_t h[17];\n"
        "    if (type == AI_MLP) {\n"
        "        for (int j = 0; j < nh; j++) {\n"
        "            int32_t s = 0;\n"
        "            for (int i = 0; i < AI_NF; i++) s += (int32_t)w[i] * feat[i];\n"
        "            w += AI_NF; s >>= 7;\n"
        "            h[j] = s < 0 ? 0 : (s > 127 ? 127 : s);\n"
        "        }\n"
        "        h[nh] = 127;\n"
        "    }\n"
        "    int stride = type == AI_MLP ? nh + 1 : AI_NF;\n"
        "    const int8_t *wr = w + na * stride;\n"
        "    int best = -1; int32_t bests = 0;\n"
        "    for (int a = 0; a < na; a++) {\n"
        "        int32_t s = 0; const int8_t *row = w + a * stride;\n"
        "        if (type == AI_MLP) for (int j = 0; j < stride; j++) s += (int32_t)row[j] * h[j];\n"
        "        else for (int i = 0; i < AI_NF; i++) s += (int32_t)row[i] * feat[i];\n"
        "        if (rowf) for (int k = 0; k < AI_NROW; k++) s += (int32_t)wr[a * AI_NROW + k] * rowf[a][k];\n"
        "        if (!(mask & (1u << a))) continue;\n"
        "        if (best < 0 || s > bests) { best = a; bests = s; }\n"
        "    }\n"
        "    return best;\n"
        "}\n\n#endif\n");
    fclose(f);
    printf("wrote %s (%d bytes of tables)\n", fn, total);
}

// ---------------- replay ----------------
static void replay(const char *fn, int wick, uint64_t seed, int skill) {
    static World w; static Policy wp, mp[K_NKIND];
    BotParams b[MAXP]; for (int i = 0; i < MAXP; i++) bot_preset(&b[i], skill);
    if (wick) { load_wick(fn, &wp); world_wick(&w, seed, 1, b, 0, &wp); }
    else { load_mobs(fn, mp); Policy *cp[K_NKIND] = {&mp[0], &mp[1], &mp[2], &mp[3]}; world_mobs(&w, seed, MIXES[seed % 4], 3, b, 0, cp); }
    static const char *WS[8] = {"idle", "WIND", "resolve", "sink", "OPEN", "STUN", "transition", "asleep"};
    static const char *WA[5] = {"gale", "updraft", "dive", "scorch", "inhale"};
    while (!w.res.done) {
        world_step(&w);
        if (w.tick % 10) continue;
        printf("t=%5.1fs P(%.1f,%.1f,%.1f) hp %.0f", w.tick / 20.0f, w.p[0].b.x, w.p[0].b.z, w.p[0].b.y, w.p[0].hp);
        if (wick) printf(" | Wick(%.1f,%.1f,%.1f) %.0f/%.0f P%d %s %s", w.wk.b.x, w.wk.b.z, w.wk.b.y, w.wk.hp, w.wk.maxhp, w.wk.phase, WS[w.wk.state],
                         w.wk.state == WS_WIND || w.wk.state == WS_RESOLVE ? WA[w.wk.act] : "");
        for (int i = 0; i < w.nm; i++) if (w.m[i].alive) printf(" | %c(%.1f,%.1f) %.0f st%d", "DCBS"[w.m[i].kind], w.m[i].b.x, w.m[i].b.z, w.m[i].hp, w.m[i].state);
        printf("\n");
    }
    printf("winner %d at %.1fs\n", w.res.winner, w.res.ticks / 20.0f);
}

static void apply_overrides(void) {
    const char *ov = getenv("BS_CFG");
    if (!ov) return;
    char buf[2048]; snprintf(buf, sizeof buf, "%s", ov);
    for (char *tok = strtok(buf, ","); tok; tok = strtok(0, ",")) {
        char *eq = strchr(tok, '=');
        if (!eq) continue;
        *eq = 0; int v = atoi(eq + 1);
#define K(x) if (!strcmp(tok, #x)) CFG.k.x = v;
        K(wk_hp_base) K(wk_hp_per) K(wk_idle_p1) K(wk_idle_p2) K(wk_opening) K(soup_credits) K(weapon) K(max_attempts) K(idle_group_pct) K(group_extra)
#undef K
        set_rule(tok, v);
    }
}

int main(int argc, char **argv) {
    cfg_default(&CFG);
    CFG.k.weapon = DMG_BLADE;   // Wick is fought with the Stoked Blade
    const char *nt = getenv("BS_THREADS");
    if (nt) NTHREADS = atoi(nt);
    apply_overrides();
    if (argc < 2) { fprintf(stderr, "usage: see header of train.c\n"); return 1; }
    const char *cmd = argv[1];
    Rng r = {1};
    if (!strcmp(cmd, "init") && argc >= 5) {
        int type = !strcmp(argv[2], "mlp");
        if (!strcmp(argv[3], "wick")) { Policy p; wick_init(&p, type, &r); save_wick(argv[4], &p); }
        else { Policy p[K_NKIND]; for (int k = 0; k < K_NKIND; k++) mob_init(&p[k], type, k, &r); save_mobs(argv[4], p); }
    } else if (!strcmp(cmd, "train-wick") && argc >= 4) train_wick(atoi(argv[2]), argv[3], argc > 4);
    else if (!strcmp(cmd, "train-mobs") && argc >= 4) { CFG.k.weapon = DMG_IRON; apply_overrides(); train_mobs(atoi(argv[2]), argv[3], argc > 4); }
    else if (!strcmp(cmd, "eval-wick") && argc >= 3) {
        Policy p; load_wick(argv[2], &p); int n = argc > 3 ? atoi(argv[3]) : 400;
        for (int np = 1; np <= 2; np++) for (int s = 0; s < 3; s++) {
            Stats st; eval_wick(&p, s, np, n, HELDOUT + np * 100000 + s * 10000, &st);
            printf("np %d %-12s win %.3f  min %.2f  endhp %.1f  parries %.2f bell %.2f upd %.2f timeout %.2f\n", np, SKILL[s], st.win, st.mins, st.hp, st.parries, st.bell, st.upd, st.timeout);
        }
    } else if (!strcmp(cmd, "tune") && argc >= 3) { Policy p; load_wick(argv[2], &p); tune(&p); }
    else if (!strcmp(cmd, "report") && argc >= 4) {
        Policy wp, mp[K_NKIND]; load_wick(argv[2], &wp); load_mobs(argv[3], mp);
        int n = argc > 4 ? atoi(argv[4]) : 1000;
        report_wick(&wp, n);
        CFG.k.weapon = DMG_IRON; report_mobs(mp, n);
    } else if (!strcmp(cmd, "report-mobs") && argc >= 3) {
        Policy mp[K_NKIND]; load_mobs(argv[2], mp); CFG.k.weapon = DMG_IRON; report_mobs(mp, argc > 3 ? atoi(argv[3]) : 1000);
    } else if (!strcmp(cmd, "cheese") && argc >= 4) {
        Policy wp, mp[K_NKIND]; load_wick(argv[2], &wp); load_mobs(argv[3], mp);
        int n = argc > 4 ? atoi(argv[4]) : 400;
        cheese_suite(&wp, mp, n);
    } else if (!strcmp(cmd, "export") && argc >= 5) {
        Policy wp, mp[K_NKIND]; load_wick(argv[2], &wp); load_mobs(argv[3], mp); export_header(&wp, mp, argv[4]);
    } else if (!strcmp(cmd, "replay") && argc >= 6) {
        replay(argv[2], !strcmp(argv[3], "wick"), strtoull(argv[4], 0, 10), atoi(argv[5]));
    } else { fprintf(stderr, "bad command\n"); return 1; }
    return 0;
}
