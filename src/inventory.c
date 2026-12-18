// Inventory clicks and crafting. Click handling follows vanilla 1.21.8
// AbstractContainerMenu.doClick, InventoryMenu and CraftingMenu, with the main
// inventory locked. Those slots behave as if holding an immovable item.
#include <stddef.h>
#include <string.h>
#include "game.h"

int stack_limit(int item) {
    if (item == I_SOUP) return 4; // story soup; vanilla mushroom stew stacks to 1
    return item > 0 && item < (int)(sizeof ITEM_INFO / sizeof *ITEM_INFO) ? ITEM_INFO[item].limit : 0;
}

void stack_take(stack_t *s, int count) {
    if (count >= s->count) *s = (stack_t){0};
    else s->count -= count;
}

static const uint8_t personal[4] = {0, 1, 3, 4}; // 2x2 cells inside the shared grid

int inventory_index(int window, int slot) {
    int slots = inventory_slots(window);
    if (slot < 0 || slot >= slots) return INV_INVALID;
    if (window == WIN_PLAYER) {
        if (!slot) return INV_RESULT;
        if (slot <= 4) return INV_GRID + personal[slot - 1];
        if (slot <= 8) return INV_ARMOR + slot - 5;
        if (slot == 45) return INV_OFFHAND;
        slots = 45;
    } else if (slot < slots - 36) {
        if (window == WIN_TABLE) return slot ? INV_GRID + slot - 1 : INV_RESULT;
        return INV_GRID + slot;
    }
    return slot < slots - 9 ? INV_LOCKED : INV_HOTBAR + slot - (slots - 9);
}

// Grid addresses are disjoint in time. This also lets a drag use one small
// bitset. Never cache a station stack between packets, even during a drag.
static stack_t *cell(inventory_t *inv, int i) {
    if (i >= INV_GRID && i < INV_HOTBAR) {
        if (inv->window == WIN_CHEST) return &g_game.chests[inv->station].slots[i - INV_GRID];
        if (inv->window == WIN_FURNACE) return &g_game.furnaces[inv->station].slots[i - INV_GRID];
    }
    return &inv->s[i];
}

stack_t inventory_view(const inventory_t *inv, int slot) {
    int i = inventory_index(inv->window, slot);
    if (i == INV_LOCKED) return (stack_t){I_LOCKED, 1};
    return i < 0 ? (stack_t){0} : *cell((inventory_t *)inv, i);
}

#include "recipes.inc"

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

static int grid_cells(inventory_t *inv, stack_t **cells) {
    if (inv->window == WIN_TABLE) {
        for (int i = 0; i < 9; ++i) cells[i] = &inv->s[INV_GRID + i];
        return 9;
    }
    for (int i = 0; i < 4; ++i) cells[i] = &inv->s[INV_GRID + personal[i]];
    return 4;
}

void inventory_update_result(inventory_t *inv) {
    if (inv->window >= WIN_CHEST) return;
    stack_t *cells[9], grid[9];
    int n = grid_cells(inv, cells);
    for (int i = 0; i < n; ++i) grid[i] = *cells[i];
    inv->s[INV_RESULT] = craft_match(grid, n == 9 ? 3 : 2);
}

// ResultSlot.onTake: one of each ingredient, then the result is recomputed.
static void consume_ingredients(inventory_t *inv) {
    stack_t *cells[9];
    int n = grid_cells(inv, cells);
    inventory_update_result(inv); // the grid is still whole: this is what was crafted
    g_game.story.gear |= craft_gear(inv->s[INV_RESULT].item);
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
    inv->window = WIN_TABLE;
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

// Zero means read-only for this item. Equippable blocks such as carved
// pumpkins can stack in storage, but only one can be worn.
static int capacity(const inventory_t *inv, int i, int item) {
    if (i <= INV_RESULT || !item) return 0;
    if (i >= INV_ARMOR) return ITEM_INFO[item].armor_slot == 5 + i - INV_ARMOR;
    if (i < INV_HOTBAR) {
        if (item == I_LOG) return 0;
        if (inv->window == WIN_FURNACE &&
            !(i == INV_GRID ? furnace_input(item) : i == INV_GRID + 1 && furnace_fuel(item))) return 0;
    }
    return stack_limit(item);
}

static stack_t *range_slot(inventory_t *inv, int slot) {
    int i = inventory_index(inv->window, slot);
    return i > INV_RESULT ? cell(inv, i) : NULL;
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

// All ranges exclude the source and the locked main inventory.
static void quick_move(inventory_t *inv, int i) {
    stack_t *s = cell(inv, i);
    if (!s->count) return;
    int end = inv->window ? inventory_slots(inv->window) : 45;
    if (i < INV_HOTBAR || i >= INV_ARMOR) {
        bool reverse = inv->window == WIN_CHEST || (inv->window == WIN_FURNACE && i == INV_GRID + 2);
        move_to(inv, s, end - 9, end, reverse);
    } else if (inv->window == WIN_PLAYER) {
        int armor = ITEM_INFO[s->item].armor_slot;
        if (armor && !inv->s[INV_ARMOR + armor - 5].count)
            transfer(s, &inv->s[INV_ARMOR + armor - 5], 1);
        else if (i == INV_OFFHAND) move_to(inv, s, 36, 45, false);
    } else if (s->item != I_LOG) {
        if (inv->window == WIN_FURNACE) {
            if (furnace_input(s->item)) transfer(s, cell(inv, INV_GRID), s->count);
            else if (furnace_fuel(s->item)) transfer(s, cell(inv, INV_GRID + 1), s->count);
        } else {
            int first = inv->window == WIN_TABLE ? 1 : 0;
            move_to(inv, s, first, first + 9, false);
        }
    }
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
    stack_t *s = cell(inv, i);
    int limit = capacity(inv, i, c->item);
    if (!c->count) transfer(s, c, button ? (s->count + 1) / 2 : s->count);
    else if (!limit) {
        // A matching carried stack can collect from a furnace result.
        if (s->item == c->item) transfer(s, c, s->count);
    } else if (!s->count || s->item == c->item) {
        int room = limit - s->count;
        transfer(c, s, button && room > 0 ? 1 : room);
    } else if (c->count <= limit) swap(c, s);
}

static int drag_target(inventory_t *inv, int i) {
    stack_t *c = &inv->s[INV_CURSOR];
    int limit = capacity(inv, i, c->item);
    if (!limit) return 0;
    stack_t *s = cell(inv, i);
    return (!s->count || s->item == c->item) ? limit : 0;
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
    if (!c->count || (prev && type != inv->drag >> 2) ||
        (type == 2 && (!creative || c->item == I_LOG))) { end_drag(inv); return; }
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
            if (type < 2 && drag_target(inv, i)) pickup(inv, i, type);
            return;
        }
        int limit = stack_limit(c->item), each = type == 0 ? c->count / (n ? n : 1) : type == 1 ? 1 : limit;
        int left = c->count;
        for (int i = 0; i < INV_STORE; ++i) {
            if (!(set >> i & 1) || (type != 2 && c->count < n)) continue;
            limit = drag_target(inv, i);
            if (!limit) continue;
            stack_t *s = cell(inv, i);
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
    if (i == INV_INVALID || !c->count || (i >= 0 && cell(inv, i)->count)) return;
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
    stack_t *s = cell(inv, i);
    if (i == INV_RESULT) {
        // The result can be taken into an empty slot but never replaced.
        if (s->count && !h->count) {
            *h = *s;
            consume_ingredients(inv);
        }
        return;
    }
    if (!h->count) { swap(h, s); return; }
    int limit = capacity(inv, i, h->item);
    if (!limit) return;
    if (h->count <= limit) swap(h, s);
    else if (!s->count) transfer(h, s, limit);
    else {
        // A stacked helmet block displaces worn gear. Refuse if the
        // displaced stack cannot be returned without dropping it.
        if (!fits(inv, *s, 36, 45)) return;
        move_to(inv, s, 36, 45, false);
        transfer(h, s, limit);
    }
}

static void throw_slot(inventory_t *inv, int i, int button) {
    if (i < 0) return;
    stack_t *s = cell(inv, i);
    if (s->item == I_LOG) return;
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
    if (slot != -999 && slot != -1 && (slot < 0 || slot >= inventory_slots(inv->window))) return false;
    if (mode == 5) {
        if (button > 10) return false;
        drag(inv, slot, button, creative);
        inventory_update_result(inv);
        return true;
    }
    if (inv->drag) { end_drag(inv); return true; } // swallowed, like vanilla
    // Craft only what the grid makes now: a story flag or a restored grid can
    // leave the preview stale. The client then mispredicts and is resynced.
    inventory_update_result(inv);
    stack_t *c = &inv->s[INV_CURSOR];
    int i = inventory_index(inv->window, slot);
    switch (mode) {
    case 0:
    case 1:
        if (button > 1) return false;
        if (slot == -999 && c->item != I_LOG) stack_take(c, button ? 1 : c->count); // dropped
        else if (i == INV_INVALID) break;
        else if (mode == 0) pickup(inv, i, button);
        else if (i == INV_RESULT) quick_craft(inv);
        else if (i > INV_RESULT) quick_move(inv, i);
        break;
    case 2:
        if (button > 8 && button != 40) return false;
        if (i == INV_INVALID) return false;
        swap_hotbar(inv, i, button);
        break;
    case 3:
        if (button != 2) return false;
        if (creative && !c->count && i >= 0) {
            stack_t *s = cell(inv, i);
            if (s->count && s->item != I_LOG) *c = (stack_t){s->item, (uint8_t)stack_limit(s->item)};
        }
        break;
    case 4:
        if (button > 1) return false;
        if (!c->count && i != INV_INVALID) throw_slot(inv, i, button);
        break;
    case 6:
        if (button > 1) return false;
        pickup_all(inv, slot, button);
        break;
    }
    inventory_update_result(inv);
    return true;
}
