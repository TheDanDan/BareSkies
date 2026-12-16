#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "gen_survival.h"

enum { SLOT_COUNT = 46, MAIN = 9, HOTBAR = 36, OFFHAND = 45 };
typedef struct { uint16_t item; uint8_t count; } stack_t;
typedef struct {
    stack_t slots[SLOT_COUNT], cursor, grid[9];
    uint16_t state;
    uint8_t window;  // 0 player, 1 crafting table
} inventory_t;

int stack_limit(int item);
void stack_take(stack_t *s, int count);
stack_t *inventory_slot(inventory_t *inv, int slot);
void inventory_add(inventory_t *inv, stack_t item);
bool inventory_close(inventory_t *inv);
stack_t craft_match(const stack_t *grid, int width);
bool inventory_click(inventory_t *inv, int slot, int button, int mode);

// Expected milliseconds before latency allowance, -1 for unbreakable.
int mining_time(uint16_t state, uint16_t item);
uint16_t mining_drop(uint16_t state, uint16_t item, uint32_t roll);

typedef struct {
    double peak;
    uint8_t health;
    bool grounded;
} life_t;

void life_spawn(life_t *life, double y);
// Updates fall tracking and returns damage for the server to apply.
int life_move(life_t *life, double y, bool grounded, bool creative);
