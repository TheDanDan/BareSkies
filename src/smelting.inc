// Furnaces live in g_game and run whether or not anyone watches. The inventory
// stream opens them, handles clicks and drops; this advances them and reports
// progress to viewers. A furnace whose block is missing or masked just waits.
#define SM_S_CONTAINER_DATA 0x13
enum { SM_COOK_TICKS = 200 };

// Lit, facing and unlit states of the furnace block surround its default state.
static bool sm_placed(const furnace_t *f) {
    uint16_t b = world_get_block(f->pos.x, f->pos.y, f->pos.z);
    return b >= B_FURNACE - 1 && b <= B_FURNACE + 6;
}

static bool sm_valid(stack_t s) { return !s.count || s.count <= stack_limit(s.item); }

static uint16_t sm_result(uint16_t item) {
    if (!furnace_input(item)) return 0;
    return item == I_RAW_IRON ? I_IRON_INGOT : item == I_RAW_COPPER ? I_COPPER_INGOT : I_GOLD_INGOT;
}

// The item the next smelt would give, or 0 if the input or output forbids it.
static uint16_t sm_ready(const furnace_t *f) {
    stack_t in = f->slots[0], out = f->slots[2];
    uint16_t result = in.count && sm_valid(in) ? sm_result(in.item) : 0;
    if (result && out.count && (out.item != result || out.count >= stack_limit(result))) return 0;
    return result;
}

// Window property values: burn left, fuel total, cook progress, cook total.
static void furnace_sync(int c) {
    conn_t *p = &s_conn[c];
    if (!p->used || !p->in_world || p->inv.window != WIN_FURNACE || p->inv.station >= FURNACE_COUNT) return;
    const furnace_t *f = &g_game.furnaces[p->inv.station];
    if (!f->pos.used) return;
    const uint16_t value[4] = { f->burn, f->fuel_time, f->cook, SM_COOK_TICKS };
    for (int i = 0; i < 4; ++i) {
        wbuf_t *w = pk(SM_S_CONTAINER_DATA);
        wb_varint(w, p->inv.window);
        wb_u16(w, (uint16_t)i);
        wb_u16(w, value[i]);
        pk_send(c);
    }
}

// One tick, in the order of vanilla AbstractFurnaceBlockEntity. True if a slot changed.
static bool sm_step(furnace_t *f) {
    stack_t *fuel = &f->slots[1], *out = &f->slots[2];
    uint16_t result = sm_ready(f);
    bool changed = false;
    if (f->burn) --f->burn;
    if (!f->burn && result && fuel->count && sm_valid(*fuel)) {
        int time = furnace_fuel(fuel->item);
        if (time) {
            f->burn = f->fuel_time = (uint16_t)time;
            stack_take(fuel, 1);
            changed = true;
        }
    }
    if (!result) f->cook = 0;
    else if (!f->burn) f->cook = f->cook > 2 ? f->cook - 2 : 0; // the fire went out
    else if (++f->cook >= SM_COOK_TICKS) {
        f->cook = 0;
        *out = (stack_t){result, (uint8_t)(out->count + 1)};
        stack_take(&f->slots[0], 1);
        changed = true;
    }
    return changed;
}

static void smelting_tick(void) {
    static uint16_t gear; // crafting can't reach persist: save new gear flags here
    if (gear != g_game.story.gear) {
        gear = g_game.story.gear;
        persist_mark_dirty();
    }
    for (int i = 0; i < FURNACE_COUNT; ++i) {
        furnace_t *f = &g_game.furnaces[i];
        if (!f->pos.used || (!f->burn && !f->cook && !(f->slots[0].count && f->slots[1].count)) ||
            !sm_placed(f)) continue;
        uint16_t burn = f->burn, cook = f->cook;
        bool items = sm_step(f);
        if (!items && burn == f->burn && cook == f->cook) continue;
        if (items) persist_mark_dirty(); // progress alone isn't worth a flash write
        // Progress goes out 5 times a second, lighting and stopping at once.
        bool now = items || !burn != !f->burn || (cook && !f->cook) || !(s_tick & 3);
        for (int c = 0; c < MAX_CONNS; ++c) {
            conn_t *p = &s_conn[c];
            if (!p->used || !p->in_world || p->inv.window != WIN_FURNACE || p->inv.station != i) continue;
            if (items) send_inventory(c);
            if (now) furnace_sync(c);
        }
    }
}
