#pragma once
#include "survival.h"
#include "config.h"

// Vanilla 772 ids. Distinct models keep story items unambiguous on the wire.
enum {
    I_LOG=984, I_HOOK=1008, I_LONG_HOOK=824, I_GUST=1169, I_ANCHOR=87, I_BELL=1297,
    I_SOUP=906, I_FEATHER=908, I_BLADE=I_NETHERITE_SWORD, I_WHITE_WOOL=213,
    I_IRON_INGOT=868, I_COPPER_INGOT=870, I_GOLD_INGOT=872, I_GLOWSTONE=354,
    I_PEARLESCENT_FROGLIGHT=1349, I_LODESTONE=1310, I_CRIMSON_STEM=145, I_WARPED_STEM=146,
    I_CRIMSON_PLANKS=46, I_WARPED_PLANKS=47, I_GLOW_BERRIES=1301,
    I_RED_MUSHROOM=248, I_BROWN_MUSHROOM=247, I_CRIMSON_FUNGUS=249, I_WARPED_FUNGUS=250,
    B_CHEST=3019, B_FURNACE=4359, B_BELL=19527, B_RAW_IRON_BLOCK=27650,
    B_RAW_COPPER_BLOCK=27651, B_COAL_BLOCK=11634
};
enum { CHEST_COUNT=16, FURNACE_COUNT=16, SAVE_PLAYERS=8 };
typedef struct { int16_t x,z; uint8_t y,used; } station_t;
typedef struct { station_t pos; stack_t slots[9]; } chest_t;
typedef struct {
    station_t pos;
    uint16_t burn, fuel_time, cook;
    stack_t slots[3]; // input, fuel, result
} furnace_t;
typedef struct {
    uint8_t voices, metal, sanctuary, boilers; // bit masks except sanctuary (island index)
    uint8_t ritual, boss_phase, asleep, ended;
    uint16_t gear, visited;
    uint8_t pot, jump, hitch, long_one;
    uint8_t rooms[3], first_mob;
} story_t;
enum { G_PICK=1, G_HOOK=2, G_LONG=4, G_GUST=8, G_ANCHOR=16, G_BELL=32, G_BLADE=64, G_SWORD=128 };
typedef struct {
    char name[17]; // empty: unused record
    uint8_t health, food, streak, held, safe_fall;
    stack_t slots[INV_STORE]; // player-owned only, never external contents
    // From here on: changes all the time, so it alone never triggers a save.
    uint16_t hunger; // moving ticks toward the next food point
    uint16_t fall;   // 1/256 block already fallen, 0 on the ground
    uint32_t void_remaining; // ms left of the void streak; frozen while offline
    int32_t x,y,z; // 1/256 block
} saved_player_t;
typedef struct {
    story_t story;
    chest_t chests[CHEST_COUNT];
    furnace_t furnaces[FURNACE_COUNT];
    saved_player_t players[SAVE_PLAYERS];
} game_t;
extern game_t g_game;
bool furnace_input(int item);
int furnace_fuel(int item); // ticks, 0 if rejected

enum { ENTITY_CAP=10, PROJECTILE_CAP=10, FP=256 };
enum { ENT_NONE, ENT_WICK, ENT_DECKHAND, ENT_CAULKER, ENT_BOLTER, ENT_STOKER, ENT_ALLAY, ENT_POT };
typedef struct {
    int32_t x,y,z; // feet in 1/256 blocks
    int32_t eid;
    uint16_t hp, max_hp;
    uint8_t kind, flags, yaw, pitch; // entity flags metadata and byte angles
} entity_t;
// entity_t.flags: written by AI, mirrored to clients by combat.inc. EF_ALT is
// read at spawn (Deckhand as zombified piglin). Pose is a POSE_* code << 4.
enum { EF_FIRE=1, EF_AGGRO=2, EF_ALT=4, EF_GLOW=8, EF_POSE=0x70, EF_INVISIBLE=0x80 };
enum { POSE_STAND, POSE_SLIDE, POSE_SHOOT, POSE_INHALE, POSE_LONG_JUMP, POSE_EMERGE, POSE_DIG, POSE_SLEEP };
typedef struct {
    int source; // entity slot or -1 for environment
    int hp;
    int vx,vy,vz; // 1/256 blocks/tick
    bool boss; // bypass ordinary hit immunity
} damage_t;
