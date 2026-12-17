// BareSkies combat tunables: "The Relief Watch" (design/A_final.md §8, judge_opus §4, judge_sol §4).
// One table shared by the PC sim and (later) the firmware. Times in ticks (20/s), distances in blocks,
// HP where 20 is a full player. Values marked TUNE are the only ones the trainer may change
// (judge_opus 4.G: HP base and per player, opening length, IDLE length).
#ifndef BS_MOB_TUNE_H
#define BS_MOB_TUNE_H

// ---------- shared ----------
#define T_COUNTED_GATE      12   // >= 12 t between a player's counted hits
#define REACH               3.5f // eye to nearest hitbox point, clear ray
#define T_PLAYER_IFRAMES    16   // vs ordinary mob damage, never extended
#define T_KB_GATE           30   // player knockback at most once per 30 t
#define T_STAGGER           30   // 50 with the Stoked Blade
#define T_STAGGER_BLADE     50
#define T_STAGGER_IMMUNE    60   // hits neither stun nor cancel
#define T_STALL_HOME        60   // no attack, no 1-block gain: walk home
#define T_STALL_DESPAWN     200
#define MAX_TOKENS          2    // mobs winding up against one player at once
#define MAX_HUNTERS         3    // mobs targeting one player
#define DMG_WOOD 3
#define DMG_STONE 4
#define DMG_IRON 6
#define DMG_BLADE 9
#define REGEN_TICKS         80   // outside fights only (no regen in Wick phases 1-2)

// ---------- Deckhand (husk) ----------
#define DH_HP 16
#define DH_SPEED 3.0f
#define DH_AGGRO 16
#define DH_SHOVE_TRIGGER 2.2f
#define DH_SHOVE_WIND 14
#define DH_SHOVE_LOCK 10     // facing locks at t 10
#define DH_SHOVE_RANGE 2.6f  // 90 degree cone
#define DH_SHOVE_DMG 4
#define DH_SHOVE_KB 4.0f
#define DH_SHOVE_REC 20
#define DH_SHOVE_CD 40
#define DH_GAFF_HEIGHT 2.0f  // target feet >= 2 above
#define DH_GAFF_RANGE 6.0f
#define DH_GAFF_HOLD 30
#define DH_GAFF_WIND 24
#define DH_GAFF_DMG 2
#define DH_GAFF_PULL 3.0f
#define DH_GAFF_REC 30
#define DH_GAFF_CD 80
#define DH_PLAYER_KB 2.5f    // knockback a player's hit gives it

// ---------- Caulker (creaking) ----------
#define CK_HP 24
#define CK_SPEED 4.5f
#define CK_AGGRO 20
#define CK_WATCH_RANGE 24
#define CK_WATCH_COS 0.6428f // +-50 degrees
#define CK_WATCH_EVERY 4
#define CK_GRACE 40
#define CK_LUNGE_TRIGGER 3.0f
#define CK_LUNGE_WIND 16
#define CK_LUNGE_DMG 7
#define CK_LUNGE_RANGE 2.6f  // 120 degree cone
#define CK_LUNGE_CD 60
#define CK_OPEN_MISS 40
#define CK_OPEN_STAGGER 60   // 80 with Blade
#define CK_DORMANT 160
#define CK_PRESSURE_WATCH 160
#define CK_PRESSURE_TELL 24
#define CK_PRESSURE_ADV 40

// ---------- Bolter (hoglin) ----------
#define BO_HP 30
#define BO_SPEED 3.5f
#define BO_AGGRO 18
#define BO_CHARGE_MIN 4.0f
#define BO_CHARGE_MAX 14.0f
#define BO_CHARGE_WIND 20
#define BO_CHARGE_LOCK 14
#define BO_CHARGE_SPEED 0.5f // blocks per tick, up to 28 t
#define BO_CHARGE_TICKS 28
#define BO_CHARGE_WIDTH 1.4f
#define BO_CHARGE_DMG 7
#define BO_CHARGE_KB 5.0f
#define BO_SELF_STUN 60
#define BO_CHARGE_REC 30
#define BO_CHARGE_CD 60
#define BO_GORE_RANGE 2.0f
#define BO_GORE_WIND 16
#define BO_GORE_DMG 4
#define BO_GORE_KB 2.0f
#define BO_GORE_REC 15
#define BO_GORE_CD 50
#define BO_PLAYER_KB 1.2f

// ---------- Stoker (blaze) ----------
#define ST_HP 20
#define ST_SPEED 2.5f
#define ST_AGGRO 18
#define ST_HOVER 2.0f
#define ST_VOLLEY_MIN 4.0f
#define ST_VOLLEY_MAX 16.0f
#define ST_VOLLEY_WIND 20
#define ST_VOLLEY_GAP 8
#define ST_BOLT_SPEED 0.6f   // 12 blocks/s
#define ST_BOLT_LIFE 28
#define ST_BOLT_DMG 3
#define ST_DEAD_ZONE 4.0f
#define ST_VENT 50
#define ST_PUFF_NEAR 4.0f
#define ST_PUFF_NEED 50      // of the last 80 t
#define ST_PUFF_WIND 16
#define ST_PUFF_DMG 3
#define ST_PUFF_HOP 6.0f
#define ST_PUFF_REC 20
#define ST_PUFF_CD 100
#define ST_PLAYER_KB 2.5f

// ---------- Wick, the Sky Guardian ----------
#define WK_HP_BASE 720       // TUNE
#define WK_HP_PER 480        // TUNE
#define WK_P2_FRAC 0.60f
#define WK_P3_FRAC 0.20f
#define WK_TRANSITION 40
#define WK_HOVER 4.0f
#define WK_R 0.75f
#define WK_H 3.0f
#define WK_LEASH 14.0f
#define WK_IDLE_P1 30        // TUNE
#define WK_IDLE_P2 20        // TUNE
#define WK_GLIDE 0.3f        // 6 blocks/s
#define WK_GLIDE_DIST 6.0f
#define WK_OPEN_SINK 6
#define WK_OPENING 36        // TUNE
#define WK_OPEN_HITS 2
#define WK_STUN_HITS 5
#define WK_STUN_MULT 1.5f
#define WK_STUN_IMMUNE 120
#define WK_GALE_WIND_P1 26
#define WK_GALE_WIND_P2 22
#define WK_GALE_LEN 32.0f    // judge_sol: extended across the deck
#define WK_GALE_HALF 1.25f
#define WK_GALE_DMG 6
#define WK_GALE_PUSH 0.85f   // per tick for 6 t
#define WK_GALE_PUSH_T 6
#define WK_UPD_WIND_P1 36
#define WK_UPD_WIND_P2 30
#define WK_UPD_R 2.0f
#define WK_UPD_LIFT_T 10
#define WK_UPD_FALL_T 40
#define WK_UPD_DMG 4
#define WK_UPD_STUN 60
#define WK_DIVE_WIND_P1 24
#define WK_DIVE_WIND_P2 20
#define WK_DIVE_TRAVEL 14
#define WK_DIVE_R 1.75f
#define WK_DIVE_DMG 8
#define WK_DIVE_STUN 80
#define WK_DIVE_MOVED 2.0f
#define WK_SCORCH_GLIDE 20
#define WK_SCORCH_TELL 52
#define WK_SCORCH_SAFE 5.0f
#define WK_SCORCH_DMG 8
#define WK_INH_WIND 50
#define WK_INH_PARRY 16
#define WK_INH_PULL 0.08f    // 1.6 blocks/s
#define WK_INH_DMG 8
#define WK_INH_STUN 100
#define WK_HUG_R 5.0f
#define WK_HUG_T 120
#define WK_HUG_CLEAR 40
#define WK_HUG_LIMIT 200
#define WK_PERCH_Y 2.5f
#define WK_PERCH_T 40
#define WK_ELIGIBLE_T 160
#define WK_RETURN_DMG 4
#define WK_RETURN_SHIELD 20
#define WK_SOUP_CREDITS 8    // per attempt (judge_sol)
#define WK_SOUP_CD 400
#define WK_SOUP_HEAL 8
#define WK_SOUP_EAT 32

// ---------- deck ----------
#define DECK_R 16
#define DECK_PILLAR_OFF 7    // 2x2 pillars at (+-7, +-7), height 6
#define DECK_PILLAR_H 6
#define DECK_LANDING_R 12
#define DECK_VOL_R 17.5f
#define DECK_VOL_LO (-2)
#define DECK_VOL_HI 8

#endif
