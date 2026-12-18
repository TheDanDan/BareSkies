// Crafting and furnace rules, included by inventory.c. Story recipes follow
// section 5 of design/story-arena/round5/A_final.md.
typedef struct {
    uint16_t result;
    uint8_t count, width, height, gate; // width 0: shapeless, cells end at the first 0
    uint16_t cells[9];
} recipe_t;

enum { GATE_NONE, GATE_METAL, GATE_RITUAL };

// Items without a name in game.h or gen_survival.h (tools/test_recipes.js
// checks every id against minecraft-data 1.21.8).
enum {
    RI_SAND=59, RI_COAL_BLOCK=83, RI_RAW_IRON_BLOCK=84, RI_RAW_COPPER_BLOCK=85,
    RI_RAW_GOLD_BLOCK=86, RI_IRON_BLOCK=90, RI_COPPER_BLOCK=91, RI_GOLD_BLOCK=92,
    RI_DIAMOND_BLOCK=93, RI_SANDSTONE=198, RI_COBBLESTONE_SLAB=288, RI_CLAY=330,
    RI_QUARTZ=865, RI_QUARTZ_BLOCK=453, RI_IRON_HELMET=921, RI_DIAMOND_HELMET=925,
    RI_CLAY_BALL=981, RI_GLOWSTONE_DUST=1011
};

#define P UINT16_MAX        // any planks, independently per cell
#define F (UINT16_MAX - 1)  // soup food: apple, glow berries, mushroom or fungus
#define G (UINT16_MAX - 2)  // glowstone: mining it gives dust, the block also counts
#define S I_STICK
#define C I_COBBLESTONE
#define FE I_IRON_INGOT
#define CU I_COPPER_INGOT
#define DI I_DIAMOND

#define TOOLS(m, pick, axe, shovel, sword) \
    { pick, 1, 3,3, 0, {m,m,m, 0,S,0, 0,S,0} }, \
    { axe, 1, 2,3, 0, {m,m, m,S, 0,S} }, \
    { shovel, 1, 1,3, 0, {m,S,S} }, \
    { sword, 1, 1,3, 0, {m,m,S} }
// Helmet, chestplate, leggings and boots have consecutive ids.
#define ARMOR(m, helmet) \
    { helmet, 1, 3,2, 0, {m,m,m, m,0,m} }, \
    { helmet + 1, 1, 3,3, 0, {m,0,m, m,m,m, m,m,m} }, \
    { helmet + 2, 1, 3,3, 0, {m,m,m, m,0,m, m,0,m} }, \
    { helmet + 3, 1, 3,2, 0, {m,0,m, m,0,m} }
// Nine items to a block and back: saves hotbar slots.
#define BLOCK(item, block) \
    { block, 1, 3,3, 0, {item,item,item, item,item,item, item,item,item} }, \
    { item, 9, 1,1, 0, {block} }

static const recipe_t recipes[] = {
    { I_OAK_PLANKS, 4, 1,1, 0, {I_OAK_LOG} },
    { I_BIRCH_PLANKS, 4, 1,1, 0, {I_BIRCH_LOG} },
    { I_SPRUCE_PLANKS, 4, 1,1, 0, {I_SPRUCE_LOG} },
    { I_CHERRY_PLANKS, 4, 1,1, 0, {I_CHERRY_LOG} },
    { I_DARK_OAK_PLANKS, 4, 1,1, 0, {I_DARK_OAK_LOG} },
    { I_ACACIA_PLANKS, 4, 1,1, 0, {I_ACACIA_LOG} },
    { I_JUNGLE_PLANKS, 4, 1,1, 0, {I_JUNGLE_LOG} },
    { I_CRIMSON_PLANKS, 4, 1,1, 0, {I_CRIMSON_STEM} },
    { I_WARPED_PLANKS, 4, 1,1, 0, {I_WARPED_STEM} },
    { S, 4, 1,2, 0, {P,P} },
    { I_CRAFTING_TABLE, 1, 2,2, 0, {P,P,P,P} },
    { I_FURNACE, 1, 3,3, 0, {C,C,C, C,0,C, C,C,C} },
    { I_TORCH, 4, 1,2, 0, {I_COAL,S} },
    { I_CHEST, 1, 3,3, 0, {P,P,P, P,0,P, P,P,P} },
    { I_LADDER, 3, 3,3, 0, {S,0,S, S,S,S, S,0,S} },

    TOOLS(P, I_WOODEN_PICKAXE, I_WOODEN_AXE, I_WOODEN_SHOVEL, I_WOODEN_SWORD),
    TOOLS(C, I_STONE_PICKAXE, I_STONE_AXE, I_STONE_SHOVEL, I_STONE_SWORD),
    TOOLS(FE, I_IRON_PICKAXE, I_IRON_AXE, I_IRON_SHOVEL, I_IRON_SWORD),
    TOOLS(DI, I_DIAMOND_PICKAXE, I_DIAMOND_AXE, I_DIAMOND_SHOVEL, I_DIAMOND_SWORD),
    { I_IRON_HOE, 1, 2,3, 0, {FE,FE, 0,S, 0,S} },
    { I_DIAMOND_HOE, 1, 2,3, 0, {DI,DI, 0,S, 0,S} },
    ARMOR(FE, RI_IRON_HELMET),
    ARMOR(DI, RI_DIAMOND_HELMET),

    // Story. Upgrades and charms are shapeless and fit the 2x2 grid.
    { I_IRON_PICKAXE, 1, 0,0, 0, {FE,FE,FE, I_STONE_PICKAXE} },
    { I_IRON_SWORD, 1, 0,0, 0, {FE,FE, I_STONE_SWORD} },
    { I_HOOK, 1, 0,0, 0, {FE,FE, CU, S} },
    { I_LONG_HOOK, 1, 0,0, 0, {I_HOOK, DI} },
    { I_LONG_HOOK, 1, 0,0, GATE_RITUAL, {I_HOOK, G, G} },
    { I_GUST, 1, 0,0, 0, {I_PEARLESCENT_FROGLIGHT, CU,CU,CU} },
    { I_GUST, 1, 0,0, GATE_RITUAL, {G, CU,CU,CU} },
    { I_ANCHOR, 1, 0,0, 0, {I_LODESTONE, FE,FE,FE} },
    { I_ANCHOR, 1, 0,0, GATE_RITUAL, {G, FE,FE,FE} },
    { I_BELL, 1, 0,0, GATE_METAL, {CU,CU,CU, FE} },
    { I_SOUP, 4, 0,0, 0, {F, F} },

    // Building blocks.
    { RI_COBBLESTONE_SLAB, 6, 3,1, 0, {C,C,C} },
    { RI_SANDSTONE, 1, 2,2, 0, {RI_SAND,RI_SAND,RI_SAND,RI_SAND} },
    { I_GLOWSTONE, 1, 2,2, 0, {RI_GLOWSTONE_DUST,RI_GLOWSTONE_DUST,RI_GLOWSTONE_DUST,RI_GLOWSTONE_DUST} },
    { RI_QUARTZ_BLOCK, 1, 2,2, 0, {RI_QUARTZ,RI_QUARTZ,RI_QUARTZ,RI_QUARTZ} },
    { RI_CLAY, 1, 2,2, 0, {RI_CLAY_BALL,RI_CLAY_BALL,RI_CLAY_BALL,RI_CLAY_BALL} },
    BLOCK(I_COAL, RI_COAL_BLOCK),
    BLOCK(I_IRON_INGOT, RI_IRON_BLOCK),
    BLOCK(I_COPPER_INGOT, RI_COPPER_BLOCK),
    BLOCK(I_GOLD_INGOT, RI_GOLD_BLOCK),
    BLOCK(I_DIAMOND, RI_DIAMOND_BLOCK),
    BLOCK(I_RAW_IRON, RI_RAW_IRON_BLOCK),
    BLOCK(I_RAW_COPPER, RI_RAW_COPPER_BLOCK),
    BLOCK(I_RAW_GOLD, RI_RAW_GOLD_BLOCK)
};
#undef TOOLS
#undef ARMOR
#undef BLOCK
#undef S
#undef C
#undef FE
#undef CU
#undef DI

static bool ingredient(uint16_t want, uint16_t item) {
    switch (want) {
    case P:
        return item == I_OAK_PLANKS || item == I_BIRCH_PLANKS ||
               item == I_SPRUCE_PLANKS || item == I_CHERRY_PLANKS ||
               item == I_DARK_OAK_PLANKS || item == I_ACACIA_PLANKS || item == I_JUNGLE_PLANKS ||
               item == I_CRIMSON_PLANKS || item == I_WARPED_PLANKS;
    case F:
        return item == I_APPLE || item == I_GLOW_BERRIES || item == I_RED_MUSHROOM ||
               item == I_BROWN_MUSHROOM || item == I_CRIMSON_FUNGUS || item == I_WARPED_FUNGUS;
    case G:
        return item == RI_GLOWSTONE_DUST || item == I_GLOWSTONE;
    default:
        return want == item;
    }
}
#undef P
#undef F
#undef G

// Each occupied cell is one ingredient. No recipe has two ingredient classes
// that accept the same item, so taking the first free one is exact.
static bool shapeless_match(const recipe_t *r, const stack_t *grid, int cells) {
    unsigned used = 0;
    for (int i = 0; i < cells; ++i) {
        if (!grid[i].count) continue;
        int k = 0;
        while (k < 9 && r->cells[k] && ((used >> k & 1) || !ingredient(r->cells[k], grid[i].item))) ++k;
        if (k == 9 || !r->cells[k]) return false;
        used |= 1u << k;
    }
    int wanted = 0;
    while (wanted < 9 && r->cells[wanted]) ++wanted;
    return used == (1u << wanted) - 1;
}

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
        if ((r->gate == GATE_METAL && !g_game.story.metal) ||
            (r->gate == GATE_RITUAL && !g_game.story.ritual)) continue;
        if (!r->width) {
            if (shapeless_match(r, grid, width * width)) return (stack_t){r->result, r->count};
            continue;
        }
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

// Story flags for tools the world has earned, so the Log can reissue them.
static uint16_t craft_gear(uint16_t item) {
    switch (item) {
    case I_IRON_PICKAXE: case I_DIAMOND_PICKAXE: return G_PICK;
    case I_IRON_SWORD: case I_DIAMOND_SWORD: return G_SWORD;
    case I_HOOK: return G_HOOK;
    case I_LONG_HOOK: return G_LONG;
    case I_GUST: return G_GUST;
    case I_ANCHOR: return G_ANCHOR;
    case I_BELL: return G_BELL;
    default: return 0;
    }
}

bool furnace_input(int item) { return item == I_RAW_IRON || item == I_RAW_COPPER || item == I_RAW_GOLD; }

// 200 ticks smelt one ore: 8 per coal, 2 per log.
int furnace_fuel(int item) {
    switch (item) {
    case I_COAL: return 1600;
    case RI_COAL_BLOCK: return 16000;
    case I_OAK_LOG: case I_BIRCH_LOG: case I_SPRUCE_LOG: case I_CHERRY_LOG:
    case I_DARK_OAK_LOG: case I_ACACIA_LOG: case I_JUNGLE_LOG: return 400;
    default: return 0;
    }
}
