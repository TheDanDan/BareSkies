// BareSkies headless combat simulator v2 ("The Relief Watch"). Host only.
// Numbers come from mob_tune.h; rules that the firmware must add are switchable here so the
// cheese suite can show each exploit with the rule off and its fix with the rule on.
#ifndef BS_SIM_H
#define BS_SIM_H
#include <stdint.h>
#include <math.h>
#include "ai.h"
#include "mob_tune.h"

#define TPS 20
#define GRID 48
#define GOFF 24
#define MAXP 4
#define MAXM 8
#define MAXPROJ 24
#define TGT_WICK 100   // swing targets: mob index, TGT_WICK, TGT_AIR (whiff), -1 none
#define TGT_AIR 99
enum { EDIT_NONE, EDIT_PILLAR, EDIT_DIG, EDIT_BOX, EDIT_WALL };

// ---------- rng ----------
typedef struct { uint64_t s; } Rng;
static inline uint64_t rng_next(Rng *r) {
    uint64_t z = (r->s += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}
static inline float rng_f(Rng *r) { return (float)(rng_next(r) >> 40) * (1.0f / 16777216.0f); }
static inline int rng_i(Rng *r, int n) { return n > 0 ? (int)(rng_next(r) % (uint64_t)n) : 0; }
static inline float rng_n(Rng *r) { return (rng_f(r) + rng_f(r) + rng_f(r) + rng_f(r) - 2.0f) * 1.732f; }

// ---------- arena (2.5D voxel columns) ----------
enum { C_VOID, C_FLOOR, C_LIP, C_PILLAR, C_TREE, C_ROCK, C_PLACED };
enum { AR_ISLAND, AR_DECK };
typedef struct {
    int type;
    uint8_t cell[GRID][GRID];
    int8_t top[GRID][GRID];    // solid from below up to this height (floor surface = 0)
    int8_t roof[GRID][GRID];   // 0 = none, else bottom y of a 1-block overhead (placed) block
    float edge[GRID][GRID];    // distance to the nearest void cell
    float inx[GRID][GRID], inz[GRID][GRID];
    int edits_tried, edits_refused;
    uint8_t bell_used;         // deck: bit per pillar bell, reset each phase
} Arena;

// ---------- rules (1 = the design's fix is active) ----------
typedef struct {
    int edit_lock;        // deck/stair refuse place and mine
    int dmg_windows;      // "armor": Keel Ram and airborne Skyfall deflect hits (off = they take damage)
    int parry_forfeit;    // (v2 only, unused in v3)
    int anchor_limit;     // Hook anchors only deck floor and pillar faces up to +2 in the arena
    int skycatch_off;     // no sky-catch Hook in the arena
    int pending_hits;     // a wind-up running when you left still hits you
    int landing_return;   // void return to the farthest inner landing, 4 HP, shield (S2 E5 fix)
    int health_persist;   // relog keeps health; disconnect counts as a death (S2 E3 fix)
    int fight_lock;       // /gamemode etc. refused during an attempt (S2 E2 fix)
    int roster_fixed;     // roster snapshot; late joiners never count; HP never shrinks
    int no_regen;         // no passive regen in Wick phases 1-2
    int counted_gate;     // 12 t counted-hit gate for every target
    int caulker_invuln;   // Caulker invulnerable while watched
    int stoker_puff;      // Stoker punishes hugging
    int deckhand_gaff;    // Deckhand pulls elevated players
    int mob_disengage;    // stall -> home -> despawn
    int pressure_nostag;  // a Caulker lunge forced by prolonged staring can't be staggered (look away to get a stagger)
} Rules;

// ---------- design knobs the trainer may tune ----------
typedef struct {
    int wk_hp_base, wk_hp_per, wk_idle_p1, wk_idle_p2, wk_idle_p3, wk_opening;
    int hug_t;            // Shove hug-meter threshold
    int gust_n;           // charges per Gust Burst (solo)
    int p3_tell;          // phase 3 tell length, percent of the phase 1-2 tells
    int gust_bag;         // Gust Bursts per shuffle bag (every other move: 1)
    int gust_fan;         // percent of the launch fan (0 = every charge launched straight at the target)
    int soup_credits;     // per attempt
    int idle_group_pct;
    int hook_cd;          // Hook cooldown on the deck (ticks; 0 = 60)
    int group_extra;      // 1 = in groups Gale/Updraft also mark (n/2) more roster members   // IDLE shrinks with roster size: idle * 100 / (100 + (n-1) * pct)
    int weapon;           // player damage per counted hit (iron 6, Blade 9)
    int fight_ticks_mobs, fight_ticks_wick;
    int max_attempts, reclimb_ticks;   // attempts with phase checkpoints; time to climb back
} Knobs;

typedef struct { Rules r; Knobs k; } Cfg;
extern Cfg CFG;
void cfg_default(Cfg *c);

// ---------- policies (learned parts) ----------
#define WMAX 480
#define NX 8
typedef struct { int type, nh; int8_t w[WMAX]; int8_t x[NX]; } Policy;
// Wick: w[0..63] = 8 actions x 8 features (scorer, clamped -16..15), w[64..71] = glide-point scorer.
#define WK_NA 8
#define WK_NW (WK_NA * 8 + 8)
static inline int wick_glide_off(const Policy *p) { return p->type == AI_MLP ? ai_weight_count(AI_MLP, 1, p->nh) : WK_NA * 8; }

// ---------- entities ----------
typedef struct { float x, y, z, vx, vy, vz, yaw, peak; int ground; } Body;

enum { K_DECKHAND, K_CAULKER, K_BOLTER, K_STOKER, K_NKIND };
enum { MS_SEEK, MS_TELL, MS_ACTIVE, MS_RECOVER, MS_STUN, MS_HOME,
       MS_FROZEN, MS_GRACE, MS_OPEN, MS_DORMANT, MS_PRESSURE, MS_VENT };
enum { A_SHOVE, A_GAFF, A_LUNGE, A_CHARGE, A_GORE, A_VOLLEY, A_PUFF,
       A_GUST, A_SHOVE_W, A_LINE, A_RING, A_RAM, A_UNDERTOW, A_SKYFALL, A_PINWHEEL, A_NATK };
#define A_WK0 A_GUST
#define SRC_VOID A_NATK
#define SRC_FALL (A_NATK + 1)
#define SRC_RETURN (A_NATK + 2)
#define NSRC (A_NATK + 3)

typedef struct {
    int alive, kind;
    Body b;
    float hp, maxhp, r, h;
    int state, timer, atk, seq, wind_start, wind_len, wind_done;
    float lx, lz, ldx, ldz;       // locked point / direction
    int target, ready[2];         // per-attack ready ticks
    int immune_until, stall, best_d10, last_attack;
    float home_x, home_z;
    int action, decide_at, prev_act;
    int hitmask, atk_slot, dormant_next, unstag;
    int charge_left; float travelled;
    int watched, watched_for, grace_until;
    uint8_t prox[80]; int prox_n;  // Stoker: per-tick proximity of its target
    int gaff_hold;
    int volley_left, volley_next;
    int hop_left; float hopx, hopz;
    int kb_left; float kbx, kbz;
    int void_death;
} Mob;

typedef struct {
    float react, react_jit, miss, dodge, margin, stagger, parry, early_swing, cover, scorch_in,
          updraft_in, bell_bait, hook_dodge, skycatch, soup_hp, greed, edge_care, panic, watch, smart,
          hug_aware, jump, strafe, punish, armor_swing;
} BotParams;
#define BP_N 25

typedef struct {
    int seen_seq[MAXM + 1], notice[MAXM + 1], rt[MAXM + 1];
    uint8_t will[MAXM + 1], plan[MAXM + 1];
    int side[MAXM + 1];
    int focus, refocus_at, strafe_dir, strafe_flip_at, panic_until;
    float panic_dx, panic_dz;
    int look_until, look_mob;
    float in_dx, in_dz, in_yaw; int in_sprint, in_jump, in_swing, in_hook, in_eat, in_edit, in_retreat, in_relog, in_creative;
    float hook_tx, hook_ty, hook_tz;
    int sky_at, sky_will, cstate;
    int jump_at, proj_seen[MAXPROJ], proj_will[MAXPROJ], hug_est, out_until, side_seq, side_val;
} BotState;

enum { STRAT_HONEST, STRAT_PILLAR_UP, STRAT_DIG_DOWN, STRAT_BOX, STRAT_WALL, STRAT_VOID_HOP, STRAT_HOOK_PERCH,
       STRAT_HOOK_DODGE, STRAT_RESET_HEAL, STRAT_SUICIDE, STRAT_RELOG, STRAT_AUTOCLICK, STRAT_PARRY_SPAM,
       STRAT_CAMP, STRAT_CREATIVE, STRAT_IDLE_ALT, STRAT_LATE_JOIN, STRAT_STARE, STRAT_HUG, STRAT_LEDGE, STRAT_NSTRAT, STRAT_TEST_STRAFE };

typedef struct {
    int present, alive, roster, out_until_phase, idle;
    float hp;
    Body b;
    int last_counted, last_swing, swings;
    int iframe_until, kb_gate_until, shield_until, inactive_until;
    int kb_left; float kbx, kbz;
    int lift_t;                    // Updraft lift/descent ticks remaining
    int hook_ready, hook_left; float hook_x, hook_y, hook_z; int skycatch_ready;
    float last_gx, last_gy, last_gz;
    int soup_credits, soup_ready, eat_until;
    int void_streak;
    int creative;
    int exited; float ex, ey, ez;  // pose kept for pending hits after leaving the volume
    float act_x, act_z; int act_tick, last_active;
    int hug, away, perch, void_tick, wind_iframe_until;
    int strat;
    int lifted, lift_hit, exited_seq, dead_at, present_ok, pending_heal, retreat_t, relog_at, was_roster;
    float hp_at_death, safe_x, safe_z;
    BotParams bp;
    BotState s;
    // stats
    float dmg_from[NSRC], dealt;
    int counted, staggers, parries, soups, deaths, falls, skycatches;
} Player;

typedef struct { int alive; float x, y, z, vx, vy, vz; int ttl, owner; float ox, oz; int kind, target, home, born; } Proj;   // kind 1 = Wick wind charge

// Wick (v3)
enum { WS_IDLE, WS_WIND, WS_RESOLVE, WS_RECOVER, WS_STUN, WS_TRANSITION };
enum { WA_GUST, WA_SHOVE, WA_LINE, WA_RING, WA_RAM, WA_UNDERTOW, WA_SKYFALL, WA_PINWHEEL, WA_N };
typedef struct {
    int active;
    float hp, maxhp;
    int phase;
    Body b;
    int state, timer, act, seq, wind_start, wind_len, res_len, bonus;   // bonus: x1.5 damage window
    float px, pz, py, dirx, dirz, gx, gz;
    int target, last_target, same_target;
    uint8_t bag[WA_N]; int last_draw;
    int age[WA_N];
    int hitmask, hitbeat;
    int override_act, override_tgt, chain_shove;
    int dmg_ring[100];
    int roster_n;
    int nl; float lx[MAXP], lz[MAXP], ldx[MAXP], ldz[MAXP];  // Pressure Line: one per marked player
    int shots_left, shot_next, shot_rr;
    float sx, sz, sy, ring_r, pin_a;
    int forced, last_was_override;
    // stats
    int uses[WA_N], stuns_ram, stuns_bell, stuns_sky, overrides, deflects;
} Wick;

typedef struct {
    int done, winner;       // 1 players reached the goal, 0 players lost, 2 timeout
    int ticks;
    float end_hp[MAXP];
    int edge_kill, void_events, deaths, mob_void_deaths, mobs_killed, mobs_despawned;
    int telegraph_violations;
    float wick_frac;
    int phase_reached, attempts;
    int uses[A_NATK];
    int staggers, clangs, first_win, total_ticks, first_ticks;
    float first_end_hp;
} Result;

typedef struct World {
    Arena ar;
    Player p[MAXP]; int np;
    Mob m[MAXM]; int nm;
    Wick wk;
    Proj pr[MAXPROJ];
    int tick;
    Rng rng;
    const Policy *pol[K_NKIND + 1];   // [K_NKIND] = Wick
    Result res;
    int wick_fight, phase_hi, attempt, tick_offset;
    uint32_t wrng;                    // Wick's xorshift32 (docs: seeded from seed ^ attempt ^ phase)
} World;

// arena
void arena_island(Arena *a, Rng *r);
void arena_deck(Arena *a);
int cell_at(const Arena *a, float x, float z);
float col_top(const Arena *a, float x, float z);
float edge_dist(const Arena *a, float x, float z);
void inland(const Arena *a, float x, float z, float *dx, float *dz);
int ray_clear(const Arena *a, float x0, float y0, float z0, float x1, float y1, float z1);
int edit_cell(World *w, int pi, float x, float z, int dy_top, int roof);

// world
void world_wick(World *w, uint64_t seed, int np, const BotParams *bp, const int *strat, const Policy *wick);
void world_mobs(World *w, uint64_t seed, const int *kinds, int nk, const BotParams *bp, int strat, Policy *const *mobpol);
void world_step(World *w);
void world_run(World *w);

// Wick helpers shared with the bots
int wick_armored(const Wick *k);
int wick_tell_len(const World *w, int act);
int wick_pin_beat(const World *w);
float wick_sky_grow(const World *w);
float wick_ram_speed(const World *w);
int wick_gust_gap(const World *w);
void wick_fire_charge(World *w, int ti);
void wick_force(World *w, int act, int ti);

// bots
void bot_preset(BotParams *bp, int skill);
void bot_think(World *w, int pi);
float dist2d(float ax, float az, float bx, float bz);

#endif
