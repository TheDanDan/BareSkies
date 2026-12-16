// Inventory clicks and crafting. Click handling follows vanilla 1.21.8
// AbstractContainerMenu.doClick, InventoryMenu and CraftingMenu, with the main
// inventory and armor locked: they behave like slots holding an immovable item.
#include <stddef.h>
#include <string.h>
#include "survival.h"

int stack_limit(int item) {
    return item > 0 && item < (int)(sizeof ITEM_INFO / sizeof *ITEM_INFO) ? ITEM_INFO[item].limit : 0;
}

void stack_take(stack_t *s, int count) {
    if (count >= s->count) *s = (stack_t){0};
    else s->count -= count;
}

static const uint8_t personal[4] = {0, 1, 3, 4}; // 2x2 cells inside the shared grid

int inventory_index(int window, int slot) {
    if (slot < 0 || slot >= SLOT_COUNT) return INV_INVALID;
    if (!slot) return INV_RESULT;
    if (!window) {
        if (slot <= 4) return INV_GRID + personal[slot - 1];
        if (slot < 36) return INV_LOCKED; // armor 5-8, main 9-35
        return slot < 45 ? INV_HOTBAR + slot - 36 : INV_OFFHAND;
    }
    if (slot <= 9) return INV_GRID + slot - 1;
    return slot < 37 ? INV_LOCKED : INV_HOTBAR + slot - 37;
}

stack_t inventory_view(const inventory_t *inv, int slot) {
    int i = inventory_index(inv->window, slot);
    if (i == INV_LOCKED) return (stack_t){I_LOCKED, 1};
    return i < 0 ? (stack_t){0} : inv->s[i];
}

typedef struct {
    uint16_t result;
    uint8_t count, width, height;
    uint16_t cells[9];
} recipe_t;

#define P UINT16_MAX  // any supported planks, independently per cell
#define S I_STICK
#define C I_COBBLESTONE
static const recipe_t recipes[] = {
    { I_OAK_PLANKS, 4, 1,1, {I_OAK_LOG} },
    { I_BIRCH_PLANKS, 4, 1,1, {I_BIRCH_LOG} },
    { I_SPRUCE_PLANKS, 4, 1,1, {I_SPRUCE_LOG} },
    { I_CHERRY_PLANKS, 4, 1,1, {I_CHERRY_LOG} },
    { I_DARK_OAK_PLANKS, 4, 1,1, {I_DARK_OAK_LOG} },
    { I_ACACIA_PLANKS, 4, 1,1, {I_ACACIA_LOG} },
    { I_JUNGLE_PLANKS, 4, 1,1, {I_JUNGLE_LOG} },
    { S, 4, 1,2, {P,P} },
    { I_CRAFTING_TABLE, 1, 2,2, {P,P,P,P} },
    { I_WOODEN_PICKAXE, 1, 3,3, {P,P,P, 0,S,0, 0,S,0} },
    { I_STONE_PICKAXE, 1, 3,3, {C,C,C, 0,S,0, 0,S,0} },
    { I_WOODEN_AXE, 1, 2,3, {P,P, P,S, 0,S} },
    { I_STONE_AXE, 1, 2,3, {C,C, C,S, 0,S} },
    { I_WOODEN_SHOVEL, 1, 1,3, {P,S,S} },
    { I_STONE_SHOVEL, 1, 1,3, {C,S,S} },
    { I_WOODEN_SWORD, 1, 1,3, {P,P,S} },
    { I_STONE_SWORD, 1, 1,3, {C,C,S} },
    { I_FURNACE, 1, 3,3, {C,C,C, C,0,C, C,C,C} },
    { I_TORCH, 4, 1,2, {I_COAL,S} },
    { I_CHEST, 1, 3,3, {P,P,P, P,0,P, P,P,P} },
    { I_LADDER, 3, 3,3, {S,0,S, S,S,S, S,0,S} }
};
#undef C
#undef S

static bool ingredient(uint16_t want, uint16_t item) {
    if (want != P) return want == item;
    return item == I_OAK_PLANKS || item == I_BIRCH_PLANKS ||
           item == I_SPRUCE_PLANKS || item == I_CHERRY_PLANKS ||
           item == I_DARK_OAK_PLANKS || item == I_ACACIA_PLANKS || item == I_JUNGLE_PLANKS;
}
#undef P

stack_t craft_match(const stack_t *grid, int width) {
    int left = width, top = width, right = -1, bottom = -1;
    for (int y = 0; y < width; ++y)
        for (int x = 0; x < width; ++x) {
            if (!grid[y*width+x].count) continue;
            if (x < left) left = x;
            if (y < top) top = y;
            if (x > right) right = x;
            bottom = y;
        }
    for (const recipe_t *r = recipes; r < recipes + sizeof recipes / sizeof *recipes; ++r) {
        if (r->width != right-left+1 || r->height != bottom-top+1) continue;
        bool match = true, mirror = true;
        for (int y = top; y <= bottom; ++y)
            for (int x = left; x <= right; ++x) {
                const uint16_t *row = r->cells + (y-top)*r->width;
                uint16_t item = grid[y*width+x].item;
                match &= ingredient(row[x-left], item);
                mirror &= ingredient(row[right-x], item);
            }
        if (match || mirror) return (stack_t){r->result, r->count};
    }
    return (stack_t){0};
}

static int space(const stack_t *dst, uint16_t item) {
    if (dst->count && dst->item != item) return 0;
    return stack_limit(item) - dst->count;
}

// Move up to `amount` from src into dst, limited by dst's room.
static void transfer(stack_t *src, stack_t *dst, int amount) {
    int room = space(dst, src->item);
    if (amount > room) amount = room;
    if (amount > src->count) amount = src->count;
    if (amount <= 0) return;
    dst->item = src->item;
    dst->count += amount;
    stack_take(src, amount);
}

static void swap(stack_t *a, stack_t *b) {
    stack_t tmp = *a;
    *a = *b;
    *b = tmp;
}

static int grid_cells(const inventory_t *inv, stack_t **cells) {
    if (inv->window) {
        for (int i = 0; i < 9; ++i) cells[i] = (stack_t *)&inv->s[INV_GRID + i];
        return 9;
    }
    for (int i = 0; i < 4; ++i) cells[i] = (stack_t *)&inv->s[INV_GRID + personal[i]];
    return 4;
}

void inventory_update_result(inventory_t *inv) {
    stack_t *cells[9], grid[9];
    int n = grid_cells(inv, cells);
    for (int i = 0; i < n; ++i) grid[i] = *cells[i];
    inv->s[INV_RESULT] = craft_match(grid, n == 9 ? 3 : 2);
}

// ResultSlot.onTake: one of each ingredient, then the result is recomputed.
static void consume_ingredients(inventory_t *inv) {
    stack_t *cells[9];
    int n = grid_cells(inv, cells);
    for (int i = 0; i < n; ++i) stack_take(cells[i], 1);
    inventory_update_result(inv);
}

// Vanilla Inventory.add order: merge into the selected slot, the offhand, then
// the hotbar, then use the first empty hotbar slot.
static void store(inventory_t *inv, stack_t *src) {
    stack_t *first[2] = { inventory_hand(inv, false), &inv->s[INV_OFFHAND] };
    for (int i = 0; i < 2; ++i)
        if (first[i]->count) transfer(src, first[i], src->count);
    for (int i = 0; i < 9 && src->count; ++i)
        if (inv->s[INV_HOTBAR + i].count) transfer(src, &inv->s[INV_HOTBAR + i], src->count);
    for (int i = 0; i < 9 && src->count; ++i)
        if (!inv->s[INV_HOTBAR + i].count) transfer(src, &inv->s[INV_HOTBAR + i], src->count);
}

int inventory_add(inventory_t *inv, stack_t item) {
    store(inv, &item); // no item entities: the rest is lost
    return item.count;
}

static void end_drag(inventory_t *inv) {
    inv->drag = 0;
    inv->drag_set = 0;
}

void inventory_open_table(inventory_t *inv) {
    end_drag(inv);
    inv->window = 1;
    inventory_update_result(inv);
}

// Stage the whole close: if the leftovers don't fit, the window, grid and
// cursor stay usable. Server callbacks are serial.
bool inventory_close(inventory_t *inv) {
    static inventory_t next;
    stack_t back[10];
    stack_t *cells[9];
    next = *inv;
    end_drag(&next);
    back[0] = next.s[INV_CURSOR];
    next.s[INV_CURSOR] = (stack_t){0};
    int n = 1 + grid_cells(&next, cells);
    for (int i = 1; i < n; ++i) {
        back[i] = *cells[i - 1];
        *cells[i - 1] = (stack_t){0};
    }
    for (int i = 0; i < n; ++i) {
        stack_t *b = &back[i];
        store(&next, b);
        for (int merge = 1; merge >= 0; --merge)
            for (int k = 0; k < 4 && b->count; ++k) {
                stack_t *dst = &next.s[INV_GRID + personal[k]];
                if ((dst->count != 0) == merge) transfer(b, dst, b->count);
            }
        transfer(b, &next.s[INV_CURSOR], b->count);
        if (b->count) return false;
    }
    next.window = 0;
    inventory_update_result(&next);
    *inv = next;
    return true;
}

// ---------------- vanilla click semantics ----------------

// Unlocked storage in network slots [start, end), for moveItemStackTo.
static stack_t *range_slot(inventory_t *inv, int slot) {
    int i = inventory_index(inv->window, slot);
    return i > INV_RESULT ? &inv->s[i] : NULL;
}

// AbstractContainerMenu.moveItemStackTo: merge into matching stacks, then put
// the rest into one empty slot. True if anything moved.
static bool move_to(inventory_t *inv, stack_t *src, int start, int end, bool reverse) {
    bool moved = false;
    int limit = stack_limit(src->item), step = reverse ? -1 : 1;
    if (limit > 1)
        for (int i = reverse ? end - 1 : start; src->count && i >= start && i < end; i += step) {
            stack_t *dst = range_slot(inv, i);
            if (dst && dst->count && dst->item == src->item && dst->count < limit) {
                transfer(src, dst, src->count);
                moved = true;
            }
        }
    for (int i = reverse ? end - 1 : start; src->count && i >= start && i < end; i += step) {
        stack_t *dst = range_slot(inv, i);
        if (dst && !dst->count) {
            transfer(src, dst, src->count);
            moved = true;
            break;
        }
    }
    return moved;
}

// Whether move_to would move all of `s`.
static bool fits(inventory_t *inv, stack_t s, int start, int end) {
    int room = 0, limit = stack_limit(s.item);
    for (int i = start; i < end; ++i) {
        stack_t *dst = range_slot(inv, i);
        if (!dst) continue;
        if (!dst->count) return true;
        if (limit > 1 && dst->item == s.item) room += limit - dst->count;
    }
    return room >= s.count;
}

static int result_start(const inventory_t *inv) { return inv->window ? 10 : 9; }
static int result_end(const inventory_t *inv) { return inv->window ? 46 : 45; }

// Shift-click on the result. Vanilla drops whatever doesn't fit after
// consuming the ingredients. Without item entities that would destroy items,
// so crafting stops before a batch that doesn't fit completely.
static void quick_craft(inventory_t *inv) {
    stack_t *r = &inv->s[INV_RESULT];
    while (r->count) {
        uint16_t item = r->item;
        if (!fits(inv, *r, result_start(inv), result_end(inv))) return;
        move_to(inv, r, result_start(inv), result_end(inv), true);
        consume_ingredients(inv);
        if (r->item != item) return;
    }
}

// InventoryMenu / CraftingMenu.quickMoveStack for storage slots. True if the
// slot changed, so the click repeats while the slot holds the same item.
static bool quick_move_once(inventory_t *inv, int slot, stack_t *s) {
    if (!s->count) return false;
    if (inv->window) {
        if (slot < 10) return move_to(inv, s, 10, 46, false);
        if (move_to(inv, s, 1, 10, false)) return true;
        return slot < 37 ? move_to(inv, s, 37, 46, false) : move_to(inv, s, 10, 37, false);
    }
    if (slot < 9) return move_to(inv, s, 9, 45, false);
    if (slot < 36) return move_to(inv, s, 36, 45, false);
    if (slot < 45) return move_to(inv, s, 9, 36, false);
    return move_to(inv, s, 9, 45, false);
}

static void pickup_result(inventory_t *inv) {
    stack_t *r = &inv->s[INV_RESULT], *c = &inv->s[INV_CURSOR];
    // The result slot only gives its whole stack: right-click takes it all too.
    if (!r->count || space(c, r->item) < r->count) return;
    c->item = r->item;
    c->count += r->count;
    consume_ingredients(inv);
}

static void pickup(inventory_t *inv, int i, int button) {
    stack_t *c = &inv->s[INV_CURSOR];
    if (i == INV_RESULT) { pickup_result(inv); return; }
    if (i < 0) return; // locked: an immovable item
    stack_t *s = &inv->s[i];
    if (!s->count) transfer(c, s, button ? 1 : c->count);
    else if (!c->count) transfer(s, c, button ? (s->count + 1) / 2 : s->count);
    else if (s->item == c->item) transfer(c, s, button ? 1 : c->count);
    else swap(c, s);
}

static bool drag_target(const inventory_t *inv, int i) {
    if (i <= INV_RESULT) return false; // locked or result
    const stack_t *s = &inv->s[i], *c = &inv->s[INV_CURSOR];
    return !s->count || s->item == c->item;
}

static int popcount(uint32_t v) {
    int n = 0;
    for (; v; v &= v - 1) ++n;
    return n;
}

static void drag(inventory_t *inv, int slot, int button, bool creative) {
    int prev = inv->drag & 3, status = button & 3, type = (button >> 2) & 3;
    stack_t *c = &inv->s[INV_CURSOR];
    if ((prev != 1 || status != 2) && prev != status) { end_drag(inv); return; }
    if (!c->count) { end_drag(inv); return; }
    if (status == 0) {
        end_drag(inv);
        if (type < 2 || (type == 2 && creative)) inv->drag = 1 | type << 2;
    } else if (status == 1) {
        int i = inventory_index(inv->window, slot);
        int n = popcount(inv->drag_set);
        type = inv->drag >> 2;
        if (drag_target(inv, i) && (type == 2 || c->count > n)) inv->drag_set |= 1u << i;
    } else if (status == 2) {
        uint32_t set = inv->drag_set;
        int n = popcount(set);
        type = inv->drag >> 2;
        end_drag(inv);
        if (n == 1) {
            int i = 0;
            while (!(set >> i & 1)) ++i;
            if (type < 2) pickup(inv, i, type);
            return;
        }
        int limit = stack_limit(c->item), each = type == 0 ? c->count / (n ? n : 1) : type == 1 ? 1 : limit;
        int left = c->count;
        for (int i = 0; i < INV_STORE; ++i) {
            if (!(set >> i & 1) || !drag_target(inv, i) || (type != 2 && c->count < n)) continue;
            stack_t *s = &inv->s[i];
            int had = s->count, now = each + had < limit ? each + had : limit;
            left -= now - had;
            *s = (stack_t){c->item, (uint8_t)now};
        }
        if (left > 0) c->count = (uint8_t)left;
        else *c = (stack_t){0}; // a creative middle drag may overspend
    } else {
        end_drag(inv);
    }
}

static void pickup_all(inventory_t *inv, int slot, int button) {
    stack_t *c = &inv->s[INV_CURSOR];
    int i = inventory_index(inv->window, slot);
    if (i == INV_INVALID || !c->count || (i >= 0 && inv->s[i].count)) return;
    int limit = stack_limit(c->item);
    for (int pass = 0; pass < 2; ++pass)
        for (int k = 0; k < SLOT_COUNT && c->count < limit; ++k) {
            stack_t *s = range_slot(inv, button ? SLOT_COUNT - 1 - k : k); // never the result
            if (s && s->count && s->item == c->item && (pass || s->count != limit))
                transfer(s, c, s->count);
        }
}

static void swap_hotbar(inventory_t *inv, int i, int button) {
    stack_t *h = &inv->s[button == 40 ? INV_OFFHAND : INV_HOTBAR + button];
    if (i < 0) return;
    stack_t *s = &inv->s[i];
    if (i == INV_RESULT) {
        // The result can be taken into an empty slot but never replaced.
        if (s->count && !h->count) {
            *h = *s;
            consume_ingredients(inv);
        }
        return;
    }
    swap(h, s);
}

static void throw_slot(inventory_t *inv, int i, int button) {
    if (i < 0) return;
    stack_t *s = &inv->s[i];
    if (i != INV_RESULT) {
        stack_take(s, button ? s->count : 1);
        return;
    }
    // Each throw takes a whole craft. Ctrl+Q repeats while the result is unchanged.
    uint16_t item;
    do {
        item = s->item;
        if (!s->count) return;
        consume_ingredients(inv);
    } while (button && s->count && s->item == item);
}

bool inventory_click(inventory_t *inv, int slot, int button, int mode, bool creative) {
    if (mode < 0 || mode > 6 || button < 0) return false;
    if (slot != -999 && slot != -1 && (slot < 0 || slot >= SLOT_COUNT)) return false;
    if (mode == 5) {
        if (button > 10) return false;
        drag(inv, slot, button, creative);
        inventory_update_result(inv);
        return true;
    }
    if (inv->drag) { end_drag(inv); return true; } // swallowed, like vanilla
    stack_t *c = &inv->s[INV_CURSOR];
    int i = inventory_index(inv->window, slot);
    switch (mode) {
    case 0:
    case 1:
        if (button > 1) return false;
        if (slot == -999) stack_take(c, button ? 1 : c->count); // dropped
        else if (i == INV_INVALID) break;
        else if (mode == 0) pickup(inv, i, button);
        else if (i == INV_RESULT) quick_craft(inv);
        else if (i > INV_RESULT) {
            stack_t *s = &inv->s[i];
            uint16_t item = s->item;
            while (quick_move_once(inv, slot, s) && s->count && s->item == item) {}
        }
        break;
    case 2:
        if (button > 8 && button != 40) return false;
        if (i == INV_INVALID) return false;
        swap_hotbar(inv, i, button);
        break;
    case 3:
        if (creative && !c->count && i >= 0 && inv->s[i].count)
            *c = (stack_t){inv->s[i].item, (uint8_t)stack_limit(inv->s[i].item)};
        break;
    case 4:
        if (button > 1) return false;
        if (!c->count && i != INV_INVALID) throw_slot(inv, i, button);
        break;
    case 6:
        pickup_all(inv, slot, button);
        break;
    }
    inventory_update_result(inv);
    return true;
}
