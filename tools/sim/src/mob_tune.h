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

// ---------- Wick, the Sky Guardian (v3: arena-chosen kit, owner amendment #3) ----------
// Always hittable except ARMORED moves (Keel Ram tell+charge, Skyfall while airborne) and the phase transition.
// Phase 3 = phase 2 kit with tells and recoveries x0.7 (recovery min 6 t) and the listed speed-ups.
#define WK_HP_BASE 2300      // TUNE (final v3)
#define WK_HP_PER 2700       // TUNE (final v3, per extra roster member)
#define WK_P2_FRAC 0.66f
#define WK_P3_FRAC 0.33f
#define WK_TRANSITION 30     // invulnerable, glides to centre
#define WK_HOVER 2.0f        // feet above floor: in sword reach
#define WK_R 0.75f
#define WK_H 2.5f
#define WK_LEASH 14.0f
#define WK_IDLE_P1 31        // TUNE: gap after a recovery, phase 1/2/3 (final v3)
#define WK_IDLE_P2 26
#define WK_IDLE_P3 21
#define WK_GLIDE 0.20f       // drift speed (a sprint is 0.28)
#define WK_GLIDE_DIST 5.0f
#define WK_STUN_MULT 1.5f    // stuns and the Pinwheel opening: x1.5 damage, floored
#define WK_P3_TELL 80        // percent (kit said 70; at 70 tells drop under human reaction + one step)
#define WK_P3_REC 70
#define WK_P3_REC_MIN 6
// 1 Gust Burst (signature)
#define WK_GUST_TELL 12
#define WK_GUST_N 5
#define WK_GUST_GAP 4        // P3 3
#define WK_GUST_SPEED 0.70f  // blocks per tick
#define WK_GUST_TURN 0.0873f // 5 deg/t
#define WK_GUST_TURN3 0.1047f // P3: 6 deg/t (tuned down from the kit's 7: at 7 even perfect strafing ate 3 of 5)
#define WK_GUST_HOME_T 20
#define WK_GUST_LIFE 40
#define WK_GUST_DMG 1
#define WK_GUST_KB 2.5f
#define WK_GUST_HIT 0.15f   // charge radius, as a vanilla wind charge (+0.3 player)
#define WK_GUST_REC 12
#define WK_GUST_IFRAMES 10  // vanilla hurt i-frames: at most every third charge of a burst can land
#define WK_MAX_CHARGES 10    // live wind charges per boss (2 bursts)
// 2 Shove (anti-hug)
#define WK_SHOVE_TELL 8
#define WK_SHOVE_CHAIN 4     // Undertow follow-up tell
#define WK_SHOVE_R 2.5f
#define WK_SHOVE_DMG 3
#define WK_SHOVE_KB 4.0f
#define WK_SHOVE_REC 10
#define WK_HUG_R 3.0f        // hug meter: +1/t within 3, -2/t outside
#define WK_HUG_T 30          // TUNE: meter value that forces a Shove
// 3 Pressure Line (anti-camp)
#define WK_LINE_TELL 10
#define WK_LINE_LEN 8.0f     // segment centred on the locked point
#define WK_LINE_HALF 0.75f
#define WK_LINE_DMG 2
#define WK_LINE_KB 2.0f
#define WK_LINE_REC 8
// 4 Gale Ring
#define WK_RING_TELL 12
#define WK_RING_IN 3.0f
#define WK_RING_OUT 6.0f
#define WK_RING_DMG 2
#define WK_RING_KB 2.0f
#define WK_RING_REC 10
// 5 Keel Ram (ARMORED)
#define WK_RAM_TELL 16
#define WK_RAM_LEN 10.0f
#define WK_RAM_SPEED 0.6f    // P3 x1.3
#define WK_RAM_HALF 1.05f
#define WK_RAM_DMG 5
#define WK_RAM_KB 6.0f
#define WK_RAM_STUN 30
#define WK_RAM_BELL 50       // ramming a pillar rings its bell: longer stun (once per pillar per phase)
// 6 Undertow (phase 2+)
#define WK_UND_TELL 10
#define WK_UND_R 8.0f
#define WK_UND_PULL 2.5f
#define WK_UND_T 5
#define WK_UND_REC 14
// 7 Skyfall (phase 2+, ARMORED while airborne)
#define WK_SKY_TELL 12
#define WK_SKY_RISE 3.0f
#define WK_SKY_GROW 0.5f     // blocks per tick (1 per 2 t; P3 1 per 1.5 t)
#define WK_SKY_R 6.0f
#define WK_SKY_H 0.9f        // feet below this when the ring passes: hit
#define WK_SKY_DMG 4
#define WK_SKY_KB 3.0f
#define WK_SKY_STUN 20
// 8 Pinwheel (phase 2+)
#define WK_PIN_TELL 20
#define WK_PIN_BEAT 10       // P3 7
#define WK_PIN_BEATS 4
#define WK_PIN_ARM 0.5f      // arm half-width; arms turn 90 deg per beat and strike on the beat
#define WK_PIN_R0 1.2f       // arms span 1.2..5.5
#define WK_PIN_R1 5.5f
#define WK_PIN_H 0.9f
#define WK_PIN_DMG 2
#define WK_PIN_KB 2.0f
#define WK_PIN_OPEN 12
// perch / exits / soup
#define WK_PERCH_Y 2.5f
#define WK_PERCH_T 40
#define WK_ELIGIBLE_T 160
#define WK_RETURN_SHIELD 20
#define WK_VOID_DMG 3        // 3/6/12/24 in a streak (game rule, include/survival.h)
#define WK_VOID_STREAK_T 2400
#define WK_SOUP_CREDITS 4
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
