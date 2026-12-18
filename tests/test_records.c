// Player records, reconnects and power cuts through the real server core,
// persistence and flash backend (simulated flash).
#include <stdlib.h>
#include <stdio.h>
#include "../src/server.c"
#include "../pico/persist_flash.c"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); exit(1); } } while (0)

static uint32_t ms = 100000;
static int health_sent, food_sent, held_sent;
static char kicked[64];
uint32_t net_millis(void) { return ms; }
uint32_t net_micros(void) { static uint32_t us; return us += 10000; }
uint32_t net_random32(void) { return WORLD_SEED; }
void log_printf(const char *fmt, ...) {}
void net_flush(int c) {}
void net_close(int c) {}

bool net_send(int c, const void *data, int len) {
    rbuf_t r;
    rb_init(&r, data, len);
    rb_varint(&r);
    if (s_conn[c].compress && rb_varint(&r)) return true;
    int id = rb_varint(&r);
    if (r.err) return true;
    if (s_conn[c].state == ST_LOGIN && id == S_LOGIN_DISCONNECT) {
        int n = rb_string_limit(&r, kicked, sizeof kicked - 1, sizeof kicked - 1);
        kicked[r.err ? 0 : n] = 0;
    } else if (s_conn[c].state != ST_PLAY) {
    } else if (id == S_SET_HEALTH) {
        health_sent = (int)rb_f32(&r);
        food_sent = rb_varint(&r);
    } else if (id == S_SET_HELD) {
        held_sent = rb_varint(&r);
    }
    return true;
}

static uint8_t buf[512];
static wbuf_t w;
static void begin(int c, int id) {
    wb_init(&w, buf + 5, sizeof buf - 5);
    if (s_conn[c].compress) wb_varint(&w, 0);
    wb_varint(&w, id);
}
static void deliver(int c) {
    CHECK(!w.overflow);
    int n = varint_size(w.len);
    uint8_t *p = buf + 5 - n;
    varint_put(p, w.len);
    server_on_data(c, p, w.len + n);
}
static void packet(int c, int id, int value) {
    begin(c, id);
    if (value >= 0) wb_varint(&w, value);
    deliver(c);
}
static void login(int c, const char *name) {
    server_on_open(c);
    begin(c, 0);
    wb_varint(&w, MC_PROTOCOL_VERSION);
    wb_string(&w, "localhost");
    wb_u16(&w, 25565);
    wb_varint(&w, 2);
    deliver(c);
    begin(c, 0);
    wb_string(&w, name);
    wb_i64(&w, 0);
    wb_i64(&w, c);
    deliver(c);
}
static void join(int c, const char *name) {
    kicked[0] = 0;
    login(c, name);
    CHECK(!s_conn[c].closing);
    packet(c, 3, -1);
    packet(c, C_CFG_KNOWN_PACKS, 0);
    packet(c, C_CFG_FINISH_ACK, -1);
    packet(c, C_CFG_FINISH_ACK, -1);
    CHECK(s_conn[c].in_world && s_conn[c].record);
    packet(c, C_ACCEPT_TELEPORT, s_conn[c].tp_id);
}
static void move(int c, double x, double y, double z, bool ground) {
    begin(c, C_MOVE_POS);
    wb_f64(&w, x); wb_f64(&w, y); wb_f64(&w, z);
    wb_bool(&w, ground);
    deliver(c);
}
static void use_item(int c) {
    begin(c, 0x40);
    wb_varint(&w, 0); wb_varint(&w, 1);
    wb_f32(&w, 0); wb_f32(&w, 0);
    deliver(c);
}
static void release_item(int c) {
    begin(c, C_PLAYER_ACTION);
    wb_varint(&w, 5);
    wb_position(&w, 0, 0, 0);
    wb_u8(&w, 0);
    wb_varint(&w, 2);
    deliver(c);
}

// Idle time between ticks, where saves happen.
static void idle(uint32_t advance) {
    ms += advance;
    for (int i = 0; i < 16; ++i) server_idle();
}
// Serial of the newest image in flash: goes up by one for every save.
static uint32_t saves(void) {
    int s = newest_slot();
    CHECK(s >= 0);
    return (uint32_t)slot_serial(s);
}
static void settle(void) { server_tick(); while (s_tick % TICKS_PER_SECOND) server_tick(); idle(11000); }

static void power_off(void) {
    memset(&g_game, 0x5A, sizeof g_game);
    edits_clear();
}
static void boot(void) {
    power_ops = -1;
    ms += 5000;
    server_init();
}

static int count(const stack_t *s, int n, int item) {
    int total = 0;
    for (int i = 0; i < n; ++i)
        if (s[i].item == item) total += s[i].count;
    return total;
}
// Every copy of an item anywhere in the saved world.
static int world_items(int item) {
    int n = 0;
    for (int i = 0; i < CHEST_COUNT; ++i) n += count(g_game.chests[i].slots, 9, item);
    for (int i = 0; i < FURNACE_COUNT; ++i) n += count(g_game.furnaces[i].slots, 3, item);
    for (int i = 0; i < SAVE_PLAYERS; ++i) n += count(g_game.players[i].slots, INV_STORE, item);
    return n;
}

static bool same_items(const stack_t *a, const stack_t *b) {
    for (int i = INV_RESULT + 1; i < INV_STORE; ++i)
        if (a[i].count != b[i].count || (a[i].count && a[i].item != b[i].item)) return false;
    return true;
}

static void reconnect(void) {
    join(0, "Alice");
    conn_t *p = &s_conn[0];
    CHECK(health_sent == 20 && food_sent == 20 && !held_sent);
    stack_t want[INV_STORE] = {0};
    want[INV_HOTBAR + 3] = (stack_t){I_APPLE, 5};
    want[INV_OFFHAND] = (stack_t){I_HOOK, 1};
    for (int i = 0; i < 4; ++i) want[INV_ARMOR + i] = (stack_t){I_IRON_INGOT, (uint8_t)(i + 1)};
    want[INV_CURSOR] = (stack_t){I_BELL, 1};
    want[INV_GRID + 8] = (stack_t){I_SOUP, 4}; // a table-only cell
    memcpy(p->inv.s, want, sizeof want);
    p->inv.held = 3;
    for (int i = 0; i < 9; ++i) // a full hotbar keeps the cursor and grid where they are
        if (i != 3) p->inv.s[INV_HOTBAR + i] = want[INV_HOTBAR + i] = (stack_t){I_DIRT, 64};
    for (int i = 0; i < 4; ++i) {
        static const int cells[4] = {0, 1, 3, 4};
        p->inv.s[INV_GRID + cells[i]] = want[INV_GRID + cells[i]] = (stack_t){I_DIRT, 64};
    }
    p->inv.window = WIN_TABLE;
    hurt(0, 13, HURT_GENERIC);
    p->food = 11;
    p->hunger = 77;
    life_void(&p->life, ms);
    life_void(&p->life, ms);
    ms += 30000;
    p->life.safe_fall = false;
    // Leave mid-fall: the damage is still owed.
    move(0, 10.5, 200, -3.25, false);
    move(0, 10.5, 190, -3.25, false);
    CHECK(p->life.peak >= 200 && !p->life.grounded);
    server_on_close(0);
    CHECK(count(g_game.players[0].slots, INV_STORE, I_BELL) == 1 && !g_game.players[0].slots[INV_RESULT].count);
    CHECK(world_items(I_APPLE) == 5);
    idle(0); // the disconnect forces a save without waiting for quiet

    power_off();
    boot();
    ms += VOID_STREAK_MS * 3; // time offline doesn't end the streak
    join(0, "Alice");
    CHECK(same_items(p->inv.s, want));
    CHECK(p->inv.held == 3 && held_sent == 3 && !p->inv.window);
    CHECK(p->x == 10.5 && p->y == 190 && p->z == -3.25);
    CHECK(p->life.health == 7 && health_sent == 7 && p->food == 11 && food_sent == 11 && p->hunger >= 77);
    CHECK(p->life.void_streak == 2 && ms - p->life.void_ms == 30000);
    CHECK(!p->life.grounded && p->life.peak >= 200);
    move(0, 10.5, 189, -3.25, true);
    CHECK(p->life.health == 2);          // 11 blocks: the landing still hurts
    CHECK(world_items(I_APPLE) == 5);
    server_on_close(0);
    join(0, "Alice");
    CHECK(world_items(I_APPLE) == 5 && count(p->inv.s, INV_STORE, I_APPLE) == 5);

    // A second login with a live name is refused and takes nothing.
    login(1, "Alice");
    CHECK(s_conn[1].closing && !s_conn[1].record);
    server_on_close(1);
    CHECK(count(p->inv.s, INV_STORE, I_APPLE) == 5);
    server_on_close(0);
}

// Alice moves a stack into a chest, places a block and the story advances; power
// fails after `cut` flash operations of that save. The reboot must find either
// all of it or none of it.
static bool power_cut(int cut, bool prepared) {
    memset(flash, 0xff, sizeof flash);
    boot();
    join(0, "Alice");
    conn_t *p = &s_conn[0];
    p->inv.s[INV_HOTBAR] = (stack_t){I_APPLE, 9};
    for (int i = 0; i < 700; ++i) // several flash sectors
        CHECK(edits_put(i % 64, 100 + i / 64, 0, 1));
    CHECK(persist_save() && persist_save()); // both slots hold the before state
    power_ops = cut;
    g_game.chests[0].slots[0] = p->inv.s[INV_HOTBAR];
    p->inv.s[INV_HOTBAR] = (stack_t){0};
    g_game.story.voices = 1;
    CHECK(edits_put(1, 200, 1, 9));
    if (prepared) { // erase ahead, one sector per idle pass, then the urgent save
        persist_request();
        ms += 11000;
        while (persist_prepare()) {}
        persist_poll(ms);
    } else {
        persist_save();
    }
    bool completed = power_ops != -2;
    power_off();
    boot();
    bool before = !g_game.story.voices && edits_get(1, 200, 1) < 0 && !g_game.chests[0].slots[0].count &&
                  count(g_game.players[0].slots, INV_STORE, I_APPLE) == 9;
    bool after = g_game.story.voices == 1 && edits_get(1, 200, 1) == 9 && g_game.chests[0].slots[0].count == 9 &&
                 !count(g_game.players[0].slots, INV_STORE, I_APPLE);
    CHECK(before != after);
    CHECK(world_items(I_APPLE) == 9 && edits_get(0, 100, 0) == 1);
    CHECK(completed ? after : true);
    return completed;
}

static void power_cuts(void) {
    for (int prepared = 0; prepared < 2; ++prepared) {
        int cut = 0;
        while (!power_cut(cut, prepared)) ++cut;
        CHECK(cut > 20); // every erase and page program was interrupted once
    }
}

static void full_records(void) {
    memset(flash, 0xff, sizeof flash);
    boot();
    char name[8];
    for (int i = 0; i < SAVE_PLAYERS; ++i) {
        snprintf(name, sizeof name, "Crew%d", i);
        join(0, name);
        s_conn[0].inv.s[INV_HOTBAR] = (stack_t){I_APPLE, (uint8_t)(i + 1)};
        server_on_close(0);
    }
    int apples = SAVE_PLAYERS * (SAVE_PLAYERS + 1) / 2;
    login(0, "Ninth");
    CHECK(s_conn[0].closing && strstr(kicked, "crew list"));
    server_on_close(0);
    CHECK(world_items(I_APPLE) == apples);
    join(0, "Crew3"); // known names always get in
    CHECK(count(s_conn[0].inv.s, INV_STORE, I_APPLE) == 4);
    s_conn[0].inv.s[INV_HOTBAR] = (stack_t){0};
    // Empty handed but online: still not up for grabs.
    login(1, "Ninth");
    CHECK(s_conn[1].closing);
    server_on_close(1);
    server_on_close(0);
    join(1, "Ninth"); // now Crew3's empty record can be taken
    CHECK(!count(s_conn[1].inv.s, INV_STORE, I_APPLE) && world_items(I_APPLE) == apples - 4);
    login(0, "Crew3");
    CHECK(s_conn[0].closing);
    server_on_close(0);
    server_on_close(1);

    // Two newcomers racing for the one spare record: only one is admitted.
    memset(&g_game.players[5], 0, sizeof g_game.players[5]);
    memset(&g_game.players[3], 0, sizeof g_game.players[3]);
    strcpy(g_game.players[3].name, "Keeper");
    g_game.players[3].slots[INV_HOTBAR] = (stack_t){I_BELL, 1};
    login(0, "Early");
    login(1, "Later");
    CHECK(!s_conn[0].closing && !s_conn[1].closing);
    for (int c = 0; c < 2; ++c) {
        packet(c, 3, -1);
        packet(c, C_CFG_KNOWN_PACKS, 0);
        packet(c, C_CFG_FINISH_ACK, -1);
        packet(c, C_CFG_FINISH_ACK, -1);
    }
    CHECK(s_conn[0].in_world && !s_conn[1].in_world && s_conn[1].closing);
    server_on_close(1);
    server_on_close(0);
}

static void live_saves(void) {
    memset(flash, 0xff, sizeof flash);
    boot();
    join(0, "Alice");
    conn_t *p = &s_conn[0];
    // A direct save mid-tick (story commits do this) takes the live inventory.
    p->inv.s[INV_HOTBAR] = (stack_t){I_APPLE, 3};
    CHECK(persist_save() && count(g_game.players[0].slots, INV_STORE, I_APPLE) == 3);
    g_game.chests[1].slots[0] = p->inv.s[INV_HOTBAR];
    p->inv.s[INV_HOTBAR] = (stack_t){0};
    CHECK(persist_save() && world_items(I_APPLE) == 3);

    // Changes nobody reports are noticed within a second and saved once quiet.
    settle();
    uint32_t before = saves();
    for (int i = 0; i < 100; ++i) { server_tick(); idle(50); }
    CHECK(saves() == before);            // nothing changed: no wear
    g_game.furnaces[2].burn = 100;       // timers alone don't count
    settle();
    CHECK(saves() == before);
    g_game.furnaces[2].slots[2] = (stack_t){I_IRON_INGOT, 1};
    settle();
    CHECK(saves() == before + 1);
    power_off();
    CHECK(s_conn[0].used);
    boot();
    CHECK(g_game.furnaces[2].slots[2].count == 1 && world_items(I_APPLE) == 3);

    // Rejoin spam can't force saves closer together than the debounce.
    join(0, "Alice");
    idle(11000);
    before = saves();
    for (int i = 0; i < 20; ++i) {
        server_on_close(0);
        idle(100);
        join(0, "Alice");
    }
    CHECK(saves() - before <= 1);

    // Without any idle time the tick still saves.
    p->inv.s[INV_HOTBAR] = (stack_t){I_APPLE, 1};
    before = saves();
    for (int i = 0; i < 1000; ++i) { ms += 50; server_tick(); p->last_rx = ms; }
    CHECK(saves() > before);

    // A new world starts with nothing, even though players are still connected.
    begin(0, C_CHAT_COMMAND);
    wb_string(&w, "newworld confirm");
    deliver(0);
    server_tick();
    CHECK(!s_conn[0].used && !g_game.players[0].name[0] && !world_items(I_APPLE));
    power_off();
    boot();
    CHECK(!g_game.players[0].name[0] && !world_items(I_APPLE));
}

static void food(void) {
    memset(flash, 0xff, sizeof flash);
    boot();
    join(0, "Alice");
    conn_t *p = &s_conn[0];
    // Keep this hour-long hunger test free of damage from ambient spawns.
    entities[0].kind = ENT_ALLAY;
    double x = p->x, y = p->y, z = p->z;
    for (int i = 0; i < 100; ++i) server_tick(); // standing still costs nothing
    int idle_hunger = p->hunger;
    CHECK(idle_hunger <= 2);
    for (int i = 0; i <= HUNGER_TICKS; ++i) {
        move(0, x + (i & 1) * 0.1, y, z, true);
        server_tick();
        p->last_rx = ms;
    }
    CHECK(p->food == 19 && food_sent == 19);
    for (int i = 0; i < 40 * HUNGER_TICKS; ++i) {
        p->active_at = s_tick;
        server_tick();
        p->last_rx = ms;
    }
    CHECK(p->food == FOOD_FLOOR && p->life.health == 20); // never starves or stops sprinting

    p->inv.s[INV_HOTBAR] = (stack_t){I_APPLE, 2};
    use_item(0);
    for (int i = 0; i < EAT_TICKS - 1; ++i) server_tick();
    CHECK(p->food == FOOD_FLOOR && p->inv.s[INV_HOTBAR].count == 2);
    server_tick();
    CHECK(p->food == FOOD_FLOOR + 4 && food_sent == FOOD_FLOOR + 4 && p->inv.s[INV_HOTBAR].count == 1);
    use_item(0);
    release_item(0); // let go early: nothing eaten
    for (int i = 0; i < EAT_TICKS; ++i) server_tick();
    CHECK(p->food == FOOD_FLOOR + 4 && p->inv.s[INV_HOTBAR].count == 1);
    use_item(0);
    packet(0, C_SET_CARRIED_ITEM, -1);
    p->inv.held = 1; // switching away cancels
    for (int i = 0; i < EAT_TICKS; ++i) server_tick();
    CHECK(p->inv.s[INV_HOTBAR].count == 1);
    p->inv.held = 0;
    use_item(0);
    server_on_close(0); // leaving mid-bite neither eats nor duplicates
    join(0, "Alice");
    for (int i = 0; i < EAT_TICKS; ++i) server_tick();
    CHECK(p->inv.s[INV_HOTBAR].count == 1 && p->food == FOOD_FLOOR + 4);
    records_feed(0, 40);
    CHECK(p->food == 20);
    use_item(0); // full: no eating
    CHECK(!p->eat);
    p->food = 8;
    hurt(0, 40, HURT_GENERIC);
    CHECK(p->food == 20 && food_sent == 20 && p->inv.s[INV_HOTBAR].count == 1);
    server_on_close(0);
}

int main(void) {
    memset(flash, 0xff, sizeof flash);
    boot();
    reconnect();
    power_cuts();
    full_records();
    live_saves();
    food();
    return 0;
}
