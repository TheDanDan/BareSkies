#include <stddef.h>
#include "survival.h"

int stack_limit(int item) {
    return item > 0 && item < (int)(sizeof ITEM_INFO / sizeof *ITEM_INFO) ? ITEM_INFO[item].limit : 0;
}

void stack_take(stack_t *s, int count) {
    if (count >= s->count) *s = (stack_t){0};
    else s->count -= count;
}

// Both menus have 46 slots. The table replaces armor/offhand with five more
// inputs and shifts the shared storage and hotbar up by one network slot.
stack_t *inventory_slot(inventory_t *inv, int slot) {
    if (slot < 0 || slot >= SLOT_COUNT) return NULL;
    if (!inv->window || !slot) return &inv->slots[slot];
    return slot <= 9 ? &inv->grid[slot - 1] : &inv->slots[slot - 1];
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

static void transfer(stack_t *src, stack_t *dst, int amount) {
    int room = space(dst, src->item);
    if (amount > room) amount = room;
    if (amount <= 0) return;
    dst->item = src->item;
    dst->count += amount;
    stack_take(src, amount);
}

static void store_range(inventory_t *inv, stack_t *src, int first, int end, bool merge) {
    for (int i = first; i < end && src->count; ++i) {
        stack_t *dst = &inv->slots[i];
        if ((dst->count != 0) == merge) transfer(src, dst, src->count);
    }
}

static void store(inventory_t *inv, stack_t *src) {
    for (int merge = 1; merge >= 0; --merge) {
        store_range(inv, src, HOTBAR, OFFHAND, merge);
        store_range(inv, src, MAIN, HOTBAR, merge);
    }
}

void inventory_add(inventory_t *inv, stack_t item) {
    store(inv, &item); // no item entities: excess is lost
}

static void update_result(inventory_t *inv) {
    inv->slots[0] = craft_match(inventory_slot(inv, 1), inv->window ? 3 : 2);
}

static bool return_stack(inventory_t *inv, stack_t s) {
    if (!s.count) return true;
    store(inv, &s);
    store_range(inv, &s, 1, 5, true);
    store_range(inv, &s, 1, 5, false);
    if (s.count) transfer(&s, &inv->cursor, s.count);
    return !s.count;
}

// Stage the whole close. If all five overflow slots fill, the original
// window, result and cursor must still be usable. Server callbacks are serial.
bool inventory_close(inventory_t *inv) {
    static inventory_t next;
    next = *inv;
    next.window = 0;
    next.cursor = (stack_t){0};
    for (int i = 1; i <= 4; ++i) next.slots[i] = (stack_t){0};
    for (int i = 0; i < 9; ++i) next.grid[i] = (stack_t){0};
    for (int i = 0; i < 9; ++i)
        if (!return_stack(&next, inv->grid[i])) return false;
    for (int i = 1; i <= 4; ++i)
        if (!return_stack(&next, inv->slots[i])) return false;
    if (!return_stack(&next, inv->cursor)) return false;
    update_result(&next);
    *inv = next;
    return true;
}

static void craft(inventory_t *inv, int mode, int button) {
    stack_t result = inv->slots[0];
    while (result.count && inv->slots[0].item == result.item) {
        stack_t batch = result;
        if (mode == 1) {
            // Never consume ingredients for a partial batch.
            int room = 0;
            for (int i = MAIN; i < OFFHAND && room < batch.count; ++i)
                room += space(&inv->slots[i], batch.item);
            if (room < batch.count) return;
            store(inv, &batch);
        } else {
            stack_t *dst = mode == 2 ? &inv->slots[HOTBAR + button] : &inv->cursor;
            if (space(dst, batch.item) < batch.count) return;
            transfer(&batch, dst, batch.count);
        }
        for (int i = 1; i <= (inv->window ? 9 : 4); ++i)
            stack_take(inventory_slot(inv, i), 1);
        update_result(inv);
        if (mode != 1) return;
    }
}

static void swap(stack_t *a, stack_t *b) {
    stack_t tmp = *a;
    *a = *b;
    *b = tmp;
}

bool inventory_click(inventory_t *inv, int slot, int button, int mode) {
    if (mode != 0 && mode != 1 && mode != 2 && mode != 4) return false;
    if (button < 0 || button > (mode == 2 ? 8 : 1)) return false;
    stack_t *cursor = &inv->cursor;
    if (mode == 0 && slot == -999) {
        stack_take(cursor, button ? 1 : cursor->count);
        return true;
    }
    stack_t *s = inventory_slot(inv, slot);
    if (!s || (mode == 4 && cursor->count)) return false;
    if (!slot) {
        if (mode == 4) return false;
        craft(inv, mode, button);
        return true;
    }
    bool armor = !inv->window && slot >= 5 && slot < MAIN;
    if (mode == 0) {
        if (!cursor->count) {
            transfer(s, cursor, button ? (s->count + 1)/2 : s->count);
        } else if (!armor || ITEM_INFO[cursor->item].armor_slot == slot) {
            if (s->count && s->item != cursor->item) swap(cursor, s);
            else transfer(cursor, s, button ? 1 : cursor->count);
        }
    } else if (mode == 1) {
        int index = slot - inv->window;
        int equip = ITEM_INFO[s->item].armor_slot;
        if (index < MAIN || index == OFFHAND) store(inv, s);
        else if (!inv->window && equip && !inv->slots[equip].count)
            transfer(s, &inv->slots[equip], 1);
        else {
            int start = index < HOTBAR ? HOTBAR : MAIN;
            int end = index < HOTBAR ? OFFHAND : HOTBAR;
            store_range(inv, s, start, end, true);
            store_range(inv, s, start, end, false);
        }
    } else if (mode == 2) {
        stack_t *bar = &inv->slots[HOTBAR + button];
        if (!armor || !bar->count || ITEM_INFO[bar->item].armor_slot == slot) swap(bar, s);
    } else {
        stack_take(s, button ? s->count : 1);
    }
    if (slot <= (inv->window ? 9 : 4)) update_result(inv);
    return true;
}
