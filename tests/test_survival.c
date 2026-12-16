#include <stdio.h>
#include <stdlib.h>
#include "gen_data.h"
#include "survival.h"

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #expr); \
    exit(EXIT_FAILURE); \
} } while (0)

static void clicks(void) {
    inventory_t inv = {0};
    stack_t *s = inv.slots;
    CHECK(stack_limit(I_COAL) == 64 && stack_limit(I_WOODEN_AXE) == 1);
    CHECK(stack_limit(-1) == 0 && stack_limit(65535) == 0);
    s[9] = (stack_t){I_COAL, 11};
    s[10] = (stack_t){I_COAL, 63};
    s[11] = (stack_t){I_DIRT, 5};
    CHECK(inventory_click(&inv, 9, 1, 0));
    CHECK(s[9].count == 5 && inv.cursor.count == 6);
    CHECK(inventory_click(&inv, 10, 0, 0));
    CHECK(s[10].count == 64 && inv.cursor.count == 5);
    CHECK(inventory_click(&inv, 12, 1, 0));
    CHECK(s[12].count == 1 && inv.cursor.count == 4);
    CHECK(inventory_click(&inv, 11, 0, 0));
    CHECK(s[11].item == I_COAL && inv.cursor.item == I_DIRT);
    CHECK(inventory_click(&inv, -999, 1, 0) && inv.cursor.count == 4);
    CHECK(inventory_click(&inv, -999, 0, 0) && !inv.cursor.item);
    CHECK(inventory_click(&inv, 10, 0, 1));
    CHECK(s[36].count == 64 && !s[10].item);
    CHECK(inventory_click(&inv, 36, 0, 1));
    CHECK(s[9].count == 64 && s[11].count == 9 && !s[36].count);
    s[44] = (stack_t){I_STONE_AXE, 1};
    CHECK(inventory_click(&inv, 11, 8, 2));
    CHECK(s[44].count == 9 && s[11].item == I_STONE_AXE);
    CHECK(inventory_click(&inv, 44, 0, 4) && s[44].count == 8);
    CHECK(inventory_click(&inv, 44, 1, 4) && !s[44].item);
    CHECK(!inventory_click(&inv, 11, 9, 2));
    CHECK(!inventory_click(&inv, 11, 0, 5));
    CHECK(!inventory_click(&inv, 46, 0, 0));
    inventory_add(&inv, (stack_t){I_STONE_AXE, 1});
    CHECK(inventory_click(&inv, 11, 0, 0));
    CHECK(inventory_click(&inv, 36, 0, 0));
    CHECK(s[36].count == 1 && inv.cursor.count == 1);
    inventory_close(&inv);
    CHECK(!inv.cursor.item && s[37].item == I_STONE_AXE);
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

    inventory_t inv = {.window = 1};
    CHECK(inventory_slot(&inv, 10) == &inv.slots[9]);
    CHECK(inventory_slot(&inv, 45) == &inv.slots[44]);
    stack_t stone = {I_COBBLESTONE, 2}, stick = {I_STICK, 2};
    inv.grid[1] = inv.grid[2] = inv.grid[5] = stone;
    inv.grid[4] = inv.grid[7] = stick;
    CHECK(craft_match(inv.grid, 3).item == I_STONE_AXE); // shifted, mirrored
    inv.grid[8] = stick;
    CHECK(!craft_match(inv.grid, 3).item);
    CHECK(inventory_click(&inv, 9, 1, 4));
    CHECK(inv.slots[0].item == I_STONE_AXE);
    CHECK(!inventory_click(&inv, 0, 0, 4) && inv.grid[1].count == 2);
    CHECK(!inventory_click(&inv, 0, 1, 4) && inv.grid[1].count == 2);
    CHECK(inventory_click(&inv, 0, 0, 0));
    CHECK(inv.cursor.item == I_STONE_AXE && inv.grid[1].count == 1);
    CHECK(inventory_click(&inv, 0, 0, 0) && inv.grid[1].count == 1);
    inventory_close(&inv);
    CHECK(!inv.window && !inv.slots[0].item && !inv.grid[1].item);
    CHECK(inv.slots[36].count == 3 && inv.slots[37].count == 2 && inv.slots[38].item == I_STONE_AXE);

    inv = (inventory_t){0};
    inv.cursor = (stack_t){I_SPRUCE_LOG, 20};
    CHECK(inventory_click(&inv, 4, 0, 0));
    CHECK(inv.slots[0].count == 4 && inv.slots[0].item == I_SPRUCE_PLANKS);
    CHECK(inventory_click(&inv, 0, 0, 1));
    CHECK(!inv.slots[4].count && !inv.slots[0].count);
    CHECK(inv.slots[36].count == 64 && inv.slots[37].count == 16);
    for (int i = MAIN; i < OFFHAND; ++i) inv.slots[i] = (stack_t){I_DIRT,64};
    inv.slots[36] = (stack_t){I_OAK_PLANKS,61};
    inv.cursor = (stack_t){I_OAK_LOG,2};
    CHECK(inventory_click(&inv, 1, 0, 0) && inventory_click(&inv, 0, 0, 1));
    CHECK(inv.slots[1].count == 2 && inv.slots[36].count == 61);
    inv.slots[36].count = 60;
    CHECK(inventory_click(&inv, 0, 0, 1));
    CHECK(inv.slots[1].count == 1 && inv.slots[36].count == 64);
}

static uint32_t random32(void) {
    static uint32_t seed = 75321;
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static int total(inventory_t *inv) {
    int n = 0;
    // Include hidden personal grid, armor and offhand even at the table.
    for (int i = 1; i <= SLOT_COUNT + 9; ++i) {
        stack_t s = i < SLOT_COUNT ? inv->slots[i] :
                    i == SLOT_COUNT ? inv->cursor : inv->grid[i - SLOT_COUNT - 1];
        CHECK((s.item == 0) == (s.count == 0) && s.count <= stack_limit(s.item));
        n += s.count;
    }
    return n;
}

static void anti_dupe(void) {
    // Use non-recipe items: actual crafting can multiply the number of items.
    const int items[] = {I_DIRT, I_APPLE, I_STONE_AXE, I_DIAMOND, I_WHEAT_SEEDS};
    const int modes[] = {0,0,0,1,2,4,5};
    for (int trial = 0; trial < 200; ++trial) {
        inventory_t inv = {.window = trial % 2};
        for (int i = MAIN; i < OFFHAND; ++i) {
            int item = items[random32()%5];
            inv.slots[i] = (stack_t){item, 1 + random32()%stack_limit(item)};
        }
        int before = total(&inv);
        for (int i = 0; i < 500; ++i) {
            int mode = modes[random32()%7];
            int slot = random32() % 50;
            int button = random32() % (mode == 2 ? 9 : 2);
            int dropped = 0;
            if (mode == 0 && slot == 49)
                dropped = button ? !!inv.cursor.count : inv.cursor.count;
            if (mode == 4 && slot > 0 && slot < SLOT_COUNT && !inv.cursor.count) {
                int n = inventory_slot(&inv, slot)->count;
                dropped = button ? n : !!n;
            }
            inventory_click(&inv, slot == 49 ? -999 : slot, button, mode);
            int after = total(&inv);
            CHECK(after == before - dropped);
            before = after;
        }
        inventory_close(&inv);
        CHECK(total(&inv) == before);
    }
}

static void full_table(void) {
    inventory_t inv = {.window = 1};
    for (int i = MAIN; i < OFFHAND; ++i) inv.slots[i] = (stack_t){I_DIRT,64};
    for (int i = 0; i < 5; ++i) inv.grid[i] = (stack_t){I_STONE_AXE,1};
    inv.cursor = (stack_t){I_APPLE,1};
    CHECK(!inventory_close(&inv) && inv.window && inv.grid[4].count && inv.cursor.item == I_APPLE);
    inv.slots[MAIN] = (stack_t){0};
    CHECK(inventory_close(&inv) && !inv.window && inv.cursor.item == I_APPLE);
    CHECK(inv.slots[MAIN].item == I_STONE_AXE && total(&inv) == 35*64 + 6);
    CHECK(inventory_close(&inv) && total(&inv) == 35*64 + 6);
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
    CHECK(life_move(&l, 110, true, false) == 7);
    CHECK(!life_move(&l, 110, true, false) && l.health == 20);
    CHECK(!life_move(&l, 105, false, false));
    CHECK(life_move(&l, 80, true, false) == 20);
    l.health = 0;
    CHECK(!life_move(&l, 100, true, false) && !l.health);
    life_spawn(&l, 120);
    CHECK(l.health == 20 && !life_move(&l, -20, false, true));
    CHECK(life_move(&l, -20, false, false) == 20);
    life_spawn(&l, 120);
    CHECK(l.health == 20 && l.grounded && l.peak == 120);
}

int main(void) {
    clicks();
    recipes();
    anti_dupe();
    full_table();
    mining();
    damage();
    puts("Survival checks passed, including 100000 random clicks");
    return 0;
}
