#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "gen_survival.h"

// Placeholder shown in locked slots (main inventory). Protocol id of
// minecraft:gray_stained_glass_pane in 1.21.8 (tools/test_survival.js checks it
// against minecraft-data). Hand-written so tools/gen_data.py stays untouched.
#define I_LOCKED 524

// The maximum is 46 slots (player or table). Chest and furnace expose
// their own cells followed by 27 locked slots and the nine hotbar slots.
enum { WIN_PLAYER, WIN_TABLE, WIN_CHEST, WIN_FURNACE };
enum { SLOT_COUNT = 46 };
enum {
    INV_RESULT = 0, INV_GRID = 1, INV_HOTBAR = 10, INV_OFFHAND = 19, INV_CURSOR = 20, INV_ARMOR = 21, INV_STORE = 25
};
enum { INV_LOCKED = -1, INV_INVALID = -2 };

typedef struct { uint16_t item; uint8_t count; } stack_t;
typedef struct {
    stack_t s[INV_STORE];
    uint32_t drag_set;  // INV_* indices collected by the drag in progress
    uint16_t state;
    uint8_t window;     // WIN_*
    uint8_t station;    // index in matching g_game array, valid for chest/furnace only
    uint8_t held;       // selected hotbar slot
    uint8_t drag;       // drag status (0 idle, 1 collecting) | drag type << 2
} inventory_t;

int stack_limit(int item);
void stack_take(stack_t *s, int count);
static inline int inventory_slots(int window) {
    return window == WIN_CHEST ? 45 : window == WIN_FURNACE ? 39 : SLOT_COUNT;
}
// Menu-relative index, INV_LOCKED or INV_INVALID. In external menus INV_GRID
// indices address shared station slots only. Never save those over s[INV_GRID].
int inventory_index(int window, int slot);
// The stack the client must show in a network slot.
stack_t inventory_view(const inventory_t *inv, int slot);
static inline stack_t *inventory_hand(inventory_t *inv, bool offhand) {
    return &inv->s[offhand ? INV_OFFHAND : INV_HOTBAR + inv->held];
}
// Store like vanilla Inventory.add on the hotbar. Returns the count that didn't fit.
int inventory_add(inventory_t *inv, stack_t item);
void inventory_open_table(inventory_t *inv);
// Return the cursor and grid to the hotbar. Leftovers stay in the 2x2 grid and
// the cursor. False (and unchanged) if a table grid doesn't fit there.
bool inventory_close(inventory_t *inv);
void inventory_update_result(inventory_t *inv);
stack_t craft_match(const stack_t *grid, int width);
// Vanilla AbstractContainerMenu.doClick. False for a malformed click.
bool inventory_click(inventory_t *inv, int slot, int button, int mode, bool creative);

// Expected milliseconds before latency allowance, -1 for unbreakable.
int mining_time(uint16_t state, uint16_t item);
uint16_t mining_drop(uint16_t state, uint16_t item, uint32_t roll);

#define VOID_DAMAGE      3       // first void fall; doubles with each fall in a streak
#define VOID_STREAK_MS   120000  // a streak ends after this long without a void fall

typedef struct {
    double peak;
    uint32_t void_ms;    // time of the last void fall
    uint8_t health;
    uint8_t void_streak;
    bool grounded;
    bool safe_fall;      // returned from the void: the next landing does no damage
} life_t;

void life_spawn(life_t *life, double y);
// Updates fall tracking and returns damage for the server to apply. The server
// handles positions below VOID_Y with life_void instead.
int life_move(life_t *life, double y, bool grounded, bool creative);
// Counts a void fall and returns its damage. The next landing does no damage.
int life_void(life_t *life, uint32_t now_ms);
