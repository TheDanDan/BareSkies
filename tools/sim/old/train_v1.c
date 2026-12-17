// BareSkies AI trainer / evaluator (host only).
//
//   bs train-boss <scorer|mlp> <gens> <out.pol> [init.pol]
//   bs train-mobs <scorer|mlp> <gens> <out.pol> [init.pol]
//   bs eval-boss  <boss.pol> [n] [seed0]
//   bs eval-mobs  <mobs.pol> [n] [seed0]
//   bs report     <boss.pol> <mobs.pol> [n]          markdown tables on held-out seeds
//   bs export     <boss.pol> <mobs.pol> <out.h>
//   bs replay     <boss.pol|mobs.pol> <boss|group> <seed> <skill>   ASCII replay
//
// Training seeds are < 1,000,000; held-out evaluation seeds start at 1,000,000.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include "sim.h"

#define HELDOUT 1000000ULL
static int NTHREADS = 12;

// ---------------- policy io ----------------
static int nact_of(int kind) { return kind == K_BOSS ? BA_N : MA_N; }

static void policy_init(Policy *p, int type, int kind, Rng *r) {
    memset(p, 0, sizeof *p);
    p->type = type; p->nh = type == AI_MLP ? 16 : 0;
    int na = nact_of(kind), nw = policy_nw(p, na);
    if (type == AI_MLP) {
        for (int i = 0; i < nw; i++) p->w[i] = (int8_t)lrintf(rng_n(r) * 20);
        return;
    }
    // hand-made utility starting point (what a designer would write)
    int8_t *W = p->w, *R = p->w + na * AI_NF;
#define SETW(a, i, v) W[(a) * AI_NF + (i)] = (v)
    if (kind == K_BOSS) {
        SETW(BA_GUST, 0, 40); SETW(BA_GUST, 4, 30); SETW(BA_GUST, 9, -40); SETW(BA_GUST, 7, 30); SETW(BA_GUST, 15, 30);
        SETW(BA_UPDRAFT, 0, 30); SETW(BA_UPDRAFT, 9, -30); SETW(BA_UPDRAFT, 7, 30); SETW(BA_UPDRAFT, 12, -20);
        SETW(BA_DIVE, 0, 30); SETW(BA_DIVE, 1, 40); SETW(BA_DIVE, 10, -60); SETW(BA_DIVE, 8, 60); SETW(BA_DIVE, 9, -30);
        SETW(BA_SCORCH, 0, 30); SETW(BA_SCORCH, 1, 40);
        SETW(BA_INHALE, 0, 25); SETW(BA_INHALE, 4, 40); SETW(BA_INHALE, 9, -40);
        SETW(BA_APPROACH, 1, 40);
        SETW(BA_RETREAT, 9, 50); SETW(BA_RETREAT, 7, -40);
        SETW(BA_CIRCLE_L, 0, 10); SETW(BA_CIRCLE_R, 0, 9);
        SETW(BA_HOLD, 0, -20);
        for (int a = 0; a < na; a++) { R[a * 2] = -30; R[a * 2 + 1] = 20; }
        p->x[0] = 0; p->x[1] = 0; p->x[2] = -40; p->x[3] = -60; p->x[4] = -30; p->x[5] = 40; p->x[6] = 30; p->x[7] = 20;
    } else {
        SETW(MA_ATTACK, 0, 90); SETW(MA_ATTACK, 12, -30);
        SETW(MA_APPROACH, 0, 30); SETW(MA_APPROACH, 1, 40);
        SETW(MA_INLAND, 0, 20);
        SETW(MA_FLANK_L, 0, 5); SETW(MA_FLANK_R, 0, 4);
        if (kind == K_ARCHER) { SETW(MA_RETREAT, 0, 20); SETW(MA_RETREAT, 1, -60); p->x[2] = 60; }
        p->x[0] = 0; p->x[1] = 0;
    }
#undef SETW
}

static void policy_write(FILE *f, const Policy *p, int kind) {
    int nw = policy_nw(p, nact_of(kind));
    fprintf(f, "%d %d %d\n", p->type, p->nh, nw);
    for (int i = 0; i < nw; i++) fprintf(f, "%d%c", p->w[i], (i % 16 == 15 || i == nw - 1) ? '\n' : ' ');
    for (int i = 0; i < NX; i++) fprintf(f, "%d%c", p->x[i], i == NX - 1 ? '\n' : ' ');
}
static int policy_read(FILE *f, Policy *p) {
    int nw, v;
    memset(p, 0, sizeof *p);
    if (fscanf(f, "%d %d %d", &p->type, &p->nh, &nw) != 3) return 0;
    for (int i = 0; i < nw; i++) { if (fscanf(f, "%d", &v) != 1) return 0; p->w[i] = (int8_t)v; }
    for (int i = 0; i < NX; i++) { if (fscanf(f, "%d", &v) != 1) return 0; p->x[i] = (int8_t)v; }
    return 1;
}
static int load_pols(const char *fn, Policy *p, int n) {
    FILE *f = fopen(fn, "r");
    if (!f) { fprintf(stderr, "cannot open %s\n", fn); exit(1); }
    for (int i = 0; i < n; i++) if (!policy_read(f, &p[i])) { fprintf(stderr, "bad %s\n", fn); exit(1); }
    fclose(f);
    return n;
}
static void save_pols(const char *fn, const Policy *p, int n, int boss) {
    FILE *f = fopen(fn, "w");
    for (int i = 0; i < n; i++) policy_write(f, &p[i], boss ? K_BOSS : i);
    fclose(f);
}

// genome <-> policy
static int genome_len(const Policy *p, int kind) { return policy_nw(p, nact_of(kind)) + NX; }
static void genome_to_policy(const float *g, Policy *p, int kind) {
    int nw = policy_nw(p, nact_of(kind));
    for (int i = 0; i < nw + NX; i++) {
        int v = (int)lrintf(g[i]);
        v = v > 127 ? 127 : (v < -127 ? -127 : v);
        if (i < nw) p->w[i] = (int8_t)v; else p->x[i - nw] = (int8_t)v;
    }
}
static void policy_to_genome(const Policy *p, int kind, float *g) {
    int nw = policy_nw(p, nact_of(kind));
    for (int i = 0; i < nw; i++) g[i] = p->w[i];
    for (int i = 0; i < NX; i++) g[nw + i] = p->x[i];
}

// ---------------- parallel fights ----------------
typedef struct {
    int boss;                 // 1 boss fight, 0 mob fight
    uint64_t seed;
    int np; BotParams bp[MAXP];
    const Policy *bosspol;
    Policy *mobpol[4];
    int kinds[3], nk;
    Result res;
    float dmg_by[A_NATK + 2];
    float dealt;
} Job;

static Job *g_jobs; static int g_njobs; static volatile long g_next;

static void run_job(Job *j) {
    World *w = malloc(sizeof(World));
    if (j->boss) world_boss(w, j->seed, j->np, j->bp, j->bosspol);
    else world_mobs(w, j->seed, j->kinds, j->nk, j->bp, j->mobpol);
    world_run(w);
    j->res = w->res;
    memset(j->dmg_by, 0, sizeof j->dmg_by);
    j->dealt = 0;
    for (int i = 0; i < w->np; i++) {
        for (int k = 0; k < A_NATK + 2; k++) j->dmg_by[k] += w->p[i].dmg_from[k];
        j->dealt += w->p[i].dmg_dealt;
    }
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

// ---------------- hall of fame (learned players) ----------------
#define HOF_MAX 8
typedef struct { float v[BP_N]; float score; } HofEntry;
typedef struct { HofEntry e[HOF_MAX]; int n; } Hof;

static void hof_add(Hof *h, const float *v, float score) {
    int slot = h->n;
    if (h->n >= HOF_MAX) {
        slot = 0;
        for (int i = 1; i < h->n; i++) if (h->e[i].score < h->e[slot].score) slot = i;
        if (h->e[slot].score > score) return;
    } else h->n++;
    memcpy(h->e[slot].v, v, sizeof(float) * BP_N);
    h->e[slot].score = score;
}
static void hof_save(const char *fn, const Hof *h) {
    FILE *f = fopen(fn, "w");
    fprintf(f, "%d\n", h->n);
    for (int i = 0; i < h->n; i++) {
        fprintf(f, "%.4f", h->e[i].score);
        for (int k = 0; k < BP_N; k++) fprintf(f, " %.4f", h->e[i].v[k]);
        fprintf(f, "\n");
    }
    fclose(f);
}
static void hof_load(const char *fn, Hof *h) {
    FILE *f = fopen(fn, "r");
    h->n = 0;
    if (!f) return;
    int n;
    if (fscanf(f, "%d", &n) != 1) { fclose(f); return; }
    for (int i = 0; i < n && i < HOF_MAX; i++) {
        if (fscanf(f, "%f", &h->e[i].score) != 1) break;
        for (int k = 0; k < BP_N; k++) if (fscanf(f, "%f", &h->e[i].v[k]) != 1) break;
        h->n++;
    }
    fclose(f);
}

static void expert_vec(float *v) {
    BotParams b; bot_preset(&b, 2);
    float *f = (float *)&b;
    for (int i = 0; i < BP_N; i++) {
        float x = f[i];
        if (i == 3) x = (x - 0.6f) / 0.4f;
        if (i == 5) x = (x - 1) / 7;
        x = x < 0.03f ? 0.03f : (x > 0.97f ? 0.97f : x);
        v[i] = logf(x / (1 - x));
    }
}

// ---------------- scoring ----------------
static const int MIXES[4][3] = {{K_SHOVER, K_ARCHER, K_WATCHER}, {K_SHOVER, K_ARCHER, K_CHARGER},
                                {K_SHOVER, K_WATCHER, K_CHARGER}, {K_ARCHER, K_WATCHER, K_CHARGER}};

static float boss_fight_score(const Job *j) {
    const Result *r = &j->res;
    float hpf = 0;
    for (int i = 0; i < j->np; i++) hpf += r->end_hp[i] / 20;
    hpf /= j->np;
    float s = 0.5f * (1 - hpf);
    if (r->winner == 0) s += 1.0f;
    s += 0.4f * (r->boss_hp_frac - CFG.boss_quit_frac) / (1 - CFG.boss_quit_frac);
    if (r->winner == 2) s -= 0.5f;   // timeouts are a failure (no stalling)
    return s;
}
static float mob_fight_score(const Job *j) {
    const Result *r = &j->res;
    float s = 0.5f * (1 - r->end_hp[0] / 20);
    if (r->winner == 0) s += 1.0f;
    s += 0.05f * r->void_events;
    s += 0.1f * (1.0f - (float)r->mobs_killed / j->nk);
    return s;
}

// ---------------- ES core ----------------
typedef struct { float *m, *v; int n, t; } Adam;
static void adam_init(Adam *a, int n) { a->n = n; a->t = 0; a->m = calloc(n, 4); a->v = calloc(n, 4); }
static void adam_step(Adam *a, float *theta, const float *grad, float lr) {
    a->t++;
    float b1 = 0.9f, b2 = 0.999f;
    for (int i = 0; i < a->n; i++) {
        a->m[i] = b1 * a->m[i] + (1 - b1) * grad[i];
        a->v[i] = b2 * a->v[i] + (1 - b2) * grad[i] * grad[i];
        float mh = a->m[i] / (1 - powf(b1, a->t)), vh = a->v[i] / (1 - powf(b2, a->t));
        theta[i] += lr * mh / (sqrtf(vh) + 1e-8f);
    }
}
static void centered_ranks(const float *f, float *out, int n) {
    for (int i = 0; i < n; i++) {
        int rank = 0;
        for (int k = 0; k < n; k++) if (f[k] < f[i] || (f[k] == f[i] && k < i)) rank++;
        out[i] = (float)rank / (n - 1) - 0.5f;
    }
}

// Opponent list for one boss-training generation
typedef struct { BotParams bp[MAXP]; int np; } Opp;
static int boss_opponents(Opp *o, const Hof *h, Rng *r) {
    int n = 0;
    BotParams ex, in; bot_preset(&ex, 2); bot_preset(&in, 1);
    for (int i = 0; i < 10; i++) { o[n].np = 1; o[n].bp[0] = ex; n++; }
    for (int i = 0; i < 3; i++) { o[n].np = 1; o[n].bp[0] = in; n++; }
    for (int i = 0; i < 3; i++) { o[n].np = 2; o[n].bp[0] = ex; o[n].bp[1] = ex; n++; }
    for (int i = 0; i < 8; i++) {
        o[n].np = 1;
        if (h->n) bot_from_vec(&o[n].bp[0], h->e[rng_i(r, h->n)].v); else o[n].bp[0] = ex;
        n++;
    }
    return n;
}

static void boss_eval_line(const Policy *bp_, int skill, int n, uint64_t seed0, int np, float *win, float *mins, float *hp, float *timeout, int *uses);

// learned-player ES vs a fixed boss (or mob set)
static void train_player(float *best_v, const Policy *boss, Policy *const *mobs, int gens, uint64_t seedbase, float *out_win) {
    int n = BP_N, P = 24, M = 16;
    float theta[BP_N]; memcpy(theta, best_v, sizeof theta);
    Adam ad; adam_init(&ad, n);
    Rng r = {seedbase * 7 + 3};
    float *eps = malloc(sizeof(float) * P / 2 * n);
    Job *jobs = calloc(P * M, sizeof(Job));
    float fit[64], rk[64], grad[BP_N];
    for (int g = 0; g < gens; g++) {
        for (int k = 0; k < P / 2 * n; k++) eps[k] = rng_n(&r);
        for (int c = 0; c < P; c++) {
            float v[BP_N];
            for (int i = 0; i < n; i++) v[i] = theta[i] + 0.5f * (c & 1 ? -1 : 1) * eps[(c / 2) * n + i];
            for (int f = 0; f < M; f++) {
                Job *j = &jobs[c * M + f];
                memset(j, 0, sizeof *j);
                j->seed = seedbase + g * 1000 + f;
                j->np = 1; bot_from_vec(&j->bp[0], v);
                if (boss) { j->boss = 1; j->bosspol = boss; }
                else { j->boss = 0; for (int k = 0; k < 4; k++) j->mobpol[k] = mobs[k]; j->nk = 3; memcpy(j->kinds, MIXES[f % 4], sizeof j->kinds); }
            }
        }
        run_jobs(jobs, P * M);
        for (int c = 0; c < P; c++) {
            float s = 0;
            for (int f = 0; f < M; f++) {
                Job *j = &jobs[c * M + f];
                s += (j->res.winner != 0 ? 1.0f : 0) + 0.3f * j->res.end_hp[0] / 20;
                if (boss) s += 0.3f * (1 - j->res.boss_hp_frac);
            }
            fit[c] = s / M;
        }
        centered_ranks(fit, rk, P);
        memset(grad, 0, sizeof grad);
        for (int c = 0; c < P; c++)
            for (int i = 0; i < n; i++) grad[i] += rk[c] * (c & 1 ? -1 : 1) * eps[(c / 2) * n + i] / (P * 0.5f);
        adam_step(&ad, theta, grad, 0.15f);
    }
    // evaluate final
    int E = 96; float wins = 0;
    Job *ej = calloc(E, sizeof(Job));
    for (int f = 0; f < E; f++) {
        Job *j = &ej[f];
        j->seed = seedbase + 500000 + f; j->np = 1; bot_from_vec(&j->bp[0], theta);
        if (boss) { j->boss = 1; j->bosspol = boss; }
        else { for (int k = 0; k < 4; k++) j->mobpol[k] = mobs[k]; j->nk = 3; memcpy(j->kinds, MIXES[f % 4], sizeof j->kinds); }
    }
    run_jobs(ej, E);
    for (int f = 0; f < E; f++) wins += ej[f].res.winner != 0;
    *out_win = wins / E;
    memcpy(best_v, theta, sizeof theta);
    free(ej); free(eps); free(jobs); free(ad.m); free(ad.v);
}

static void train_boss(int type, int gens, const char *out, const char *init) {
    Rng r = {12345 + type};
    Policy center;
    if (init) load_pols(init, &center, 1); else policy_init(&center, type, K_BOSS, &r);
    if (init && center.type != type) { fprintf(stderr, "init type mismatch\n"); exit(1); }
    int n = genome_len(&center, K_BOSS);
    float *theta = malloc(sizeof(float) * n), *grad = malloc(sizeof(float) * n);
    policy_to_genome(&center, K_BOSS, theta);
    Adam ad; adam_init(&ad, n);
    int P = 40;
    float sigma = type == AI_MLP ? 10 : 8, lr = type == AI_MLP ? 1.5f : 1.2f;
    float *eps = malloc(sizeof(float) * P / 2 * n);
    Policy *cand = malloc(sizeof(Policy) * P);
    Opp opp[32];
    Hof hof; char hoffn[512]; snprintf(hoffn, sizeof hoffn, "%s.hof", out);
    hof_load(hoffn, &hof);
    float pv[BP_N]; expert_vec(pv);
    float fit[64], rk[64];
    char curvefn[512]; snprintf(curvefn, sizeof curvefn, "%s.curve.csv", out);
    FILE *cf = fopen(curvefn, init ? "a" : "w");
    if (!init) fprintf(cf, "gen,fitness,expert_win,inter_win,novice_win,expert_minutes,hof_n,hof_best_win\n");
    time_t t0 = time(0);
    for (int g = 0; g < gens; g++) {
        int no = boss_opponents(opp, &hof, &r);
        for (int k = 0; k < P / 2 * n; k++) eps[k] = rng_n(&r);
        Job *jobs = calloc(P * no, sizeof(Job));
        for (int c = 0; c < P; c++) {
            float *gv = malloc(sizeof(float) * n);
            for (int i = 0; i < n; i++) gv[i] = theta[i] + sigma * (c & 1 ? -1 : 1) * eps[(c / 2) * n + i];
            cand[c] = center;
            genome_to_policy(gv, &cand[c], K_BOSS);
            free(gv);
            for (int f = 0; f < no; f++) {
                Job *j = &jobs[c * no + f];
                j->boss = 1; j->seed = (uint64_t)g * 1000 + f; j->np = opp[f].np;
                memcpy(j->bp, opp[f].bp, sizeof j->bp); j->bosspol = &cand[c];
            }
        }
        run_jobs(jobs, P * no);
        for (int c = 0; c < P; c++) {
            float s = 0; int uses[A_NATK] = {0}, tot = 0;
            for (int f = 0; f < no; f++) {
                Job *j = &jobs[c * no + f];
                float w8 = j->np == 2 ? 1.0f : 1.0f;
                s += w8 * boss_fight_score(j);
                for (int a = A_GUST; a <= A_INHALE; a++) { uses[a] += j->res.atk_uses[a]; tot += j->res.atk_uses[a]; }
            }
            s /= no;
            int mx = 0, ndiff = 0;
            for (int a = A_GUST; a <= A_INHALE; a++) { if (uses[a] > mx) mx = uses[a]; if (uses[a] * 25 >= tot) ndiff++; }
            float share = tot ? (float)mx / tot : 1;
            if (share > 0.42f) s -= 3 * (share - 0.42f);
            s -= 0.1f * (5 - ndiff);
            fit[c] = s;
        }
        free(jobs);
        centered_ranks(fit, rk, P);
        memset(grad, 0, sizeof(float) * n);
        for (int c = 0; c < P; c++)
            for (int i = 0; i < n; i++) grad[i] += rk[c] * (c & 1 ? -1 : 1) * eps[(c / 2) * n + i] / (P * 0.5f);
        adam_step(&ad, theta, grad, lr);
        for (int i = 0; i < n; i++) theta[i] = theta[i] > 127 ? 127 : (theta[i] < -127 ? -127 : theta[i]);
        genome_to_policy(theta, &center, K_BOSS);

        // co-evolution: grow a learned player against the current boss
        if ((g + 1) % 25 == 0) {
            float win;
            float v[BP_N];
            if (hof.n && rng_f(&r) < 0.5f) memcpy(v, hof.e[rng_i(&r, hof.n)].v, sizeof v); else memcpy(v, pv, sizeof v);
            train_player(v, &center, 0, 12, 300000 + g * 50, &win);
            hof_add(&hof, v, win);
            // rescore hall of fame against the current boss
            for (int k = 0; k < hof.n; k++) {
                Job jj[48]; memset(jj, 0, sizeof jj);
                for (int f = 0; f < 48; f++) { jj[f].boss = 1; jj[f].seed = 400000 + g * 100 + f; jj[f].np = 1; bot_from_vec(&jj[f].bp[0], hof.e[k].v); jj[f].bosspol = &center; }
                run_jobs(jj, 48);
                float wv = 0; for (int f = 0; f < 48; f++) wv += jj[f].res.winner != 0;
                hof.e[k].score = wv / 48;
            }
            hof_save(hoffn, &hof);
            fprintf(stderr, "  [coevo] learned player win %.2f, hof %d\n", win, hof.n);
        }
        if (g % 10 == 0 || g == gens - 1) {
            float we, wi, wn, mins, hp, to; int uses[A_NATK];
            boss_eval_line(&center, 2, 120, 900000, 1, &we, &mins, &hp, &to, uses);
            boss_eval_line(&center, 1, 80, 910000, 1, &wi, &mins, &hp, &to, uses);
            boss_eval_line(&center, 0, 60, 920000, 1, &wn, &mins, &hp, &to, uses);
            float hb = 0; for (int k = 0; k < hof.n; k++) if (hof.e[k].score > hb) hb = hof.e[k].score;
            float bf = -1e9; for (int c = 0; c < P; c++) if (fit[c] > bf) bf = fit[c];
            boss_eval_line(&center, 2, 120, 900000, 1, &we, &mins, &hp, &to, uses);
            fprintf(cf, "%d,%.4f,%.3f,%.3f,%.3f,%.2f,%d,%.3f\n", g, bf, we, wi, wn, mins, hof.n, hb);
            fflush(cf);
            fprintf(stderr, "gen %4d fit %.3f | win%% exp %.2f int %.2f nov %.2f | exp mins %.1f | hof %d best %.2f | %lds\n",
                    g, bf, we, wi, wn, mins, hof.n, hb, (long)(time(0) - t0));
            save_pols(out, &center, 1, 1);
        }
    }
    fclose(cf);
    save_pols(out, &center, 1, 1);
}

static void train_mobs(int type, int gens, const char *out, const char *init) {
    Rng r = {777 + type};
    Policy center[4];
    if (init) load_pols(init, center, 4); else for (int k = 0; k < 4; k++) policy_init(&center[k], type, k, &r);
    int nk[4], off[5] = {0};
    for (int k = 0; k < 4; k++) { nk[k] = genome_len(&center[k], k); off[k + 1] = off[k] + nk[k]; }
    int n = off[4];
    float *theta = malloc(sizeof(float) * n), *grad = malloc(sizeof(float) * n);
    for (int k = 0; k < 4; k++) policy_to_genome(&center[k], k, theta + off[k]);
    Adam ad; adam_init(&ad, n);
    int P = 40;
    float sigma = type == AI_MLP ? 10 : 8, lr = type == AI_MLP ? 1.5f : 1.2f;
    float *eps = malloc(sizeof(float) * P / 2 * n);
    Policy (*cand)[4] = malloc(sizeof(Policy) * 4 * P);
    Hof hof; char hoffn[512]; snprintf(hoffn, sizeof hoffn, "%s.hof", out);
    hof_load(hoffn, &hof);
    float pv[BP_N]; expert_vec(pv);
    float fit[64], rk[64];
    char curvefn[512]; snprintf(curvefn, sizeof curvefn, "%s.curve.csv", out);
    FILE *cf = fopen(curvefn, init ? "a" : "w");
    if (!init) fprintf(cf, "gen,fitness,group_kills_inter,group_kills_expert,single_inter_win,hof_n\n");
    BotParams ex, in; bot_preset(&ex, 2); bot_preset(&in, 1);
    time_t t0 = time(0);
    for (int g = 0; g < gens; g++) {
        int no = 28;
        for (int k = 0; k < P / 2 * n; k++) eps[k] = rng_n(&r);
        Job *jobs = calloc(P * no, sizeof(Job));
        BotParams hb[8];
        for (int f = 0; f < 8; f++) { if (hof.n) bot_from_vec(&hb[f], hof.e[rng_i(&r, hof.n)].v); else hb[f] = ex; }
        for (int c = 0; c < P; c++) {
            float *gv = malloc(sizeof(float) * n);
            for (int i = 0; i < n; i++) gv[i] = theta[i] + sigma * (c & 1 ? -1 : 1) * eps[(c / 2) * n + i];
            for (int k = 0; k < 4; k++) { cand[c][k] = center[k]; genome_to_policy(gv + off[k], &cand[c][k], k); }
            free(gv);
            for (int f = 0; f < no; f++) {
                Job *j = &jobs[c * no + f];
                j->boss = 0; j->seed = (uint64_t)g * 1000 + f; j->np = 1;
                for (int k = 0; k < 4; k++) j->mobpol[k] = &cand[c][k];
                if (f < 8) { j->bp[0] = in; j->nk = 3; memcpy(j->kinds, MIXES[f % 4], sizeof j->kinds); }
                else if (f < 16) { j->bp[0] = ex; j->nk = 3; memcpy(j->kinds, MIXES[f % 4], sizeof j->kinds); }
                else if (f < 24) { j->bp[0] = hb[f - 16]; j->nk = 3; memcpy(j->kinds, MIXES[f % 4], sizeof j->kinds); }
                else { j->bp[0] = in; j->nk = 1; j->kinds[0] = f - 24; }
            }
        }
        run_jobs(jobs, P * no);
        for (int c = 0; c < P; c++) {
            float s = 0;
            for (int f = 0; f < no; f++) s += mob_fight_score(&jobs[c * no + f]);
            fit[c] = s / no;
        }
        free(jobs);
        centered_ranks(fit, rk, P);
        memset(grad, 0, sizeof(float) * n);
        for (int c = 0; c < P; c++)
            for (int i = 0; i < n; i++) grad[i] += rk[c] * (c & 1 ? -1 : 1) * eps[(c / 2) * n + i] / (P * 0.5f);
        adam_step(&ad, theta, grad, lr);
        for (int i = 0; i < n; i++) theta[i] = theta[i] > 127 ? 127 : (theta[i] < -127 ? -127 : theta[i]);
        for (int k = 0; k < 4; k++) genome_to_policy(theta + off[k], &center[k], k);
        Policy *cp[4] = {&center[0], &center[1], &center[2], &center[3]};
        if ((g + 1) % 25 == 0) {
            float win, v[BP_N];
            if (hof.n && rng_f(&r) < 0.5f) memcpy(v, hof.e[rng_i(&r, hof.n)].v, sizeof v); else memcpy(v, pv, sizeof v);
            train_player(v, 0, cp, 12, 600000 + g * 50, &win);
            hof_add(&hof, v, win);
            hof_save(hoffn, &hof);
            fprintf(stderr, "  [coevo] learned player survive %.2f, hof %d\n", win, hof.n);
        }
        if (g % 10 == 0 || g == gens - 1) {
            int E = 120;
            Job *ej = calloc(E * 3, sizeof(Job));
            for (int f = 0; f < E * 3; f++) {
                Job *j = &ej[f];
                j->seed = 950000 + f; j->np = 1;
                for (int k = 0; k < 4; k++) j->mobpol[k] = cp[k];
                if (f < 2 * E) { j->bp[0] = f < E ? in : ex; j->nk = 3; memcpy(j->kinds, MIXES[f % 4], sizeof j->kinds); }
                else { j->bp[0] = in; j->nk = 1; j->kinds[0] = f % 4; }
            }
            run_jobs(ej, E * 3);
            float ki = 0, ke = 0, sw = 0;
            for (int f = 0; f < E; f++) ki += ej[f].res.winner == 0;
            for (int f = E; f < 2 * E; f++) ke += ej[f].res.winner == 0;
            for (int f = 2 * E; f < 3 * E; f++) sw += ej[f].res.winner != 0;
            free(ej);
            float bf = -1e9; for (int c = 0; c < P; c++) if (fit[c] > bf) bf = fit[c];
            fprintf(cf, "%d,%.4f,%.3f,%.3f,%.3f,%d\n", g, bf, ki / E, ke / E, sw / E, hof.n);
            fflush(cf);
            fprintf(stderr, "gen %4d fit %.3f | group kills int %.2f exp %.2f | single int-win %.2f | hof %d | %lds\n",
                    g, bf, ki / E, ke / E, sw / E, hof.n, (long)(time(0) - t0));
            save_pols(out, center, 4, 0);
        }
    }
    fclose(cf);
    save_pols(out, center, 4, 0);
}

// ---------------- evaluation ----------------
static void boss_eval_line(const Policy *bpol, int skill, int n, uint64_t seed0, int np, float *win, float *mins, float *hp, float *timeout, int *uses) {
    Job *jobs = calloc(n, sizeof(Job));
    for (int f = 0; f < n; f++) {
        Job *j = &jobs[f];
        j->boss = 1; j->seed = seed0 + f; j->np = np; j->bosspol = bpol;
        for (int i = 0; i < np; i++) bot_preset(&j->bp[i], skill);
    }
    run_jobs(jobs, n);
    float w = 0, m = 0, h = 0, to = 0; int nw = 0;
    memset(uses, 0, sizeof(int) * A_NATK);
    for (int f = 0; f < n; f++) {
        Job *j = &jobs[f];
        if (j->res.winner == 1) {
            w++; nw++; m += j->res.ticks / (60.0f * TPS);
            for (int i = 0; i < np; i++) h += j->res.end_hp[i] / np;
        }
        if (j->res.winner == 2) to++;
        for (int a = 0; a < A_NATK; a++) uses[a] += j->res.atk_uses[a];
    }
    *win = w / n; *mins = nw ? m / nw : 0; *hp = nw ? h / nw : 0; *timeout = to / n;
    free(jobs);
}

typedef struct {
    int n; float win, mins, hp, timeout, edge_share, avg_void, interrupts, max_idle_s, killed_mobs;
    int uses[A_NATK]; float dmg_by[A_NATK + 2]; float stuns;
} Stats;

static void stats_of(Job *jobs, int n, Stats *s, int boss) {
    memset(s, 0, sizeof *s);
    s->n = n;
    int nw = 0, deaths = 0, edge = 0;
    for (int f = 0; f < n; f++) {
        Job *j = &jobs[f];
        const Result *r = &j->res;
        if (r->winner != 0) {
            s->win++;
            if (r->winner == 1) { nw++; s->mins += r->ticks / (60.0f * TPS); for (int i = 0; i < j->np; i++) s->hp += r->end_hp[i] / j->np; }
        } else deaths++;
        if (r->winner == 2) s->timeout++;
        edge += r->edge_kill;
        s->avg_void += r->void_events;
        s->interrupts += r->interrupts;
        s->stuns += r->boss_stuns;
        s->killed_mobs += r->mobs_killed;
        if (r->max_idle / (float)TPS > s->max_idle_s) s->max_idle_s = r->max_idle / (float)TPS;
        for (int a = 0; a < A_NATK; a++) s->uses[a] += r->atk_uses[a];
        for (int k = 0; k < A_NATK + 2; k++) s->dmg_by[k] += j->dmg_by[k];
    }
    (void)boss;
    if (!boss) { s->win = 0; for (int f = 0; f < n; f++) s->win += jobs[f].res.winner != 0; }
    s->mins = nw ? s->mins / nw : 0; s->hp = nw ? s->hp / nw : 0;
    s->win /= n; s->timeout /= n; s->avg_void /= n; s->interrupts /= n; s->stuns /= n; s->killed_mobs /= n;
    s->edge_share = deaths ? (float)edge / deaths : 0;
}

static const char *SKILL[3] = {"novice", "intermediate", "expert"};
static const char *ATKN[A_NATK] = {"shove", "bolt", "claw", "charge", "gust", "updraft", "dive", "scorch", "inhale"};

static void report_boss(const Policy *bpol, int n, const Hof *hof) {
    printf("\n### Boss (Sky Guardian), held-out seeds %llu+, %d fights per row\n\n", HELDOUT, n);
    printf("| opponent | players | player win %% | timeouts %% | win fight min | end HP of winners | interrupts/fight | boss stuns/fight | void falls/fight |\n");
    printf("|---|---|---|---|---|---|---|---|---|\n");
    int tot_uses[A_NATK] = {0};
    for (int row = 0; row < 6 + (hof && hof->n ? 1 : 0); row++) {
        int np = row >= 3 && row <= 4 ? 2 : 1;
        int skill = row < 3 ? row : (row == 3 ? 2 : (row == 4 ? 1 : 2));
        Job *jobs = calloc(n, sizeof(Job));
        const char *name;
        for (int f = 0; f < n; f++) {
            Job *j = &jobs[f];
            j->boss = 1; j->seed = HELDOUT + row * 100000 + f; j->np = np; j->bosspol = bpol;
            for (int i = 0; i < np; i++) bot_preset(&j->bp[i], skill);
            if (row == 5) { // strongest single learned player from the hall of fame
                int bi = 0;
                if (hof && hof->n) { for (int k = 1; k < hof->n; k++) if (hof->e[k].score > hof->e[bi].score) bi = k; bot_from_vec(&j->bp[0], hof->e[bi].v); }
            }
            if (row == 6) { int k = f % hof->n; bot_from_vec(&j->bp[0], hof->e[k].v); }
        }
        name = row < 3 ? SKILL[skill] : row == 3 ? "2x expert" : row == 4 ? "2x intermediate" : row == 5 ? "best learned player (HoF)" : "HoF mix";
        run_jobs(jobs, n);
        Stats s; stats_of(jobs, n, &s, 1);
        printf("| %s | %d | %.1f | %.1f | %.2f | %.1f / %d | %.2f | %.2f | %.2f |\n", name, np, s.win * 100, s.timeout * 100, s.mins, s.hp, 20,
               s.interrupts, s.stuns, s.avg_void);
        for (int a = 0; a < A_NATK; a++) tot_uses[a] += s.uses[a];
        if (row == 2) {
            int tot = 0; for (int a = A_GUST; a <= A_INHALE; a++) tot += s.uses[a];
            printf("\n_Attack mix vs expert:_ ");
            for (int a = A_GUST; a <= A_INHALE; a++) printf("%s %.0f%%  ", ATKN[a], 100.0f * s.uses[a] / (tot ? tot : 1));
            float dt = 0; for (int k = 0; k < A_NATK + 2; k++) dt += s.dmg_by[k];
            printf("\n\n_Damage taken by expert, by source:_ ");
            for (int k = A_GUST; k < A_NATK + 2; k++) if (s.dmg_by[k] > 0) printf("%s %.0f%%  ", k < A_NATK ? ATKN[k] : (k == A_NATK ? "deck-fall" : "fall"), 100 * s.dmg_by[k] / dt);
            printf("\n\n_Longest gap between boss attacks: %.1f s_\n\n| opponent | players | player win %% | timeouts %% | win fight min | end HP of winners | interrupts/fight | boss stuns/fight | void falls/fight |\n|---|---|---|---|---|---|---|---|---|\n", s.max_idle_s);
        }
        free(jobs);
    }
    int tot = 0; for (int a = A_GUST; a <= A_INHALE; a++) tot += tot_uses[a];
    printf("\n_Attack mix, all rows:_ ");
    for (int a = A_GUST; a <= A_INHALE; a++) printf("%s %.0f%%  ", ATKN[a], 100.0f * tot_uses[a] / (tot ? tot : 1));
    printf("\n");
}

static void report_mobs(Policy *mp, int n, const Hof *hof) {
    Policy *cp[4] = {&mp[0], &mp[1], &mp[2], &mp[3]};
    printf("\n### Ordinary mobs on a night island patch, held-out seeds, %d fights per row\n\n", n);
    printf("| scenario | opponent | player killed %% | edge-kill share of deaths | void falls/fight | player end HP (survivors) | mobs killed/fight | interrupts/fight |\n");
    printf("|---|---|---|---|---|---|---|---|\n");
    for (int scen = 0; scen < 5; scen++) {
        for (int skill = 0; skill < 4; skill++) {
            if (skill == 3 && (!hof || !hof->n)) continue;
            Job *jobs = calloc(n, sizeof(Job));
            for (int f = 0; f < n; f++) {
                Job *j = &jobs[f];
                j->boss = 0; j->seed = HELDOUT + 5000000 + scen * 100000 + skill * 10000 + f; j->np = 1;
                for (int k = 0; k < 4; k++) j->mobpol[k] = cp[k];
                if (skill < 3) bot_preset(&j->bp[0], skill); else bot_from_vec(&j->bp[0], hof->e[f % hof->n].v);
                if (scen == 0) { j->nk = 3; memcpy(j->kinds, MIXES[f % 4], sizeof j->kinds); }
                else { j->nk = 1; j->kinds[0] = scen - 1; }
            }
            run_jobs(jobs, n);
            Stats s; stats_of(jobs, n, &s, 0);
            float hp = 0; int ns = 0;
            for (int f = 0; f < n; f++) if (jobs[f].res.winner != 0) { hp += jobs[f].res.end_hp[0]; ns++; }
            static const char *SC[5] = {"3 mixed mobs", "1 shover", "1 archer", "1 watcher", "1 charger"};
            printf("| %s | %s | %.1f | %.0f%% | %.2f | %.1f | %.2f | %.2f |\n", SC[scen], skill < 3 ? SKILL[skill] : "HoF learned", (1 - s.win) * 100,
                   s.edge_share * 100, s.avg_void, ns ? hp / ns : 0, s.killed_mobs, s.interrupts);
            free(jobs);
        }
    }
}

// ---------------- export ----------------
static void export_header(Policy *boss, Policy *mobs, const char *fn) {
    FILE *f = fopen(fn, "w");
    static const char *NM[5] = {"shover", "archer", "watcher", "charger", "boss"};
    int total = 0;
    fprintf(f, "// Generated by tools/sim (bs export). Do not edit by hand.\n");
    fprintf(f, "// BareSkies mob/boss tactician weights: int8, integer-only inference, no malloc.\n");
    fprintf(f, "// Feature and action definitions: tools/sim/README.md and tools/sim/src/ai.h.\n");
    fprintf(f, "#ifndef BS_AI_WEIGHTS_H\n#define BS_AI_WEIGHTS_H\n#include <stdint.h>\n\n");
    fprintf(f, "#define AI_NF 16\n#define AI_NROW 2\n#define AI_SCORER 0\n#define AI_MLP 1\n\n");
    for (int k = 0; k < 5; k++) {
        Policy *p = k < 4 ? &mobs[k] : boss;
        int na = k < 4 ? MA_N : BA_N, nw = policy_nw(p, na);
        total += nw + NX;
        fprintf(f, "// %s: %s, %d actions, %d hidden, %d weight bytes + %d param bytes\n", NM[k], p->type ? "MLP" : "utility scorer", na, p->nh, nw, NX);
        fprintf(f, "#define AI_%s_TYPE %d\n#define AI_%s_NA %d\n#define AI_%s_NH %d\n", NM[k], p->type, NM[k], na, NM[k], p->nh);
        fprintf(f, "static const int8_t ai_%s_w[%d] = {\n", NM[k], nw);
        for (int i = 0; i < nw; i++) fprintf(f, "%s%4d,%s", i % 16 == 0 ? "    " : "", p->w[i], i % 16 == 15 || i == nw - 1 ? "\n" : "");
        fprintf(f, "};\nstatic const int8_t ai_%s_x[%d] = {", NM[k], NX);
        for (int i = 0; i < NX; i++) fprintf(f, "%d%s", p->x[i], i < NX - 1 ? ", " : "");
        fprintf(f, "};\n\n");
    }
    fprintf(f, "#define AI_TOTAL_BYTES %d\n\n", total);
    fprintf(f,
        "// Returns the chosen action index, or -1 if mask == 0.\n"
        "// type/na/nh/w: one of the tables above. feat[0] must be 127.\n"
        "// rowf[a][0] = 127 if a was the previous action, rowf[a][1] = readiness (0..127); may be 0.\n"
        "static inline int ai_decide(int type, int na, int nh, const int8_t *w, const int8_t feat[AI_NF],\n"
        "                            const int8_t (*rowf)[AI_NROW], uint16_t mask) {\n"
        "    int32_t h[17];\n"
        "    if (type == AI_MLP) {\n"
        "        for (int j = 0; j < nh; j++) {\n"
        "            int32_t s = 0;\n"
        "            for (int i = 0; i < AI_NF; i++) s += (int32_t)w[i] * feat[i];\n"
        "            w += AI_NF;\n"
        "            s >>= 7;\n"
        "            h[j] = s < 0 ? 0 : (s > 127 ? 127 : s);\n"
        "        }\n"
        "        h[nh] = 127;\n"
        "    }\n"
        "    int stride = type == AI_MLP ? nh + 1 : AI_NF;\n"
        "    const int8_t *wr = w + na * stride;\n"
        "    int best = -1; int32_t bests = 0;\n"
        "    for (int a = 0; a < na; a++) {\n"
        "        int32_t s = 0;\n"
        "        const int8_t *row = w + a * stride;\n"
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
static void replay(const char *polfn, int boss, uint64_t seed, int skill) {
    static World w;
    static Policy bp, mp[4];
    BotParams b[2]; bot_preset(&b[0], skill); b[1] = b[0];
    if (boss) { load_pols(polfn, &bp, 1); world_boss(&w, seed, 1, b, &bp); }
    else {
        load_pols(polfn, mp, 4);
        Policy *cp[4] = {&mp[0], &mp[1], &mp[2], &mp[3]};
        int kinds[3] = {MIXES[seed % 4][0], MIXES[seed % 4][1], MIXES[seed % 4][2]};
        world_mobs(&w, seed, kinds, 3, b, cp);
    }
    static const char *ST[5] = {"idle", "WINDUP", "active", "recover", "STUN"};
    static const char MC[5] = {'S', 'A', 'W', 'C', 'B'};
    while (!w.res.done) {
        world_step(&w);
        if (w.tick % 10 == 0) {
            printf("t=%5.1fs  P(%.1f,%.1f) hp %.0f", w.tick / 20.0f, w.p[0].b.x, w.p[0].b.z, w.p[0].hp);
            for (int i = 0; i < w.nm; i++) {
                Mob *m = &w.m[i];
                if (!m->alive) continue;
                printf(" | %c(%.1f,%.1f) hp %.0f %s %s", MC[m->kind], m->b.x, m->b.z, m->hp, ST[m->state],
                       m->state == ST_WINDUP || m->state == ST_ACTIVE ? ATKN[m->atk] : "");
            }
            printf("\n");
            if (w.tick % 40 == 0) {
                char g[GRID][GRID + 1];
                for (int j = 0; j < GRID; j++) {
                    for (int i = 0; i < GRID; i++) {
                        int c = w.ar.cell[i][j];
                        g[j][i] = " .#rTP"[c];
                    }
                    g[j][GRID] = 0;
                }
                for (int i = 0; i < w.nm; i++) if (w.m[i].alive) {
                    int x = (int)floorf(w.m[i].b.x) + GOFF, z = (int)floorf(w.m[i].b.z) + GOFF;
                    if (x >= 0 && z >= 0 && x < GRID && z < GRID) g[z][x] = MC[w.m[i].kind];
                }
                int x = (int)floorf(w.p[0].b.x) + GOFF, z = (int)floorf(w.p[0].b.z) + GOFF;
                if (x >= 0 && z >= 0 && x < GRID && z < GRID) g[z][x] = '@';
                for (int j = 0; j < GRID; j++) { int empty = 1; for (int i = 0; i < GRID; i++) if (g[j][i] != ' ') empty = 0; if (!empty) printf("    %s\n", g[j]); }
            }
        }
    }
    printf("winner %d (1 players, 0 mobs, 2 timeout) at %.1fs\n", w.res.winner, w.res.ticks / 20.0f);
}

int main(int argc, char **argv) {
    cfg_default(&CFG);
    const char *nt = getenv("BS_THREADS");
    if (nt) NTHREADS = atoi(nt);
    // design knob overrides: BS_CFG="boss_hp=300,boss_speed=5"
    const char *ov = getenv("BS_CFG");
    if (ov) {
        char buf[1024]; snprintf(buf, sizeof buf, "%s", ov);
        for (char *tok = strtok(buf, ","); tok; tok = strtok(0, ",")) {
            char *eq = strchr(tok, '=');
            if (!eq) continue;
            *eq = 0; float v = (float)atof(eq + 1);
#define F(name) if (!strcmp(tok, #name)) CFG.name = v;
#define I(name) if (!strcmp(tok, #name)) CFG.name = (int)v;
            F(boss_hp) F(boss_hp_extra) F(boss_speed) F(boss_p2_speed_mult) I(boss_stun) I(boss_immune) I(boss_dive_stun)
            I(boss_inhale_stun) I(boss_updraft_stun) F(boss_dmg_normal_mult) F(boss_dmg_stun_mult)
            F(gust_dmg) F(gust_push) F(updraft_vy) F(dive_dmg) F(scorch_dmg) F(inhale_dmg) F(inhale_pull)
            I(t_gust) I(t_updraft) I(t_dive) I(t_scorch) I(t_inhale) F(deck_fall_dmg)
            F(hp_shover) F(hp_archer) F(hp_watcher) F(hp_charger) F(dmg_shove) F(dmg_bolt) F(dmg_claw) F(dmg_charge)
            F(shove_kb) F(charge_kb) I(t_shove) I(t_bolt) I(t_claw) I(t_charge) I(mob_stun)
            F(mob_kb_mult) F(watch_obs_mult) F(boss_leash) F(boss_dmg_mult) F(mob_dmg_mult) I(rec_gust) I(rec_updraft) I(rec_dive) I(rec_scorch) I(rec_inhale) I(boss_immune) F(spd_shover) F(spd_archer) F(spd_watcher) F(spd_charger) F(charge_speed) F(sword_dmg) I(regen_ticks)
#undef F
#undef I
        }
    }
    if (argc < 2) { fprintf(stderr, "usage: see header of train.c\n"); return 1; }
    const char *cmd = argv[1];
    if (!strcmp(cmd, "train-boss") && argc >= 5) {
        train_boss(!strcmp(argv[2], "mlp"), atoi(argv[3]), argv[4], argc > 5 ? argv[5] : 0);
    } else if (!strcmp(cmd, "train-mobs") && argc >= 5) {
        train_mobs(!strcmp(argv[2], "mlp"), atoi(argv[3]), argv[4], argc > 5 ? argv[5] : 0);
    } else if (!strcmp(cmd, "init") && argc >= 4) {
        // write a hand-made starting policy file: bs init <scorer|mlp> <boss|mobs> <out>
        Rng r = {1};
        int type = !strcmp(argv[2], "mlp");
        if (!strcmp(argv[3], "boss")) { Policy p; policy_init(&p, type, K_BOSS, &r); save_pols(argv[4], &p, 1, 1); }
        else { Policy p[4]; for (int k = 0; k < 4; k++) policy_init(&p[k], type, k, &r); save_pols(argv[4], p, 4, 0); }
    } else if (!strcmp(cmd, "report") && argc >= 4) {
        Policy b, m[4]; int n = argc > 4 ? atoi(argv[4]) : 400;
        load_pols(argv[2], &b, 1); load_pols(argv[3], m, 4);
        Hof hb, hm; char fn[512];
        snprintf(fn, sizeof fn, "%s.hof", argv[2]); hof_load(fn, &hb);
        snprintf(fn, sizeof fn, "%s.hof", argv[3]); hof_load(fn, &hm);
        report_boss(&b, n, &hb);
        report_mobs(m, n, &hm);
    } else if (!strcmp(cmd, "report-boss") && argc >= 3) {
        Policy b; int n = argc > 3 ? atoi(argv[3]) : 400; load_pols(argv[2], &b, 1);
        Hof hb; char fn[512]; snprintf(fn, sizeof fn, "%s.hof", argv[2]); hof_load(fn, &hb);
        report_boss(&b, n, &hb);
    } else if (!strcmp(cmd, "report-mobs") && argc >= 3) {
        Policy m[4]; int n = argc > 3 ? atoi(argv[3]) : 400; load_pols(argv[2], m, 4);
        Hof hm; char fn[512]; snprintf(fn, sizeof fn, "%s.hof", argv[2]); hof_load(fn, &hm);
        report_mobs(m, n, &hm);
    } else if (!strcmp(cmd, "export") && argc >= 5) {
        Policy b, m[4]; load_pols(argv[2], &b, 1); load_pols(argv[3], m, 4);
        export_header(&b, m, argv[4]);
    } else if (!strcmp(cmd, "replay") && argc >= 6) {
        replay(argv[2], !strcmp(argv[3], "boss"), strtoull(argv[4], 0, 10), atoi(argv[5]));
    } else { fprintf(stderr, "bad command\n"); return 1; }
    return 0;
}
