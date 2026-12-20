// Development only: /fight [hard|2|3] skips the story to the Wick arena.
// Included at the end of server.c, so it shares the story and arena scope.
static void fight_test(int c, const char *arg) {
    conn_t *p = &s_conn[c];
    bool hard = !strcmp(arg, "hard");
    int phase = !strcmp(arg, "2") ? 2 : !strcmp(arg, "3") ? 3 : 0;
    if (*arg && !hard && !phase) {
        system_chat(c, "\u00a7cUsage: /fight, /fight hard, /fight 2 or /fight 3");
        return;
    }
    if (!p->life.health || p->awaiting_tp) return;
    // End any attempt and any story scene in progress.
    for (int o = 0; o < MAX_CONNS; ++o) wick_leave(o);
    for (int i = 0; i < ENTITY_CAP; ++i) if (entities[i].kind) entity_remove(i);
    st_t.room = -1;
    st_bell.on = 0;
    st_burned = st_dusk = st_long = st_watch = 0;
    st_firing = st_early = 0;
    if (!watch->ritual) {
        watch->sanctuary = 0;
        watch->ritual = 1;
        st_pick_rooms();
        for (int i = 0; i < g_world.island_count; ++i) g_world.phase[i] = i != 0;
    }
    watch->voices = 7;
    watch->metal = 1;
    watch->boilers = 7;
    watch->boss_phase = (uint8_t)phase;
    watch->asleep = watch->ended = 0;
    watch->gear |= G_PICK | G_HOOK | G_LONG | G_ANCHOR | G_BELL | G_BLADE | G_SWORD;
    st_setup();
    wick_init(); // all 40 steps are in place at once
    game_refresh();

    // Replaces everything carried, so repeated use always starts equal.
    inventory_t *inv = &p->inv;
    memset(inv->s, 0, sizeof inv->s);
    inv->held = 0;
    inv->s[INV_HOTBAR] = (stack_t){hard ? I_IRON_SWORD : I_BLADE, 1};
    inv->s[INV_HOTBAR + 1] = (stack_t){I_LONG_HOOK, 1};
    inv->s[INV_HOTBAR + 2] = (stack_t){I_SOUP, 4};
    inv->s[INV_HOTBAR + 8] = (stack_t){I_LOG, 1};
    inv->s[INV_OFFHAND] = (stack_t){I_ANCHOR, 1};
    if (!hard) for (int i = 0; i < 4; ++i) inv->s[INV_ARMOR + i] = (stack_t){921 + i, 1}; // iron
    wb_varint(pk(S_SET_HELD), 0);
    pk_send(c);
    if (p->gamemode) handle_command(c, "gamemode survival");
    p->life.health = 20;
    p->food = 20;
    p->life.void_streak = 0;
    send_health(c);
    send_inventory(c);
    persist_mark_dirty();
    wk_port(c, 0, 224, 18);
    system_chat(c, "\u00a7eWalk forward onto the deck. Wick wakes after 3 seconds. Soup is in slot 3.");
}
