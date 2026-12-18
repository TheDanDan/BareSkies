// Exercise all seven click modes in each menu through the framed decoder.
// The test deliberately omits predictions so every mutation needs a resync.
static void inventory_drag(int win, int type, int a, int b) {
    click(win, -999, type * 4, 5, false);
    click(win, a, type * 4 + 1, 5, false);
    click(win, b, type * 4 + 1, 5, false);
    click(win, -999, type * 4 + 2, 5, false);
    CHECK(mirror_matches());
}

static void inventory_use(int c, int x) {
    begin(c, C_USE_ITEM_ON);
    wb_varint(&w, 0);
    wb_position(&w, x, 200, 0);
    wb_varint(&w, 1);
    for (int k = 0; k < 3; ++k) wb_f32(&w, 0.5f);
    wb_bool(&w, false); wb_bool(&w, false); wb_varint(&w, 1);
    deliver();
}

static void inventory_action(int action, int x) {
    begin(0, C_PLAYER_ACTION);
    wb_varint(&w, action);
    wb_position(&w, x, 200, 0);
    wb_u8(&w, 1); wb_varint(&w, 1);
    deliver();
}

static void inventory_modes(int win, int hot, int first) {
    inventory_t *v = &s_conn[0].inv;
    *v = (inventory_t){.state = 32767};
    v->s[INV_HOTBAR] = (stack_t){I_COAL, 12};
    if (win) inventory_use(0, win);
    else send_inventory(0);
    CHECK(v->window == win && !v->state && mirror_matches());
    for (int i = hot - 27; i < hot; ++i) CHECK(is_locked(mirror.slots[i]));
    CHECK(inventory_index(win, win == WIN_PLAYER ? 46 : hot + 9) == INV_INVALID);
    click(win, hot, 1, 0, false);
    CHECK(mirror.cursor.count == 6 && mirror.slots[hot].count == 6);
    inventory_drag(win, 0, first, hot + 1);
    CHECK(mirror.slots[first].count == 3 && mirror.slots[hot + 1].count == 3);
    click(win, hot, 0, 0, false);
    inventory_drag(win, 1, first, hot + 1);
    CHECK(mirror.slots[first].count == 4 && mirror.cursor.count == 4);
    click(win, hot, 0, 6, false);
    CHECK(mirror.cursor.count == 12 && !mirror.slots[first].count);
    click(win, -999, 1, 0, false);
    CHECK(mirror.cursor.count == 11);
    click(win, first, 0, 0, false);
    click(win, first, 40, 2, false);
    CHECK(v->s[INV_OFFHAND].count == 11 && !mirror.slots[first].count);
    click(win, first, 40, 2, false);
    click(win, first, 2, 2, false);
    CHECK(mirror.slots[hot + 2].count == 11 && !mirror.slots[first].count);
    click(win, hot + 2, 0, 4, false);
    CHECK(mirror.slots[hot + 2].count == 10);
    click(win, hot + 2, 2, 3, false);
    CHECK(!v->s[INV_CURSOR].count);
    s_conn[0].gamemode = 1;
    click(win, hot + 2, 2, 3, false);
    CHECK(mirror.cursor.count == 64);
    inventory_drag(win, 2, first, hot + 1);
    CHECK(!mirror.cursor.count && mirror.slots[first].count == 64 && mirror.slots[hot + 1].count == 64);
    s_conn[0].gamemode = 0;
    click(win, hot + 2, 1, 4, false);
    click(win, hot + 1, 1, 4, false);
    click(win, first, 0, 1, false);
    CHECK(mirror_matches() && !mirror.slots[first].count);
    int dest = win == WIN_CHEST ? hot + 8 : hot;
    CHECK(mirror.slots[dest].count == 64);
    if (win) {
        click(win, dest, 1, 1, false);
        CHECK(mirror.slots[first].count == 64);
        click(win, first, 0, 0, false);
        mirror.cursor = (stack_t){0}; // the empty-cursor prediction is exact
        click(win, -999, 0, 0, false);
        CHECK(!mirror.cursor.count && mirror_matches());
    }
    packet(0, C_CONTAINER_CLOSE, win);
    CHECK(!v->window && mirror_matches());
}

static void inventory_packets(void) {
    for (int c = 0; c < 2; ++c) {
        s_conn[c] = (conn_t){.used=true, .state=ST_PLAY, .in_world=true, .compress=true,
                            .x=0.5, .y=200, .z=0.5, .life={.health=20}};
    }
    CHECK(world_set_block(1, 200, 0, B_CRAFTING_TABLE));
    CHECK(world_set_block(2, 200, 0, B_CHEST));
    CHECK(world_set_block(3, 200, 0, B_FURNACE));
    inventory_modes(WIN_PLAYER, 36, 1);
    inventory_modes(WIN_TABLE, 37, 1);
    inventory_modes(WIN_CHEST, 36, 0);
    inventory_modes(WIN_FURNACE, 30, 1);

    inventory_t *v = &s_conn[0].inv, *peer = &s_conn[1].inv;
    for (int k = 0; k < 4; ++k) {
        v->s[INV_HOTBAR] = (stack_t){921 + k, 1}; // iron helmet through boots
        click(0, 36, 0, 1, false);
        CHECK(v->s[INV_ARMOR + k].item == 921 + k && !v->s[INV_HOTBAR].count);
        click(0, 5 + k, 0, 1, false);
        CHECK(!v->s[INV_ARMOR + k].count && v->s[INV_HOTBAR].item == 921 + k);
    }
    s_conn[0].gamemode = 1;
    creative_slot(5, 922, 1);
    CHECK(!v->s[INV_ARMOR].count);
    creative_slot(5, 921, 1);
    CHECK(v->s[INV_ARMOR].item == 921);
    s_conn[0].gamemode = 0;
    v->s[INV_HOTBAR] = (stack_t){I_LOG, 1};
    inventory_action(3, 0); inventory_action(4, 0);
    click(0, 36, 1, 4, false);
    click(0, 36, 0, 0, false);
    click(0, -999, 0, 0, false);
    CHECK(v->s[INV_CURSOR].item == I_LOG);
    click(0, 36, 0, 0, false);

    v->s[INV_GRID] = (stack_t){I_OAK_LOG, 2};
    inventory_update_result(v);
    inventory_use(0, 2); inventory_use(1, 2);
    CHECK(peer->window == WIN_CHEST && peer->station == v->station);
    click(2, 36, 0, 1, false);
    click(2, 0, 0, 2, false);
    CHECK(v->s[INV_HOTBAR].item == I_LOG);
    stack_t *chest = g_game.chests[v->station].slots;
    v->s[INV_HOTBAR + 1] = (stack_t){I_DIAMOND, 7};
    int old = peer->state;
    click(2, 37, 0, 1, false);
    CHECK(peer->state == old + 1 && chest[0].count == 7 && !v->s[INV_HOTBAR + 1].count);
    CHECK(v->s[INV_GRID].item == I_OAK_LOG && v->s[INV_GRID].count == 2);
    click(2, 0, 1, 4, true); // stale discard
    CHECK(chest[0].count == 7 && mirror_matches());
    click(2, 0, 0, 0, false);
    CHECK(v->s[INV_CURSOR].count == 7 && !chest[0].count);
    begin(1, C_CONTAINER_CLICK); // race a second withdrawal against the first
    wb_varint(&w, 2); wb_varint(&w, peer->state - 1);
    wb_u16(&w, 0); wb_u8(&w, 0); wb_varint(&w, 0); wb_varint(&w, 0); wb_bool(&w, false);
    deliver();
    CHECK(!peer->s[INV_CURSOR].count && !chest[0].count);
    click(2, 0, 0, 0, false);
    server_on_close(1);
    CHECK(chest[0].count == 7 && !peer->s[INV_GRID].count);
    packet(0, C_CONTAINER_CLOSE, 2);
    s_conn[0].gamemode = 1;
    inventory_action(0, 2); // even creative cannot destroy occupied storage
    CHECK(world_get_block(2,200,0) == B_CHEST && chest[0].count == 7);
    inventory_use(0, 2);
    click(2, 0, 0, 1, false);
    inventory_action(0, 2);
    CHECK(!chest[0].count && world_get_block(2,200,0) == B_CHEST);
    packet(0, C_CONTAINER_CLOSE, 2);
    inventory_action(0, 2);
    CHECK(world_get_block(2,200,0) == B_AIR && v->s[INV_HOTBAR + 8].count == 7);
    s_conn[0].gamemode = 0;

    inventory_use(0, 3);
    furnace_t *f = &g_game.furnaces[v->station];
    v->s[INV_HOTBAR] = (stack_t){I_RAW_IRON, 3};
    click(3, 1, 0, 2, false);
    click(3, 2, 0, 2, false);
    CHECK(!f->slots[1].count && !f->slots[2].count);
    click(3, 30, 0, 1, false);
    CHECK(f->slots[0].count == 3 && !v->s[INV_HOTBAR].count);
    f->cook = 100;
    click(3, 0, 0, 2, false);
    CHECK(!f->cook && v->s[INV_HOTBAR].count == 3);
    click(3, 0, 0, 2, false);
    f->slots[2] = (stack_t){I_IRON_INGOT, 5};
    click(3, 2, 1, 0, false);
    CHECK(mirror.cursor.count == 3 && f->slots[2].count == 2);
    click(3, 2, 0, 0, false);
    CHECK(mirror.cursor.count == 5 && !f->slots[2].count);
    click(3, 2, 0, 0, false);
    CHECK(!f->slots[2].count && v->s[INV_CURSOR].count == 5);
    s_conn[0].x += 20;
    click(3, 0, 0, 1, false);
    CHECK(!v->window && mirror_matches() && f->slots[0].count == 3);
    CHECK(storage_blocked(3,200,0));
    s_conn[0].x -= 20;
    *v = (inventory_t){0};
    inventory_use(0, 1);
    v->s[INV_GRID] = (stack_t){I_BIRCH_LOG, 1};
    inventory_update_result(v);
    CHECK(world_set_block(1,200,0,B_AIR));
    click(1, 0, 0, 1, false);
    CHECK(!v->window && v->s[INV_HOTBAR].item == I_BIRCH_LOG && !v->s[INV_RESULT].count);
    memset(seen, 0, sizeof seen);
    edits_clear();
    puts("Inventory packets: all seven modes, four menus, shared viewers and mining passed");
}
