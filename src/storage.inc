// Shared menus hold only station indices. Server callbacks are serialized,
// so a click edits the current world stacks once, then publishes to peers.
static station_t *storage_pos(int window, int i) {
    return window == WIN_CHEST ? &g_game.chests[i].pos : &g_game.furnaces[i].pos;
}

static bool storage_viewing(int c, int window, int i) {
    const conn_t *p = &s_conn[c];
    return p->in_world && p->inv.window == window && p->inv.station == i;
}

static bool storage_busy(int window, int i) {
    if (window == WIN_FURNACE && g_game.furnaces[i].burn) return true;
    stack_t *slots = window == WIN_CHEST ? g_game.chests[i].slots : g_game.furnaces[i].slots;
    for (int k = 0; k < inventory_slots(window) - 36; ++k)
        if (slots[k].count) return true;
    for (int c = 0; c < MAX_CONNS; ++c)
        if (storage_viewing(c, window, i)) return true;
    return false;
}

static void storage_changed(int c, int old_input) {
    inventory_t *inv = &s_conn[c].inv;
    // Replacing the input between smelting ticks must not transfer progress.
    bool reset = false;
    if (inv->window == WIN_FURNACE) {
        furnace_t *f = &g_game.furnaces[inv->station];
        if (f->slots[0].item != old_input && f->cook) {
            f->cook = 0;
            reset = true;
        }
    }
    persist_mark_dirty();
    for (int k = 0; k < MAX_CONNS; ++k) {
        if (!storage_viewing(k, inv->window, inv->station)) continue;
        if (k != c) send_inventory(k);
        if (reset) furnace_sync(k);
    }
}

// Check on clicks too, before the next tick can run after movement.
static bool storage_valid(int c, int slot) {
    conn_t *p = &s_conn[c];
    int window = p->inv.window;
    bool table = window == WIN_TABLE;
    station_t *pos = table ? &p->table : storage_pos(window, p->inv.station);
    int block = table ? B_CRAFTING_TABLE : window == WIN_CHEST ? B_CHEST : B_FURNACE;
    if (pos->used && in_reach(p, pos->x, pos->y, pos->z) &&
        world_get_block(pos->x, pos->y, pos->z) == block) return true;
    // An overfull table may need rearranging before close. Leave the grid
    // accessible but refuse the result once the table is gone or out of reach.
    if (!inventory_close(&p->inv)) {
        if (slot != 0) return true;
        send_inventory(c);
        return false;
    }
    wb_varint(pk(S_CLOSE_CONTAINER), window);
    pk_send(c);
    send_inventory(c);
    return false;
}

static void storage_tick(void) {
    for (int c = 0; c < MAX_CONNS; ++c)
        if (s_conn[c].in_world && s_conn[c].inv.window) storage_valid(c, -1);
}

static bool storage_matches(const station_t *p, int x, int y, int z) {
    return p->used && p->x == x && p->y == y && p->z == z;
}

static int storage_count(int window) {
    return window == WIN_CHEST ? CHEST_COUNT : FURNACE_COUNT;
}

static bool storage_open(int c, int x, int y, int z, int state) {
    if (state != B_CHEST && state != B_FURNACE) return false;
    inventory_t *inv = &s_conn[c].inv;
    if (inv->window) return true;
    int window = state == B_CHEST ? WIN_CHEST : WIN_FURNACE;
    int free_slot = -1, i;
    for (i = 0; i < storage_count(window); ++i) {
        station_t *p = storage_pos(window, i);
        if (storage_matches(p, x, y, z)) break;
        if (free_slot < 0 && (!p->used || !storage_busy(window, i))) free_slot = i;
    }
    if (i == storage_count(window)) {
        if (free_slot < 0) {
            system_chat(c, "All stations of this kind are busy. Empty and close one first.");
            return true;
        }
        i = free_slot;
        if (window == WIN_CHEST) g_game.chests[i] = (chest_t){0};
        else g_game.furnaces[i] = (furnace_t){0};
        *storage_pos(window, i) = (station_t){x, z, y, 1};
    }
    inv->drag = inv->drag_set = 0;
    inv->window = window;
    inv->station = i;
    show_menu(c);
    return true;
}

static bool storage_blocked(int x, int y, int z) {
    for (int w = WIN_CHEST; w <= WIN_FURNACE; ++w)
        for (int i = 0; i < storage_count(w); ++i)
            if (storage_matches(storage_pos(w, i), x, y, z) && storage_busy(w, i)) return true;
    return false;
}
