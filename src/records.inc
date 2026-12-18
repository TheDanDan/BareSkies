// Player records (g_game.players), keyed by name. A record is authoritative while
// its player is offline; while online the connection is, and every save refreshes
// the record first, so one image never holds an item twice. Also the food rules.
#define HUNGER_TICKS 1800   // moving ticks per food point (90 s)
#define FOOD_FLOOR   7      // the client stops sprinting at 6: hunger never gets there
#define EAT_TICKS    32

static uint32_t s_records_hash;

_Static_assert(sizeof ((saved_player_t *)0)->slots == sizeof ((inventory_t *)0)->s,
               "a record holds the whole inventory");

static __attribute__((noinline)) uint32_t records_mix(uint32_t h, const void *data, uint32_t n) { // FNV-1a
    for (const uint8_t *p = data; n--; ++p) h = (h ^ *p) * 16777619u;
    return h;
}

// Changes worth saving. Positions and timers (furnace burn, hunger, void streak,
// coordinates) are left out: they ride along with the next save or the one a
// disconnect requests.
static uint32_t records_hash(void) {
    uint32_t h = records_mix(2166136261u, g_world.phase, sizeof g_world.phase);
    h = records_mix(h, &g_game, offsetof(game_t, furnaces)); // story and chests
    for (int i = 0; i < FURNACE_COUNT; ++i) {
        const furnace_t *f = &g_game.furnaces[i];
        h = records_mix(h, &f->pos, sizeof f->pos);
        h = records_mix(h, f->slots, sizeof f->slots);
    }
    for (int i = 0; i < SAVE_PLAYERS; ++i)
        h = records_mix(h, &g_game.players[i], offsetof(saved_player_t, hunger));
    return h;
}

static bool records_online(int record) {
    for (int i = 0; i < MAX_CONNS; ++i)
        if (s_conn[i].used && s_conn[i].record == record) return true;
    return false;
}

// The record for name, else one it may take: an unused one, or an offline one
// carrying nothing. NULL when the others all hold someone's items.
static saved_player_t *records_slot(const char *name) {
    saved_player_t *unused = NULL, *bare = NULL;
    for (int i = SAVE_PLAYERS; i--; ) { // ends on the lowest unused one
        saved_player_t *r = &g_game.players[i];
        if (!strcmp(r->name, name)) return r;
        if (!r->name[0]) { unused = r; continue; }
        int k = 0;
        // The Log is automatically reissued. It cannot permanently fill
        // the crew list when a visitor leaves with no other possessions.
        while (k < INV_STORE && (!r->slots[k].count || r->slots[k].item == I_LOG)) ++k;
        if (k == INV_STORE && !records_online(i + 1)) bare = r;
    }
    return unused ? unused : bare;
}

static bool records_admit(const char *name) { return records_slot(name) != NULL; }

// noinline: one copy of the soft-float code for every coordinate.
static __attribute__((noinline)) int32_t records_fixed(double v) {
    return fabs(v) < 8e6 ? (int32_t)(v * FP) : 0; // clients may claim up to 3e7
}
static __attribute__((noinline)) double records_real(int32_t v) { return v * (1.0 / FP); }

static void records_store(int c) {
    const conn_t *p = &s_conn[c];
    if (!p->record) return;
    saved_player_t *r = &g_game.players[p->record - 1];
    uint32_t since = net_millis() - p->life.void_ms;
    bool streak = p->life.void_streak && since < VOID_STREAK_MS;
    int32_t fall = p->life.grounded ? 0 : records_fixed(p->life.peak - p->y);
    r->health = p->life.health;
    r->food = p->food;
    r->streak = streak ? p->life.void_streak : 0;
    r->void_remaining = streak ? VOID_STREAK_MS - since : 0;
    r->held = p->inv.held;
    r->safe_fall = p->life.safe_fall || p->gamemode; // rejoining in survival mid-flight
    r->hunger = p->hunger;
    r->fall = fall > 0xFFFF ? 0xFFFF : fall > 0 ? fall : 0;
    r->x = records_fixed(p->x); r->y = records_fixed(p->y); r->z = records_fixed(p->z);
    memcpy(r->slots, p->inv.s, sizeof r->slots);
    r->slots[INV_RESULT] = (stack_t){0};  // derived from the grid, never owned
}

static void records_snapshot(void) {
    for (int c = 0; c < MAX_CONNS; ++c)
        if (s_conn[c].used && s_conn[c].in_world) records_store(c);
}

static void records_init(void) {
    s_records_hash = records_hash();
    persist_presave = records_snapshot;
}

// Called on a fresh connection at spawn with an empty inventory.
static void records_join(int c) {
    conn_t *p = &s_conn[c];
    saved_player_t *r = records_slot(p->name);
    if (!r) return;                       // can_join() admitted nobody without one
    p->record = (uint8_t)(r - g_game.players + 1);
    if (strcmp(r->name, p->name)) {       // new, or an abandoned empty record
        *r = (saved_player_t){0};
        memcpy(r->name, p->name, sizeof r->name);
        records_store(c);
        return;
    }
    p->x = records_real(r->x); p->y = records_real(r->y); p->z = records_real(r->z);
    p->life.health = r->health && r->health <= 20 ? r->health : 20;
    p->life.void_streak = r->streak <= 3 ? r->streak : 3;
    p->life.void_ms = net_millis() - (VOID_STREAK_MS - r->void_remaining);
    p->life.safe_fall = r->safe_fall;
    p->life.peak = p->y + records_real(r->fall);
    p->life.grounded = !r->fall;
    p->food = r->food <= 20 ? r->food : 20;
    p->hunger = r->hunger;
    memcpy(p->inv.s, r->slots, sizeof p->inv.s);
    p->inv.held = r->held % 9;
    inventory_update_result(&p->inv);
}

static void records_leave(int c) {
    conn_t *p = &s_conn[c];
    if (!p->record) return;
    inventory_close(&p->inv);   // what doesn't fit stays in the saved grid and cursor
    records_store(c);
    p->record = 0;
    persist_request();
}

static void records_feed(int c, int points) {
    conn_t *p = &s_conn[c];
    int food = p->food + points;
    p->food = food > 20 ? 20 : (uint8_t)food;
    send_health(c);
}

static int records_food(int item) {
    return item == I_APPLE ? 4 : item == I_GLOW_BERRIES ? 2 : 0;
}

static void records_use(int c, int hand) {
    conn_t *p = &s_conn[c];
    if (p->gamemode || p->food >= 20 || !records_food(inventory_hand(&p->inv, hand)->item)) return;
    p->eat = EAT_TICKS;
    p->eat_slot = (uint8_t)(inventory_hand(&p->inv, hand) - p->inv.s);
}

static void records_tick(void) {
    for (int c = 0; c < MAX_CONNS; ++c) {
        conn_t *p = &s_conn[c];
        if (!p->used || !p->in_world || p->gamemode) continue;
        if (s_tick - p->active_at <= 1 && ++p->hunger >= HUNGER_TICKS) {
            p->hunger = 0;
            if (p->food > FOOD_FLOOR) { --p->food; send_health(c); }
        }
        if (!p->eat || --p->eat) continue;
        stack_t *s = &p->inv.s[p->eat_slot];
        int points = records_food(s->item);
        // Switching away cancels.
        if (!points || !s->count || (p->eat_slot != INV_OFFHAND && p->eat_slot != INV_HOTBAR + p->inv.held))
            continue;
        stack_take(s, 1);
        records_feed(c, points);
        send_inventory(c);
    }
    if (s_tick % TICKS_PER_SECOND) return;
    records_snapshot();
    uint32_t h = records_hash();
    if (h != s_records_hash) { s_records_hash = h; persist_mark_dirty(); }
}
