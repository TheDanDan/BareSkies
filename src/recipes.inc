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

bool furnace_input(int item) { return item == I_RAW_IRON || item == I_RAW_COPPER || item == I_RAW_GOLD; }
int furnace_fuel(int item) { return item == I_COAL ? 1600 : 0; }
