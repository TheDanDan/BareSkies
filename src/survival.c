#include "survival.h"
#include "gen_data.h"
#include "config.h"

void life_spawn(life_t *life, double y) {
    *life = (life_t){ .peak = y, .health = 20, .grounded = true };
}

bool life_move(life_t *life, double y, bool grounded, bool creative) {
    if (!life->health) return false;
    int damage = 0;
    if (!creative) {
        if (y < VOID_Y) damage = life->health;
        else if (grounded && !life->grounded) {
            double fall = life->peak - y - 3;
            if (fall >= 20) damage = 20;
            else if (fall > 0) {
                damage = (int)fall;
                if (damage < fall) ++damage; // round up fractional blocks
            }
        }
    }
    if (grounded || creative || y > life->peak) life->peak = y;
    life->grounded = grounded;
    life->health -= damage > life->health ? life->health : damage;
    return damage != 0;
}

static const mining_info_t *block_info(uint16_t state) {
    int lo = 0, hi = sizeof MINING_INFO / sizeof *MINING_INFO - 1;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (MINING_INFO[mid].last_state < state) lo = mid + 1;
        else hi = mid;
    }
    return &MINING_INFO[lo];
}

static const tool_info_t *matching_tool(const mining_info_t *block, uint16_t item) {
    static const tool_info_t hand = { .speed = 1 };
    if (item && block->kind)
        for (unsigned i = 0; i < sizeof TOOL_INFO / sizeof *TOOL_INFO; ++i)
            if (TOOL_INFO[i].item == item && TOOL_INFO[i].kind == block->kind)
                return &TOOL_INFO[i];
    return &hand;
}

int mining_time(uint16_t state, uint16_t item) {
    const mining_info_t *b = block_info(state);
    if (state > MC_MAX_STATE_ID || b->hardness20 < 0) return -1;
    const tool_info_t *tool = matching_tool(b, item);
    int work = b->hardness20 * (tool->tier >= b->tier ? 30 : 100);
    int speed = 20 * tool->speed;
    int ticks = (work + speed - 1) / speed;
    return ticks <= 1 ? 0 : ticks * MS_PER_TICK;
}

uint16_t mining_drop(uint16_t state, uint16_t item, uint32_t roll) {
    const mining_info_t *b = block_info(state);
    if (state > MC_MAX_STATE_ID || b->hardness20 < 0 || matching_tool(b, item)->tier < b->tier) return 0;
    if (state == B_SHORT_GRASS || state == B_FERN) return roll % 8 == 0 ? I_WHEAT_SEEDS : 0;
    if (state >= FIRST_LEAF_STATE && state <= LAST_LEAF_STATE) {
        roll %= 200;
        if (roll < 10) return b->drop;
        if (roll < 14) return I_STICK;
        if (roll == 14 && (b->drop == I_OAK_SAPLING || b->drop == I_DARK_OAK_SAPLING)) return I_APPLE;
        return 0;
    }
    return b->drop;
}
