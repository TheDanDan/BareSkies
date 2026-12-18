#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "gen_data.h"
#include "game.h"

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #expr); \
    exit(EXIT_FAILURE); \
} } while (0)

#define H(i) inv.s[INV_HOTBAR + (i)]
#define G(i) inv.s[INV_GRID + (i)]
#define CUR inv.s[INV_CURSOR]
#define RES inv.s[INV_RESULT]
#define OFF inv.s[INV_OFFHAND]

static bool click(inventory_t *inv, int slot, int button, int mode) {
    return inventory_click(inv, slot, button, mode, false);
}
static bool is(stack_t s, int item, int count) {
    return count ? s.item == item && s.count == count : !s.item && !s.count;
}
static stack_t st(int item, int count) { return (stack_t){item, count}; }
static inventory_t table(void) { inventory_t inv = {.window = 1}; return inv; }

// Drag: buttons 0/1/2 start/add/end for left, +4 for right, +8 for middle.
static void drag(inventory_t *inv, int type, const int *slots, int n, bool creative) {
    CHECK(inventory_click(inv, -999, type * 4, 5, creative));
    for (int i = 0; i < n; ++i) CHECK(inventory_click(inv, slots[i], type * 4 + 1, 5, creative));
    CHECK(inventory_click(inv, -999, type * 4 + 2, 5, creative));
}

static void layout(void) {
    CHECK(sizeof(inventory_t) <= 112);
    CHECK(stack_limit(I_COAL) == 64 && stack_limit(I_WOODEN_AXE) == 1);
    CHECK(stack_limit(-1) == 0 && stack_limit(65535) == 0 && stack_limit(I_LOCKED) == 64);
    CHECK(inventory_index(0, 0) == INV_RESULT && inventory_index(1, 0) == INV_RESULT);
    const int personal[] = {0, 1, 3, 4};
    for (int i = 1; i <= 4; ++i) CHECK(inventory_index(0, i) == INV_GRID + personal[i - 1]);
    for (int i = 5; i <= 8; ++i) CHECK(inventory_index(0, i) == INV_ARMOR + i - 5);
    for (int i = 9; i < 36; ++i) CHECK(inventory_index(0, i) == INV_LOCKED);
    for (int i = 0; i < 9; ++i) CHECK(inventory_index(0, 36 + i) == INV_HOTBAR + i);
    CHECK(inventory_index(0, 45) == INV_OFFHAND);
    for (int i = 1; i <= 9; ++i) CHECK(inventory_index(1, i) == INV_GRID + i - 1);
    for (int i = 10; i < 37; ++i) CHECK(inventory_index(1, i) == INV_LOCKED);
    for (int i = 0; i < 9; ++i) CHECK(inventory_index(1, 37 + i) == INV_HOTBAR + i);
    CHECK(inventory_index(0, 46) == INV_INVALID && inventory_index(1, -1) == INV_INVALID);
    CHECK(inventory_index(0, -999) == INV_INVALID);
    inventory_t inv = {0};
    H(0) = st(I_DIRT, 3);
    CHECK(is(inventory_view(&inv, 9), I_LOCKED, 1) && is(inventory_view(&inv, 5), 0, 0));
    CHECK(is(inventory_view(&inv, 36), I_DIRT, 3) && is(inventory_view(&inv, 46), 0, 0));
    inv.window = 1;
    CHECK(is(inventory_view(&inv, 36), I_LOCKED, 1) && is(inventory_view(&inv, 37), I_DIRT, 3));
}

static void pickup_clicks(void) {
    inventory_t inv = {0};
    H(0) = st(I_COAL, 11);
    H(1) = st(I_COAL, 63);
    H(3) = st(I_DIRT, 5);
    CHECK(click(&inv, 36, 1, 0) && is(H(0), I_COAL, 5) && is(CUR, I_COAL, 6)); // right takes half, rounded up
    CHECK(click(&inv, 37, 0, 0) && is(H(1), I_COAL, 64) && is(CUR, I_COAL, 5));
    CHECK(click(&inv, 37, 0, 0) && is(H(1), I_COAL, 64) && is(CUR, I_COAL, 5)); // full
    CHECK(click(&inv, 38, 1, 0) && is(H(2), I_COAL, 1) && is(CUR, I_COAL, 4));   // right places one
    CHECK(click(&inv, 39, 0, 0) && is(H(3), I_COAL, 4) && is(CUR, I_DIRT, 5));   // swap
    CHECK(click(&inv, -1, 0, 0) && is(CUR, I_DIRT, 5));                          // gap between slots
    for (int slot = 9; slot < 36; ++slot) {                                   // locked
        CHECK(click(&inv, slot, 0, 0) && click(&inv, slot, 1, 0) && is(CUR, I_DIRT, 5));
        CHECK(is(inventory_view(&inv, slot), I_LOCKED, 1));
    }
    CHECK(click(&inv, -999, 1, 0) && is(CUR, I_DIRT, 4));
    CHECK(click(&inv, -999, 0, 0) && is(CUR, 0, 0));
    CHECK(click(&inv, -999, 0, 0) && click(&inv, 20, 0, 0) && is(CUR, 0, 0));
    CHECK(!click(&inv, 36, 2, 0) && !click(&inv, 46, 0, 0) && !click(&inv, -2, 0, 0));
    CHECK(!click(&inv, 36, 0, 7) && !click(&inv, 36, -1, 0));
    // Personal grid cells and the offhand.
    CHECK(click(&inv, 36, 0, 0) && click(&inv, 3, 0, 0) && is(G(3), I_COAL, 5));
    CHECK(click(&inv, 3, 0, 0) && click(&inv, 45, 0, 0) && is(OFF, I_COAL, 5) && is(CUR, 0, 0));
}

static void quick_moves(void) {
    inventory_t inv = {0};
    G(0) = st(I_DIRT, 10);
    H(2) = st(I_DIRT, 60);
    CHECK(click(&inv, 1, 0, 1) && is(G(0), 0, 0) && is(H(2), I_DIRT, 64) && is(H(0), I_DIRT, 6));
    CHECK(click(&inv, 38, 0, 1) && is(H(2), I_DIRT, 64)); // hotbar to main: locked
    OFF = st(I_APPLE, 3);
    CHECK(click(&inv, 45, 0, 1) && is(OFF, 0, 0) && is(H(1), I_APPLE, 3));
    CHECK(click(&inv, 12, 0, 1) && click(&inv, 7, 0, 1)); // locked main and empty armor
    CUR = st(I_COAL, 2);
    CHECK(click(&inv, -999, 1, 1) && is(CUR, I_COAL, 1)); // shift-click outside drops too
    CHECK(click(&inv, -999, 0, 1) && is(CUR, 0, 0));

    inv = table();
    H(0) = st(I_DIRT, 64);
    H(1) = st(I_DIRT, 10);
    CHECK(click(&inv, 37, 0, 1) && is(G(0), I_DIRT, 64) && is(H(0), 0, 0)); // hotbar to grid
    CHECK(click(&inv, 38, 0, 1) && is(G(1), I_DIRT, 10) && is(H(1), 0, 0));
    for (int i = 2; i < 9; ++i) G(i) = st(I_APPLE, 1);
    H(4) = st(I_COAL, 7);
    CHECK(click(&inv, 41, 0, 1) && is(H(4), I_COAL, 7)); // grid full, main locked
    H(4) = st(I_DIRT, 7);
    CHECK(click(&inv, 41, 0, 1) && is(G(1), I_DIRT, 17) && is(H(4), 0, 0));
    CHECK(click(&inv, 1, 0, 1) && is(H(0), I_DIRT, 64) && is(G(0), 0, 0)); // grid to hotbar
}

static void result_clicks(void) {
    inventory_t inv = {0};
    G(0) = st(I_OAK_LOG, 3);
    inventory_update_result(&inv);
    CHECK(is(RES, I_OAK_PLANKS, 4));
    // Shift-crafting fills the hotbar from the right, like vanilla.
    CHECK(click(&inv, 0, 0, 1) && is(H(8), I_OAK_PLANKS, 12) && is(G(0), 0, 0) && is(RES, 0, 0));
    for (int i = 0; i < 8; ++i) H(i) = st(I_DIRT, 64);
    H(8) = st(I_OAK_PLANKS, 62);
    OFF = (stack_t){0};
    G(4) = st(I_OAK_LOG, 2);
    inventory_update_result(&inv);
    CHECK(click(&inv, 0, 0, 1) && is(G(4), I_OAK_LOG, 2) && is(H(8), I_OAK_PLANKS, 62)); // never partial
    H(8).count = 60;
    CHECK(click(&inv, 0, 0, 1) && is(G(4), I_OAK_LOG, 1) && is(H(8), I_OAK_PLANKS, 64));
    // Click: the whole result, either button; only onto a matching cursor with room.
    CHECK(click(&inv, 0, 1, 0) && is(CUR, I_OAK_PLANKS, 4) && is(G(4), 0, 0) && is(RES, 0, 0));
    G(0) = st(I_OAK_LOG, 3);
    inventory_update_result(&inv);
    CHECK(click(&inv, 0, 0, 0) && is(CUR, I_OAK_PLANKS, 8) && is(G(0), I_OAK_LOG, 2));
    CUR.count = 61;
    CHECK(click(&inv, 0, 0, 0) && is(CUR, I_OAK_PLANKS, 61) && is(G(0), I_OAK_LOG, 2));
    CUR = st(I_STICK, 1);
    CHECK(click(&inv, 0, 0, 0) && is(CUR, I_STICK, 1) && is(G(0), I_OAK_LOG, 2));
    CUR = (stack_t){0};
    // Hotbar swap: only into an empty slot. Button 40 is the offhand.
    CHECK(click(&inv, 0, 3, 2) && is(G(0), I_OAK_LOG, 2) && is(H(3), I_DIRT, 64));
    H(3) = (stack_t){0};
    CHECK(click(&inv, 0, 3, 2) && is(H(3), I_OAK_PLANKS, 4) && is(G(0), I_OAK_LOG, 1));
    CHECK(click(&inv, 0, 40, 2) && is(OFF, I_OAK_PLANKS, 4) && is(G(0), 0, 0) && is(RES, 0, 0));
    // Q crafts once and discards; Ctrl+Q repeats while the result is unchanged.
    G(1) = st(I_OAK_LOG, 3);
    inventory_update_result(&inv);
    CHECK(click(&inv, 0, 0, 4) && is(G(1), I_OAK_LOG, 2) && is(RES, I_OAK_PLANKS, 4));
    CHECK(click(&inv, 0, 1, 4) && is(G(1), 0, 0) && is(RES, 0, 0));
    // Drags skip the result: see drags().

    inv = table();
    inv.s[INV_GRID + 1] = inv.s[INV_GRID + 2] = inv.s[INV_GRID + 5] = st(I_COBBLESTONE, 2);
    inv.s[INV_GRID + 4] = inv.s[INV_GRID + 7] = st(I_STICK, 2);
    inventory_update_result(&inv);
    CHECK(is(RES, I_STONE_AXE, 1)); // shifted, mirrored
    // A table result goes to slot 45 (hotbar 8) first, then leftwards.
    H(8) = st(I_DIRT, 1);
    CHECK(click(&inv, 0, 0, 1) && is(H(7), I_STONE_AXE, 1) && is(H(6), I_STONE_AXE, 1));
    CHECK(is(G(1), 0, 0) && is(RES, 0, 0));
}

static void swaps_clones_throws(void) {
    inventory_t inv = {0};
    H(0) = st(I_DIRT, 5);
    G(1) = st(I_APPLE, 1);
    CHECK(click(&inv, 2, 0, 2) && is(H(0), I_APPLE, 1) && is(G(1), I_DIRT, 5));
    CHECK(click(&inv, 36, 40, 2) && is(OFF, I_APPLE, 1) && is(H(0), 0, 0));
    CHECK(click(&inv, 45, 40, 2) && is(OFF, I_APPLE, 1));   // with itself
    CHECK(click(&inv, 2, 8, 2) && is(H(8), I_DIRT, 5) && is(G(1), 0, 0));
    CHECK(click(&inv, 44, 8, 2) && is(H(8), I_DIRT, 5));
    CHECK(click(&inv, 10, 8, 2) && click(&inv, 6, 8, 2) && is(H(8), I_DIRT, 5)); // locked
    CHECK(!click(&inv, 36, 9, 2) && !click(&inv, 36, 41, 2) && !click(&inv, -999, 0, 2));
    inv.window = 1;
    CHECK(click(&inv, 45, 2, 2) && is(H(2), I_DIRT, 5) && is(H(8), 0, 0)); // table numbering

    inv = (inventory_t){0};
    H(0) = st(I_DIRT, 5);
    H(1) = st(I_WOODEN_AXE, 1);
    CHECK(click(&inv, 36, 2, 3) && is(CUR, 0, 0));   // survival: no clone
    CHECK(inventory_click(&inv, 36, 2, 3, true) && is(CUR, I_DIRT, 64) && is(H(0), I_DIRT, 5));
    CHECK(inventory_click(&inv, 37, 2, 3, true) && is(CUR, I_DIRT, 64)); // cursor busy
    CUR = (stack_t){0};
    CHECK(inventory_click(&inv, 37, 2, 3, true) && is(CUR, I_WOODEN_AXE, 1));
    CUR = (stack_t){0};
    CHECK(inventory_click(&inv, 20, 2, 3, true) && inventory_click(&inv, 38, 2, 3, true) && is(CUR, 0, 0));

    CHECK(click(&inv, 36, 0, 4) && is(H(0), I_DIRT, 4));
    CHECK(click(&inv, 36, 1, 4) && is(H(0), 0, 0));
    CHECK(click(&inv, 20, 1, 4) && click(&inv, -999, 1, 4));
    CUR = st(I_COAL, 1);
    CHECK(click(&inv, 37, 1, 4) && is(H(1), I_WOODEN_AXE, 1)); // cursor busy
    CHECK(!click(&inv, 37, 2, 4));
}

static void drags(void) {
    inventory_t inv = table();
    // Left drag divides evenly; the remainder stays on the cursor.
    CUR = st(I_DIRT, 10);
    drag(&inv, 0, (int[]){1, 2, 3}, 3, false);
    CHECK(is(G(0), I_DIRT, 3) && is(G(1), I_DIRT, 3) && is(G(2), I_DIRT, 3) && is(CUR, I_DIRT, 1));
    CUR = st(I_DIRT, 7);
    drag(&inv, 0, (int[]){37, 38, 39}, 3, false);
    CHECK(is(H(0), I_DIRT, 2) && is(H(2), I_DIRT, 2) && is(CUR, I_DIRT, 1));
    // Right drag places one per slot.
    inv = table();
    CUR = st(I_DIRT, 5);
    drag(&inv, 1, (int[]){37, 38}, 2, false);
    CHECK(is(H(0), I_DIRT, 1) && is(H(1), I_DIRT, 1) && is(CUR, I_DIRT, 3));
    // Stack limits: a nearly full slot takes less.
    inv = table();
    G(0) = st(I_DIRT, 62);
    CUR = st(I_DIRT, 10);
    drag(&inv, 0, (int[]){1, 2}, 2, false);
    CHECK(is(G(0), I_DIRT, 64) && is(G(1), I_DIRT, 5) && is(CUR, I_DIRT, 3));
    // Locked slots and the result are never collected.
    inv = table();
    G(0) = st(I_OAK_LOG, 1);
    inventory_update_result(&inv);
    CUR = st(I_OAK_PLANKS, 9);
    drag(&inv, 0, (int[]){0, 10, 20, 37, 38, 39}, 6, false);
    CHECK(is(H(0), I_OAK_PLANKS, 3) && is(H(2), I_OAK_PLANKS, 3) && is(CUR, 0, 0));
    CHECK(is(RES, I_OAK_PLANKS, 4) && is(inventory_view(&inv, 10), I_LOCKED, 1));
    // A different item blocks a slot; repeated slots count once.
    inv = table();
    H(1) = st(I_APPLE, 1);
    CUR = st(I_DIRT, 6);
    drag(&inv, 0, (int[]){37, 37, 38, 39}, 4, false);
    CHECK(is(H(0), I_DIRT, 3) && is(H(1), I_APPLE, 1) && is(H(2), I_DIRT, 3) && is(CUR, 0, 0));
    // No more slots than items.
    inv = table();
    CUR = st(I_DIRT, 2);
    drag(&inv, 1, (int[]){37, 38, 39}, 3, false);
    CHECK(is(H(0), I_DIRT, 1) && is(H(1), I_DIRT, 1) && is(H(2), 0, 0) && is(CUR, 0, 0));
    // One slot acts as a click with the drag's button.
    inv = table();
    CUR = st(I_DIRT, 6);
    drag(&inv, 1, (int[]){41}, 1, false);
    CHECK(is(H(4), I_DIRT, 1) && is(CUR, I_DIRT, 5));
    drag(&inv, 0, (int[]){41}, 1, false);
    CHECK(is(H(4), I_DIRT, 6) && is(CUR, 0, 0));
    // A drag updates the crafting result.
    CUR = st(I_BIRCH_LOG, 2);
    drag(&inv, 1, (int[]){5}, 1, false);
    CHECK(is(G(4), I_BIRCH_LOG, 1) && is(RES, I_BIRCH_PLANKS, 4));
    // Middle drag: creative only, fills each slot.
    inv = table();
    CUR = st(I_DIRT, 10);
    drag(&inv, 2, (int[]){37, 38}, 2, false);
    CHECK(is(H(0), 0, 0) && is(CUR, I_DIRT, 10));
    drag(&inv, 2, (int[]){37, 38}, 2, true);
    CHECK(is(H(0), I_DIRT, 64) && is(H(1), I_DIRT, 64) && is(CUR, 0, 0));
    // Starting in creative must not allow a survival player to fill stacks.
    inv = table();
    CUR = st(I_DIRT, 2);
    CHECK(inventory_click(&inv, -999, 8, 5, true));
    CHECK(inventory_click(&inv, 37, 9, 5, true));
    CHECK(inventory_click(&inv, 38, 9, 5, true));
    CHECK(click(&inv, -999, 10, 5) && !inv.drag && !H(0).count && !H(1).count && CUR.count == 2);
    // Any other click during a drag cancels it and does nothing.
    inv = table();
    CUR = st(I_DIRT, 4);
    CHECK(click(&inv, -999, 0, 5) && click(&inv, 37, 1, 5));
    CHECK(click(&inv, 38, 0, 0) && is(H(1), 0, 0) && is(CUR, I_DIRT, 4));
    CHECK(click(&inv, -999, 2, 5) && is(H(0), 0, 0) && is(CUR, I_DIRT, 4));
    // Out-of-order buttons reset the drag.
    CHECK(click(&inv, 37, 1, 5) && click(&inv, -999, 2, 5) && is(H(0), 0, 0));
    CHECK(click(&inv, -999, 0, 5) && click(&inv, -999, 0, 5) && click(&inv, 37, 1, 5));
    CHECK(click(&inv, -999, 2, 5) && is(H(0), 0, 0) && is(CUR, I_DIRT, 4));
    CHECK(click(&inv, -999, 0, 5) && click(&inv, 37, 1, 5) && click(&inv, -999, 3, 5));
    CHECK(click(&inv, -999, 2, 5) && is(H(0), 0, 0) && !inv.drag);
    CUR = (stack_t){0};
    CHECK(click(&inv, -999, 0, 5) && !inv.drag); // nothing to drag
    CHECK(!click(&inv, -999, 11, 5));
    // Closing the window ends a drag.
    CUR = st(I_DIRT, 4);
    CHECK(click(&inv, -999, 0, 5) && click(&inv, 37, 1, 5) && inventory_close(&inv));
    CHECK(!inv.drag && !inv.drag_set && !inv.window);
}

static void collect(void) {
    inventory_t inv = table();
    G(0) = st(I_DIRT, 3);
    G(5) = st(I_DIRT, 64);
    H(0) = st(I_DIRT, 10);
    H(8) = st(I_DIRT, 20);
    CUR = st(I_DIRT, 5);
    // Grid first, then the hotbar, full stacks only in the second pass.
    CHECK(click(&inv, 41, 0, 6));
    CHECK(is(CUR, I_DIRT, 64) && is(G(0), 0, 0) && is(H(0), 0, 0) && is(H(8), 0, 0) && is(G(5), I_DIRT, 38));
    // Button 1 scans backwards.
    inv = table();
    G(0) = st(I_DIRT, 30);
    H(8) = st(I_DIRT, 30);
    CUR = st(I_DIRT, 10);
    CHECK(click(&inv, 41, 1, 6) && is(CUR, I_DIRT, 64) && is(H(8), 0, 0) && is(G(0), I_DIRT, 6));
    // Never from the result; only when the clicked slot is empty.
    inv = table();
    G(0) = st(I_OAK_LOG, 1);
    H(0) = st(I_OAK_PLANKS, 2);
    inventory_update_result(&inv);
    CUR = st(I_OAK_PLANKS, 1);
    CHECK(click(&inv, 37, 0, 6) && is(CUR, I_OAK_PLANKS, 1));
    CHECK(click(&inv, 38, 0, 6) && is(CUR, I_OAK_PLANKS, 3) && is(G(0), I_OAK_LOG, 1) && is(RES, I_OAK_PLANKS, 4));
    CHECK(click(&inv, 0, 0, 6) && is(CUR, I_OAK_PLANKS, 3)); // result holds an item
    H(1) = st(I_OAK_PLANKS, 1);
    CHECK(click(&inv, 20, 0, 6) && is(CUR, I_OAK_PLANKS, 4)); // locked slot: allowed, not a source
    CHECK(click(&inv, -999, 0, 6) && click(&inv, -1, 0, 6) && is(CUR, I_OAK_PLANKS, 4));
    CUR = (stack_t){0};
    CHECK(click(&inv, 38, 0, 6) && is(CUR, 0, 0));
    // Player menu order: 2x2 grid, hotbar, offhand.
    inv = (inventory_t){0};
    OFF = st(I_COAL, 40);
    H(5) = st(I_COAL, 40);
    G(4) = st(I_COAL, 40);
    CUR = st(I_COAL, 1);
    CHECK(click(&inv, 36, 0, 6) && is(CUR, I_COAL, 64) && is(G(4), 0, 0) && is(H(5), I_COAL, 17) && is(OFF, I_COAL, 40));
}

static void storage(void) {
    inventory_t inv = {0};
    inv.held = 3;
    H(0) = st(I_DIRT, 10);
    H(3) = st(I_DIRT, 10);
    CHECK(!inventory_add(&inv, st(I_DIRT, 5)) && is(H(3), I_DIRT, 15) && is(H(0), I_DIRT, 10));
    OFF = st(I_COAL, 10);
    CHECK(!inventory_add(&inv, st(I_COAL, 1)) && is(OFF, I_COAL, 11));
    inv.held = 2; // an empty selected slot isn't preferred
    CHECK(!inventory_add(&inv, st(I_APPLE, 1)) && is(H(1), I_APPLE, 1));
    CHECK(!inventory_add(&inv, st(I_DIRT, 110)) && is(H(0), I_DIRT, 64) && is(H(3), I_DIRT, 64));
    CHECK(is(H(2), I_DIRT, 7));
    for (int i = 4; i < 9; ++i) H(i) = st(I_STONE_AXE, 1);
    CHECK(inventory_add(&inv, st(I_STICK, 3)) == 3); // full: no main inventory
    CHECK(!inventory_add(&inv, st(I_DIRT, 57)) && inventory_add(&inv, st(I_DIRT, 1)) == 1);

    // Closing the player menu returns the cursor and grid; leftovers stay put.
    inv = (inventory_t){0};
    G(0) = st(I_APPLE, 2);
    G(4) = st(I_COAL, 3);
    CUR = st(I_STICK, 5);
    for (int i = 0; i < 8; ++i) H(i) = st(I_DIRT, 64);
    CHECK(inventory_close(&inv) && is(H(8), I_STICK, 5) && is(G(0), I_APPLE, 2) && is(G(1), I_COAL, 3));
    CHECK(is(CUR, 0, 0) && !inv.window);
    // The table shows them in its grid.
    inventory_open_table(&inv);
    CHECK(inv.window && is(inventory_view(&inv, 1), I_APPLE, 2) && is(inventory_view(&inv, 2), I_COAL, 3));
    // A full table stays open, unchanged.
    for (int i = 2; i < 9; ++i) G(i) = st(I_STONE_AXE, 1);
    inventory_t before = inv;
    CHECK(!inventory_close(&inv) && !memcmp(&inv, &before, sizeof inv));
    H(0) = (stack_t){0};
    for (int i = 4; i < 9; ++i) G(i) = (stack_t){0};
    CUR = st(I_WOODEN_AXE, 1);
    CHECK(inventory_close(&inv) && !inv.window && is(H(0), I_WOODEN_AXE, 1)); // cursor first
    CHECK(is(G(0), I_APPLE, 2) && is(G(1), I_COAL, 3) && is(G(3), I_STONE_AXE, 1) && is(G(4), I_STONE_AXE, 1));
    CHECK(is(CUR, 0, 0));
    for (int i = 0; i < 9; ++i) CHECK(i == 0 || i == 1 || i == 3 || i == 4 || !G(i).count);
}

static void recipes(void) {
    stack_t g[9] = {0};
    const int logs[] = { I_DARK_OAK_LOG, I_ACACIA_LOG, I_JUNGLE_LOG };
    const int planks[] = { I_DARK_OAK_PLANKS, I_ACACIA_PLANKS, I_JUNGLE_PLANKS };
    for (int i = 0; i < 3; ++i) {
        g[0] = (stack_t){logs[i], 1};
        stack_t made = craft_match(g, 2);
        CHECK(made.item == planks[i] && made.count == 4);
    }
    g[0] = (stack_t){0};
    g[3] = (stack_t){I_BIRCH_LOG, 1};
    CHECK(craft_match(g, 2).item == I_BIRCH_PLANKS);
    g[1] = (stack_t){I_OAK_PLANKS, 1};
    g[3] = (stack_t){I_CHERRY_PLANKS, 1};
    CHECK(craft_match(g, 2).item == I_STICK);
    g[0] = (stack_t){I_STICK, 1};
    CHECK(!craft_match(g, 2).count);
    // The 2x2 grid ignores cells outside it, even if a bug left items there.
    inventory_t inv = {0};
    G(2) = st(I_OAK_LOG, 1);
    inventory_update_result(&inv);
    CHECK(is(RES, 0, 0));
    G(4) = st(I_OAK_LOG, 1);
    inventory_update_result(&inv);
    CHECK(is(RES, I_OAK_PLANKS, 4));
}

static uint32_t random32(void) {
    static uint32_t seed = 75321;
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static int value(const inventory_t *inv, int (*weight)(int)) {
    int n = 0;
    for (int i = 1; i < INV_STORE; ++i) {  // all storage except the result
        stack_t s = inv->s[i];
        CHECK((s.item == 0) == (s.count == 0) && s.count <= stack_limit(s.item));
        if (s.count) n += s.count * weight(s.item);
    }
    if (!inv->window)
        for (int i = 0; i < 9; ++i) CHECK(i == 0 || i == 1 || i == 3 || i == 4 || !inv->s[INV_GRID + i].count);
    stack_t r = inv->s[INV_RESULT];
    inventory_t copy = *inv;
    inventory_update_result(&copy);
    CHECK(r.item == copy.s[INV_RESULT].item && r.count == copy.s[INV_RESULT].count);
    CHECK(!(inv->drag_set >> INV_STORE) && !(inv->drag_set & 1) && (inv->drag || !inv->drag_set));
    return n;
}

static int one(int item) { return 1; }

// Logs, planks and sticks only make recipes whose value is conserved.
static int wood(int item) {
    switch (item) {
    case I_OAK_LOG: case I_BIRCH_LOG: case I_CRAFTING_TABLE: case I_WOODEN_PICKAXE: case I_WOODEN_AXE: return 24;
    case I_OAK_PLANKS: case I_BIRCH_PLANKS: return 6;
    case I_STICK: return 3;
    case I_WOODEN_SHOVEL: return 12;
    case I_WOODEN_SWORD: return 15;
    case I_CHEST: return 48;
    case I_LADDER: return 7;
    }
    fprintf(stderr, "unexpected item %d\n", item);
    exit(EXIT_FAILURE);
}

// Biased towards the result, the grid and the hotbar.
static int random_slot(void) {
    int r = random32() % 64;
    if (r < 8) return 0;
    if (r < 20) return 1 + random32() % 9;
    r -= 14;
    return r == 46 ? -999 : r == 47 ? -1 : r > 47 ? 36 + random32() % 10 : r;
}

// Random clicks over every mode, with drag bursts and window changes. Items are
// conserved apart from intentional drops (counted here) and crafting, whose
// value in wood is conserved.
static int property(const int *items, int kinds, int (*weight)(int), bool drops, uint32_t trials, int sparse) {
    int crafts = 0;
    for (uint32_t trial = 0; trial < trials; ++trial) {
        inventory_t inv = {.window = trial % 2, .held = trial % 9};
        for (int i = INV_GRID; i < INV_CURSOR; ++i) {
            bool grid = i < INV_HOTBAR;
            if (random32() % (grid ? 8 : sparse) != 0 || (!inv.window && i < INV_HOTBAR && i != 1 && i != 2 && i != 4 && i != 5)) continue;
            int item = items[random32() % kinds];
            inv.s[i] = (stack_t){item, 1 + random32() % stack_limit(item)};
        }
        inventory_update_result(&inv);
        int before = value(&inv, weight);
        for (int step = 0; step < 120000 / (int)trials; ++step) {
            int r = random32() % 100, mode, slot = random_slot(), button;
            if (r < 2) {
                bool open = inv.window;
                if (open || random32() % 2) {
                    if (inventory_close(&inv)) CHECK(!inv.window);
                    else CHECK(open && inv.window);
                } else inventory_open_table(&inv);
                int after = value(&inv, weight);
                CHECK(after == before);
                continue;
            }
            if (r < 12) { // a whole drag
                static const int types[] = {0, 1, 2};
                int type = types[random32() % 3], n = random32() % 6;
                inventory_click(&inv, -999, type * 4, 5, false);
                for (int k = 0; k < n; ++k) inventory_click(&inv, random_slot(), type * 4 + 1, 5, false);
                CHECK(inventory_click(&inv, -999, type * 4 + 2, 5, false));
                int after = value(&inv, weight);
                CHECK(after == before);
                continue;
            }
            mode = random32() % 7;
            switch (mode) {
            case 2: button = random32() % 10; if (button == 9) button = 40; break;
            case 3: button = 2; break;
            case 5: { static const int b[] = {0,1,2,4,5,6,8,9,10,3}; button = b[random32() % 10]; break; }
            default: button = random32() % 2;
            }
            if (!drops && (mode == 4 || ((mode == 0 || mode == 1) && slot == -999))) continue;
            int dropped = 0, i = inventory_index(inv.window, slot);
            stack_t c = inv.s[INV_CURSOR];
            if (!inv.drag && (mode == 0 || mode == 1) && slot == -999)
                dropped = (button ? (c.count ? 1 : 0) : c.count) * (c.count ? weight(c.item) : 0);
            if (!inv.drag && mode == 4 && !c.count && i > INV_RESULT && inv.s[i].count) {
                stack_t s = inv.s[i];
                dropped = (button ? s.count : 1) * weight(s.item);
            }
            CHECK(drops || !dropped);
            int count_before = value(&inv, one);
            bool ok = inventory_click(&inv, slot, button, mode, false);
            CHECK(ok || mode == 2 || mode == 5);
            if (value(&inv, one) != count_before && !dropped) ++crafts;
            int after = value(&inv, weight);
            CHECK(after == before - dropped);
            before = after;
        }
        while (!inventory_close(&inv)) { // empty some hotbar slots to make room
            for (int i = 0; i < 9; ++i)
                if (inv.s[INV_HOTBAR + i].count) before -= inv.s[INV_HOTBAR + i].count * weight(inv.s[INV_HOTBAR + i].item);
            memset(&inv.s[INV_HOTBAR], 0, 9 * sizeof(stack_t));
        }
        CHECK(value(&inv, weight) == before);
    }
    return crafts;
}

static void conservation(void) {
    // None of these is a recipe ingredient (apples make soup, diamonds armor).
    const int plain[] = {I_DIRT, I_GRASS_BLOCK, I_STONE_AXE, I_OAK_SAPLING, I_WHEAT_SEEDS};
    CHECK(!property(plain, 5, one, true, 200, 2));
    // Wood never vanishes. Crafting results are taken by clicks, shift-clicks,
    // hotbar swaps and collected into stacks.
    const int woods[] = {I_OAK_LOG, I_OAK_LOG, I_OAK_LOG, I_OAK_PLANKS, I_BIRCH_PLANKS, I_STICK};
    int crafts = property(woods, 6, wood, false, 2000, 5);
    CHECK(crafts > 300);
    printf("wood property test: %d clicks changed the item count by crafting\n", crafts);
}

static void mining(void) {
    CHECK(mining_time(B_BEDROCK, I_DIAMOND_PICKAXE) < 0);
    CHECK(mining_time(B_OAK_LOG, 0) == 3000 && mining_time(B_OAK_LOG, I_WOODEN_AXE) == 1500);
    CHECK(mining_time(B_STONE, 0) == 7500 && mining_time(B_STONE, I_STONE_PICKAXE) == 600);
    CHECK(!mining_time(B_SHORT_GRASS, 0) && !mining_time(B_POPPY, 0));
    CHECK(!mining_drop(B_STONE, I_STONE_AXE, 0));
    CHECK(mining_drop(B_STONE, I_WOODEN_PICKAXE, 0) == I_COBBLESTONE);
    CHECK(mining_drop(B_GRASS_SNOWY, 0, 0) == I_DIRT);
    CHECK(mining_drop(B_COAL_ORE, I_WOODEN_PICKAXE, 0) == I_COAL);
    CHECK(!mining_drop(B_IRON_ORE, I_WOODEN_PICKAXE, 0));
    CHECK(mining_drop(B_IRON_ORE, I_STONE_PICKAXE, 0) == I_RAW_IRON);
    CHECK(mining_drop(B_COPPER_ORE, I_STONE_PICKAXE, 0) == I_RAW_COPPER);
    CHECK(!mining_drop(B_GOLD_ORE, I_STONE_PICKAXE, 0));
    CHECK(mining_drop(B_GOLD_ORE, I_IRON_PICKAXE, 0) == I_RAW_GOLD);
    CHECK(!mining_drop(B_DIAMOND_ORE, I_GOLDEN_PICKAXE, 0));
    CHECK(mining_drop(B_DIAMOND_ORE, I_IRON_PICKAXE, 0) == I_DIAMOND);
    CHECK(mining_drop(B_SHORT_GRASS, 0, 0) == I_WHEAT_SEEDS && !mining_drop(B_SHORT_GRASS, 0, 1));
    CHECK(mining_drop(B_OAK_LEAVES, 0, 0) == I_OAK_SAPLING);
    CHECK(mining_drop(B_BIRCH_LEAVES, 0, 10) == I_STICK);
    CHECK(mining_drop(B_OAK_LEAVES, 0, 14) == I_APPLE && !mining_drop(B_OAK_LEAVES, 0, 15));
}

static void damage(void) {
    life_t l;
    life_spawn(&l, 120);
    CHECK(!life_move(&l, 119, false, false));
    CHECK(!life_move(&l, 117, true, false) && l.health == 20);
    CHECK(!life_move(&l, 119.1, false, false));
    CHECK(life_move(&l, 110, true, false) == 4); // (9.1 - 5) * 0.75, rounded up
    CHECK(!life_move(&l, 110, true, false) && l.health == 20);
    CHECK(!life_move(&l, 105, false, false));
    CHECK(life_move(&l, 75, true, false) == 20);
    l.health = 0;
    CHECK(!life_move(&l, 100, true, false) && !l.health);
    life_spawn(&l, 120);
    CHECK(l.health == 20 && !life_move(&l, -20, false, true));
    CHECK(!life_move(&l, -20, false, false)); // the server handles the void
    life_spawn(&l, 120);
    CHECK(l.health == 20 && l.grounded && l.peak == 120 && !l.void_streak && !l.safe_fall);
}

static void void_falls(void) {
    life_t l;
    life_spawn(&l, 120);
    uint32_t t = 4000000000u; // across the 32-bit wrap
    CHECK(life_void(&l, t) == 3 && l.safe_fall);
    CHECK(life_void(&l, t + 1000) == 6);
    CHECK(life_void(&l, t + 1000 + VOID_STREAK_MS - 1) == 12);
    CHECK(life_void(&l, t + 300000) == 3);           // two minutes later: reset
    CHECK(life_void(&l, t + 300001) == 6);
    CHECK(life_void(&l, t + 300002) == 12);
    CHECK(life_void(&l, t + 300003) == 24);
    CHECK(life_void(&l, t + 300004) == 24);          // capped, always lethal
    // Returned from the void: the long fall back doesn't hurt...
    l.peak = 180;
    l.grounded = true; // as after a teleport
    CHECK(!life_move(&l, 180, true, false) && l.safe_fall); // a client may claim ground mid-air
    CHECK(!life_move(&l, 170, false, false) && l.safe_fall);
    CHECK(!life_move(&l, 130, true, false) && !l.safe_fall);
    // ...but the next real drop does.
    CHECK(!life_move(&l, 140, false, false));
    CHECK(life_move(&l, 130, true, false) == 4);
    // A respawn ends the streak.
    life_spawn(&l, 120);
    CHECK(life_void(&l, 5) == 3);
}

// Two clients interleave drags and arbitrary moves against the same station.
// Count each item by id across both player records and the one live container.
static void shared_conservation(int win) {
    inventory_t players[2] = {{.window=win}, {.window=win}};
    const int ids[] = {I_COAL, I_RAW_IRON, I_IRON_INGOT, I_DIRT, I_LOG};
    int initial[5] = {0};
    stack_t *external = win == WIN_CHEST ? g_game.chests[0].slots : g_game.furnaces[0].slots;
    int size = win == WIN_CHEST ? 9 : 3;
    if (win == WIN_FURNACE) {
        external[2] = st(I_IRON_INGOT, 52);
        initial[2] = 52;
    }
    for (int k = 0; k < 2; ++k) {
        for (int i = 0; i < 8; ++i) {
            players[k].s[INV_HOTBAR + i] = st(ids[i % 4], i + 20);
            initial[i % 4] += i + 20;
        }
        players[k].s[INV_OFFHAND] = st(I_LOG, 1);
        ++initial[4];
    }
    for (int t = 0; t < 50000; ++t) {
        inventory_t *v = &players[random32() % 2];
        int slot = random32() % 2 ? random32() % size : size + 27 + random32() % 9;
        int mode = random32() % 7, button = random32() % 2;
        if (v->drag) {
            mode = 5;
            button = (v->drag & ~3) + 1 + (random32() % 4 == 0);
        } else if (mode == 5) button *= 4;
        else if (mode == 2) button = button ? 40 : random32() % 9;
        else if (mode == 3) button = 2;
        else if (mode == 4) continue; // deliberate deletes covered separately
        CHECK(click(v, slot, button, mode));
        int total[5] = {0};
        for (int owner = 0; owner < 3; ++owner) {
            stack_t *items = owner == 2 ? external : players[owner].s;
            for (int i = 0; i < (owner == 2 ? size : INV_STORE); ++i) {
                stack_t s = items[i];
                if (!s.count) { CHECK(!s.item); continue; }
                CHECK(s.count <= stack_limit(s.item));
                if (owner < 2) CHECK(i >= INV_HOTBAR && i <= INV_CURSOR);
                else {
                    CHECK(s.item != I_LOG);
                    if (win == WIN_FURNACE) CHECK(s.item == (i == 0 ? I_RAW_IRON : i == 1 ? I_COAL : I_IRON_INGOT));
                }
                for (int k = 0; k < 5; ++k) if (s.item == ids[k]) total[k] += s.count;
            }
        }
        CHECK(!memcmp(total, initial, sizeof total));
    }
}

int main(void) {
    layout();
    pickup_clicks();
    quick_moves();
    result_clicks();
    swaps_clones_throws();
    drags();
    collect();
    storage();
    recipes();
    conservation();
    shared_conservation(WIN_CHEST);
    shared_conservation(WIN_FURNACE);
    mining();
    damage();
    void_falls();
    puts("Survival checks passed, including 240000 random clicks");
    return 0;
}
