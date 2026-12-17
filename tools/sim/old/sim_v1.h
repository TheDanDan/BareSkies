// BareSkies headless combat simulator (host only).
#ifndef BS_SIM_H
#define BS_SIM_H
#include <stdint.h>
#include <math.h>
#include "ai.h"

#define TPS 20
#define GRID 48
#define GOFF 24
#define MAXP 2
#define MAXM 4
#define MAXPROJ 8
#define DIVE_LOCK_BEFORE 8   // dive marker locks 0.4 s before the whistle ends

// ---------- rng ----------
typedef struct { uint64_t s; } Rng;
static inline uint64_t rng_next(Rng *r) {
    uint64_t z = (r->s += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}
static inline float rng_f(Rng *r) { return (float)(rng_next(r) >> 40) * (1.0f / 16777216.0f); }
static inline int rng_i(Rng *r, int n) { return (int)(rng_f(r) * n) % (n > 0 ? n : 1); }
static inline float rng_n(Rng *r) { return (rng_f(r) + rng_f(r) + rng_f(r) + rng_f(r) - 2.0f) * 1.732f; }

// ---------- arena ----------
enum { C_VOID, C_FLOOR, C_LIP, C_ROCK, C_TREE, C_PILLAR };
enum { AR_ISLAND, AR_BOSS };
typedef struct {
    int type;
    uint8_t cell[GRID][GRID];
    float edge[GRID][GRID];      // distance (blocks) from cell centre to nearest void cell
    float inx[GRID][GRID], inz[GRID][GRID]; // unit vector pointing inland
} Arena;

// ---------- design knobs (all tunable, reported in RESULTS.md) ----------
typedef struct {
    float boss_hp, boss_hp_extra, boss_speed, boss_p2_speed_mult;
    int boss_stun, boss_inhale_stun, boss_updraft_stun, boss_dive_stun, boss_immune;
    float boss_dmg_normal_mult, boss_dmg_stun_mult, boss_quit_frac;
    float gust_dmg, gust_push, updraft_vy, dive_dmg, scorch_dmg, inhale_dmg, inhale_pull;
    int t_gust, t_updraft, t_dive, t_scorch, t_inhale;
    float deck_fall_dmg;
    // ordinary mobs
    float hp_shover, hp_archer, hp_watcher, hp_charger;
    float dmg_shove, dmg_bolt, dmg_claw, dmg_charge;
    float shove_kb, charge_kb;
    int t_shove, t_bolt, t_claw, t_charge, mob_stun;
    float spd_shover, spd_archer, spd_watcher, spd_charger, charge_speed;
    // player
    float sword_dmg; int sword_cd; int regen_ticks; int fight_ticks_mobs, fight_ticks_boss;
    float mob_kb_mult, watch_obs_mult, boss_leash, boss_dmg_mult, mob_dmg_mult;
    int rec_gust, rec_updraft, rec_dive, rec_scorch, rec_inhale;
} Cfg;
extern Cfg CFG;
void cfg_default(Cfg *c);

// ---------- policies ----------
#define WMAX 480
#define NX 8
typedef struct { int type, nh; int8_t w[WMAX]; int8_t x[NX]; } Policy;
int policy_nw(const Policy *p, int na);

// ---------- bodies / entities ----------
typedef struct { float x, y, z, vx, vy, vz, yaw, peak; int ground; } Body;

enum { K_SHOVER, K_ARCHER, K_WATCHER, K_CHARGER, K_BOSS, K_NKIND };
enum { ST_IDLE, ST_WINDUP, ST_ACTIVE, ST_RECOVER, ST_STUN };
enum { A_SHOVE, A_BOLT, A_CLAW, A_CHARGE, A_GUST, A_UPDRAFT, A_DIVE, A_SCORCH, A_INHALE, A_NATK };

typedef struct {
    int alive, kind;
    Body b;
    float hp, maxhp, r, h;
    int state, st_t, st_len;      // state timer
    int atk, seq;                 // current attack, attack instance counter
    int wind_start, wind_len, wind_done; // windup bookkeeping (wind_done counts progress ticks)
    float ax, az, adx, adz;       // locked aim point / direction
    float sx, sz;                 // dive / charge start
    int target;
    int immune_until;
    int cd_until[BA_N];           // action cooldowns (tick when usable)
    int prev_act, repeat;
    int last_atk_end;
    int hurt_until;
    int action, decide_at;
    int observed;
    int charge_left;
    // stats
    int uses[A_NATK], interrupted, stuns;
} Mob;

typedef struct {
    float react, react_jit, miss, swing_min, dodge, margin, interrupt, crit, sprint_hit,
          strafe, edge_care, panic, pillar, scorch_in, inhale_ctr, aggression, punish,
          watch, smart, archer_pref;
} BotParams;
#define BP_N 20

typedef struct {
    int seen_seq[MAXM], notice[MAXM];
    uint8_t will_dodge[MAXM], will_int[MAXM], will_special[MAXM];
    int rt[MAXM], side[MAXM];
    int dodge_until; float dodge_dx, dodge_dz;
    int panic_until; float panic_dx, panic_dz;
    int look_until, look_mob;
    int focus, refocus_at;
    int strafe_dir, strafe_flip_at;
    int crit_jump;
    // input buffer (latency 1 tick)
    float in_dx, in_dz, in_yaw; int in_sprint, in_jump, in_attack;
    float q_dx, q_dz, q_yaw; int q_sprint, q_jump, q_attack;
} BotState;

typedef struct {
    int alive;
    Body b;
    float hp;
    int since_swing;
    int hurt_until;
    int inactive_until;
    int void_falls;
    float safe_x, safe_z;
    int launched;            // airborne from updraft / big knockback
    int sprinting;
    BotParams bp;
    BotState s;
    // stats
    float dmg_from[A_NATK + 2];  // + void, + fall
    float dmg_dealt;
    int swings, hits, interrupts, last_src;
} Player;

typedef struct { int alive; float x, y, z, vx, vz; int ttl, owner; } Proj;

typedef struct {
    int done, winner;          // winner: 1 = players, 0 = mobs/boss, 2 = timeout (players survive)
    int ticks;
    float end_hp[MAXP];
    int edge_kill;             // a player died to void/deck-fall damage
    int void_events;
    int atk_uses[A_NATK];
    int interrupts, boss_stuns, mob_void_deaths, mobs_killed;
    int telegraph_violations;
    float boss_hp_frac;
    int max_idle;              // longest gap between boss attacks (ticks)
} Result;

typedef struct World {
    Arena ar;
    Player p[MAXP]; int np;
    Mob m[MAXM]; int nm;
    Proj pr[MAXPROJ];
    int tick;
    Rng rng;
    const Policy *pol[K_NKIND];
    Result res;
    int boss_idx;
    int log;                   // replay logging
    void *logf;
} World;

// arena
void arena_island(Arena *a, Rng *r);
void arena_boss(Arena *a);
int cell_at(const Arena *a, float x, float z);
float edge_dist(const Arena *a, float x, float z);
void inland(const Arena *a, float x, float z, float *dx, float *dz);
int los(const Arena *a, float x0, float z0, float x1, float z1);
int pillar_between(const Arena *a, float x0, float z0, float x1, float z1);

// setup
void world_boss(World *w, uint64_t seed, int nplayers, const BotParams *bp, const Policy *boss);
void world_mobs(World *w, uint64_t seed, const int *kinds, int nk, const BotParams *bp, Policy *const *mobpol);
void world_run(World *w);
void world_step(World *w);

// bots
void bot_preset(BotParams *bp, int skill); // 0 novice, 1 intermediate, 2 expert
void bot_from_vec(BotParams *bp, const float *v); // learned player: v in R^BP_N, squashed, physical limits = expert
void bot_think(World *w, int pi);

// helpers used by bots
float player_cd(const Player *p);
int cell_h_blocks_los(int c);
void pillar_hide(const Arena *a, float px, float pz, float bx, float bz, float maxd, float *hx, float *hz, int *ok);
extern const int WIND_LEN_DEFAULT[A_NATK];
int atk_wind_len(int atk);
int mob_wind_left(const World *w, const Mob *m);
float dist2d(float ax, float az, float bx, float bz);

#endif
