// Drive framed packets via the public transport callbacks. Include the core
// to inspect reservations and inventory without adding firmware test hooks.
#include <stdlib.h>
#include "../src/server.c"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); exit(1); } } while (0)

static int closed[MAX_CONNS], fail_after = -1, seen[128], damage_id, events[32];
static uint8_t chat[512];
static int chat_len;
static uint32_t us, ms = 100;
uint32_t net_millis(void) { return ms; }

// What the client shows: the last container contents plus its own predictions.
static struct { int window, state; stack_t slots[SLOT_COUNT], cursor; } mirror;
static bool respawn_screen = true;
static stack_t read_stack(rbuf_t *r) {
    int count = rb_varint(r);
    if (!count) return (stack_t){0};
    int item = rb_varint(r);
    CHECK(!rb_varint(r) && !rb_varint(r)); // no components
    return (stack_t){item, count};
}
uint32_t net_micros(void) { return us += 10000; }
void log_printf(const char *fmt, ...) {}
void net_flush(int c) {}
void net_close(int c) { ++closed[c]; }
bool persist_load(uint32_t *seed, uint8_t *phase) { (void)seed; (void)phase; return false; }
uint32_t net_random32(void) { return WORLD_SEED; }
bool persist_save(void) { return true; }
void persist_poll(uint32_t now) {}
void persist_mark_dirty(void) {}
void persist_request(void) {}
bool persist_prepare(void) { return false; }
bool persist_read_only(void) { return false; }

bool net_send(int c, const void *data, int len) {
    if (fail_after == 0) return false;
    if (fail_after > 0) --fail_after;
    // Single-buffer play packets. Chunk fragments are tested in test_core.
    if (c || s_conn[c].state != ST_PLAY) return true;
    CHECK(s_conn[c].compress);
    rbuf_t r;
    rb_init(&r, data, len);
    int n = rb_varint(&r);
    if (r.err || n != len - r.pos || rb_varint(&r)) return true;
    int id = rb_varint(&r);
    if (r.err || id < 0 || id >= 128) return true;
    ++seen[id];
    if (id == S_SYSTEM_CHAT) {
        chat_len = len - r.pos;
        CHECK(chat_len <= sizeof chat);
        rb_bytes(&r, chat, chat_len);
    } else if (id == S_DAMAGE_EVENT) {
        rb_varint(&r);
        damage_id = rb_varint(&r);
    } else if (id == S_CONTAINER_CONTENT) {
        mirror.window = rb_varint(&r);
        mirror.state = rb_varint(&r);
        int slots = mirror.window == WIN_CHEST ? 45 : mirror.window == WIN_FURNACE ? 39 : 46;
        CHECK(rb_varint(&r) == slots);
        for (int i = 0; i < slots; ++i) mirror.slots[i] = read_stack(&r);
        mirror.cursor = read_stack(&r); // every resync carries the cursor
        CHECK(!r.err && r.pos == r.len);
    } else if (id == S_GAME_EVENT) {
        int event = rb_u8(&r);
        if (event < 32) ++events[event];
    } else if (id == S_LOGIN) {
        rb_i32(&r); rb_bool(&r);
        int dims = rb_varint(&r);
        while (dims-- > 0) { char dim[64]; rb_string_limit(&r, dim, sizeof dim, 63); }
        rb_varint(&r); rb_varint(&r); rb_varint(&r); rb_bool(&r);
        respawn_screen = rb_bool(&r);
    }
    return true;
}

static uint8_t buf[1024];
static wbuf_t w;
static int conn;
static void begin(int c, int id) {
    conn = c;
    wb_init(&w, buf + 5, sizeof buf - 5);
    if (s_conn[c].compress) wb_varint(&w, 0);
    wb_varint(&w, id);
}
static void deliver(void) {
    CHECK(!w.overflow);
    int n = varint_size(w.len);
    uint8_t *p = buf + 5 - n;
    varint_put(p, w.len);
    server_on_data(conn, p, 1);
    server_on_data(conn, p + 1, w.len + n - 1);
}
static void packet(int c, int id, int value) {
    begin(c, id);
    if (value >= 0) wb_varint(&w, value);
    deliver();
}
static void handshake(int c) {
    server_on_open(c);
    begin(c, 0);
    wb_varint(&w, MC_PROTOCOL_VERSION);
    wb_string(&w, "localhost");
    wb_u16(&w, 25565);
    wb_varint(&w, 2);
    deliver();
    CHECK(s_conn[c].state == ST_LOGIN);
}
static void login(int c, const char *name) {
    handshake(c);
    begin(c, 0);
    wb_string(&w, name);
    wb_i64(&w, 0);
    wb_i64(&w, c);
    deliver();
}
static void finish(int c) {
    CHECK(s_conn[c].compress);
    packet(c, 3, -1);
    CHECK(s_conn[c].state == ST_CONFIG);
    packet(c, C_CFG_KNOWN_PACKS, 0);
    packet(c, C_CFG_FINISH_ACK, -1);
}
static void move(double y, bool ground) {
    begin(0, C_MOVE_POS);
    wb_f64(&w, 0.5);
    wb_f64(&w, y);
    wb_f64(&w, 0.5);
    wb_bool(&w, ground);
    deliver();
}

static bool equal(stack_t a, stack_t b) { return a.item == b.item && a.count == b.count; }
static bool is_locked(stack_t s) { return s.item == I_LOCKED && s.count == 1; }
static bool mirror_matches(void) {
    inventory_t *inv = &s_conn[0].inv;
    if (mirror.window != inv->window || mirror.state != inv->state) return false;
    for (int i = 0; i < inventory_slots(inv->window); ++i)
        if (!equal(mirror.slots[i], inventory_view(inv, i))) return false;
    return equal(mirror.cursor, inv->s[INV_CURSOR]);
}
// A click that predicts no slot changes and an empty cursor.
static void click(int window, int slot, int button, int mode, bool stale) {
    begin(0, C_CONTAINER_CLICK);
    wb_varint(&w, window);
    wb_varint(&w, s_conn[0].inv.state - stale);
    wb_u16(&w, (uint16_t)slot);
    wb_u8(&w, button);
    wb_varint(&w, mode);
    wb_varint(&w, 0);
    wb_bool(&w, false);
    deliver();
}
static void creative_slot(int slot, int item, int count) {
    begin(0, C_SET_CREATIVE_SLOT);
    wb_u16(&w, slot);
    wb_varint(&w, count);
    if (count) { wb_varint(&w, item); wb_varint(&w, 0); wb_varint(&w, 0); }
    deliver();
}

static void admission(void) {
    handshake(0);
    packet(0, 3, -1);
    CHECK(s_conn[0].closing && !s_conn[0].compress);
    server_tick();
    CHECK(closed[0] == 1 && !players_online());
    const char *bad[] = {"ab", "no space", "12345678901234567", "abc!", "abc\xc3\xa9", "123456789012345\xc3\xa9"};
    for (int i = 0; i < 6; ++i) {
        login(0, bad[i]);
        CHECK(s_conn[0].closing && !s_conn[0].compress);
        server_on_close(0);
    }
    login(0, "Test_0");
    login(1, "Test_0");
    CHECK(s_conn[1].closing);
    server_on_close(1);
    login(1, "Test1");
    login(2, "Test2");
    login(3, "Test3");
    login(4, "Fifth");
    CHECK(s_conn[4].closing && !players_online());
    server_on_close(4);
    server_on_close(3);
    login(4, "Fifth");
    CHECK(s_conn[4].compress);
    // Simulate an intervening name conflict before the final admission check.
    strcpy(s_conn[4].name, "Test2");
    finish(4);
    CHECK(s_conn[4].closing && !s_conn[4].in_world);
    server_on_close(4);
    server_on_close(1);
    server_on_close(2);
    finish(0);
    CHECK(players_online() == 1 && seen[S_LOGIN] && seen[S_PLAYER_POSITION]);
    login(1, "Test1"); finish(1);
    login(2, "Test2"); finish(2);
    login(3, "Test3"); finish(3);
    login(4, "Fifth");
    CHECK(players_online() == MAX_PLAYERS && s_conn[4].closing);
    for (int i = 1; i <= 4; ++i) server_on_close(i);
}

static void fixture_table(void) {
    conn_t *p = &s_conn[0];
    int x = (int)p->x + 1, y = (int)p->y, z = (int)p->z;
    CHECK(world_set_block(x, y, z, B_CRAFTING_TABLE));
    use_block(0, 0, 1, x, y, z);
    CHECK(p->inv.window == WIN_TABLE);
}

static void play(void) {
    conn_t *p = s_conn;
    begin(0, C_CHAT);
    wb_string(&w, "hi \xf0\x9f\x98\x80");
    deliver();
    static const uint8_t want[] = "\x08\x00\x12<Test_0> hi \xed\xa0\xbd\xed\xb8\x80\x00";
    CHECK(chat_len == sizeof want - 1 && !memcmp(chat, want, chat_len));
    begin(0, C_CHAT);
    wb_varint(&w, 258);
    for (int i = 0; i < 254; ++i) wb_u8(&w, 'a');
    wb_bytes(&w, "\xf0\x9f\x98\x80", 4);
    deliver();
    CHECK(chat_len == 3 + 9 + 254 + 1 && chat[chat_len-2] == 'a' && !chat[chat_len-1]);
    int messages = seen[S_SYSTEM_CHAT];
    begin(0, C_CHAT);
    wb_varint(&w, INT32_MAX);
    deliver();
    CHECK(seen[S_SYSTEM_CHAT] == messages);
    move(-30, false);
    CHECK(p->life.health == 20);
    packet(0, C_ACCEPT_TELEPORT, p->tp_id);
    move(230, false);
    int old = p->tp_id;
    begin(0, C_CHAT_COMMAND);
    wb_string(&w, "spawn");
    deliver();
    packet(0, C_ACCEPT_TELEPORT, old);
    move(210, false);
    move(10, true);
    CHECK(p->life.health == 20 && p->y == g_world.spawn_y);
    packet(0, C_ACCEPT_TELEPORT, p->tp_id);
    int states[] = {FIRST_LADDER_STATE, B_VINE, LAST_SCAFFOLDING_STATE, B_WATER};
    for (int i = 0; i < 4; ++i) {
        CHECK(world_set_block(0, 201 + i%2, 0, states[i]));
        move(230, false);
        move(201, false);
        move(200, true);
        CHECK(p->y == 200 && p->life.health == 20);
        CHECK(world_set_block(0, 201 + i%2, 0, B_AIR));
    }
    move(211, false); // (11 - 5) * 0.75 rounds up to 5
    move(200, true);
    CHECK(p->life.health == 15 && damage_id == DAMAGE_FALL);
    hurt(0, 1, HURT_GENERIC);
    CHECK(p->life.health == 14 && damage_id == DAMAGE_GENERIC);

    fixture_table();
    inventory_t *inv = &p->inv;
    inv->s[INV_GRID] = (stack_t){I_OAK_LOG, 2};
    inventory_update_result(inv);
    int contents = seen[S_CONTAINER_CONTENT];
    click(1, 0, 1, 4, false); // Ctrl+Q on the result crafts and discards everything
    CHECK(!inv->s[INV_GRID].count && !inv->s[INV_RESULT].count && seen[S_CONTAINER_CONTENT] == contents + 1);
    CHECK(mirror_matches());
    for (int i = 0; i < 9; ++i) inv->s[INV_HOTBAR + i] = (stack_t){I_DIRT, 64};
    for (int i = 0; i < 6; ++i) inv->s[INV_GRID + i] = (stack_t){I_STONE_AXE, 1};
    int sync = seen[S_CONTAINER_CONTENT];
    packet(0, C_CONTAINER_CLOSE, 1);
    CHECK(inv->window && seen[S_OPEN_SCREEN] == 2 && seen[S_CONTAINER_CONTENT] > sync);
    CHECK(inv->s[INV_GRID + 5].count && seen[S_SYSTEM_CHAT] > messages);
    CHECK(mirror_matches() && is_locked(mirror.slots[10]) && is_locked(mirror.slots[36]));

    // The void costs 3, 6, then 12 health and returns the player from the sky.
    CHECK(p->life.health == 14 && !respawn_screen && events[11] == 1);
    int deaths = seen[S_COMBAT_DEATH], respawns = seen[S_RESPAWN];
    move(-30, false);
    CHECK(p->life.health == 11 && damage_id == DAMAGE_VOID && p->awaiting_tp);
    CHECK(p->y > ISLAND_Y_MIN && p->life.safe_fall);
    double top = p->y;
    packet(0, C_ACCEPT_TELEPORT, p->tp_id);
    move(top - 10, false);
    move(top - VOID_RETURN_RISE, true); // a long fall, but no damage
    CHECK(p->life.health == 11 && !p->life.safe_fall);
    move(top - VOID_RETURN_RISE + 12, false);
    move(top - VOID_RETURN_RISE, true); // later falls hurt again
    CHECK(p->life.health == 5 && damage_id == DAMAGE_FALL); // (12 - 5) * 0.75 -> 6
    ms += VOID_STREAK_MS - 1;
    move(-30, false); // 6 more: died, respawned at once
    CHECK(seen[S_COMBAT_DEATH] == deaths + 1 && seen[S_RESPAWN] == respawns + 1);
    CHECK(seen[0x7C] >= 2); // attributes sent on join and again after the respawn
    CHECK(p->life.health == 20 && p->y == g_world.spawn_y && damage_id == DAMAGE_VOID);
    // The inventory is kept and the table that couldn't close reopens.
    CHECK(inv->window && seen[S_OPEN_SCREEN] == 3 && inv->s[INV_GRID + 5].count);
    CHECK(inv->s[INV_HOTBAR].count == 64 && mirror_matches());
    packet(0, C_ACCEPT_TELEPORT, p->tp_id);
    packet(0, C_CLIENT_COMMAND, 0); // the vanilla client still asks: ignored
    CHECK(seen[S_RESPAWN] == respawns + 1 && p->life.health == 20);
    move(-30, false);
    CHECK(p->life.health == 17); // a respawn ends the streak
    packet(0, C_ACCEPT_TELEPORT, p->tp_id);
    ms += VOID_STREAK_MS;
    move(-30, false);
    CHECK(p->life.health == 14); // two quiet minutes end it too
    packet(0, C_ACCEPT_TELEPORT, p->tp_id);
    // Creative players return without damage.
    begin(0, C_CHAT_COMMAND);
    wb_string(&w, "gamemode creative");
    deliver();
    move(-30, false);
    CHECK(p->life.health == 14 && p->awaiting_tp && p->y > ISLAND_Y_MIN);
    packet(0, C_ACCEPT_TELEPORT, p->tp_id);
    // F swaps the held item with the offhand.
    inv->held = 2;
    inv->s[INV_HOTBAR + 2] = (stack_t){I_TORCH, 3};
    inv->s[INV_OFFHAND] = (stack_t){0};
    begin(0, C_PLAYER_ACTION);
    wb_varint(&w, 6);
    wb_position(&w, 0, 0, 0);
    wb_u8(&w, 0);
    wb_varint(&w, 1);
    deliver();
    CHECK(inv->s[INV_OFFHAND].item == I_TORCH && !inv->s[INV_HOTBAR + 2].count && mirror_matches());
    inv->held = 0;
    // Creative may set the hotbar, offhand and valid armor.
    contents = seen[S_CONTAINER_CONTENT];
    creative_slot(20, I_DIAMOND, 5);
    CHECK(seen[S_CONTAINER_CONTENT] == contents + 1 && mirror_matches());
    creative_slot(45, I_DIAMOND, 5);
    creative_slot(36, 0, 0);
    CHECK(seen[S_CONTAINER_CONTENT] == contents + 1);
    CHECK(inv->s[INV_OFFHAND].item == I_DIAMOND && !inv->s[INV_HOTBAR].count);
    begin(0, C_CHAT_COMMAND);
    wb_string(&w, "gamemode survival");
    deliver();
    for (int i = 0; i < 9; ++i) inv->s[INV_HOTBAR + i] = (stack_t){0};
    inv->s[INV_CURSOR] = (stack_t){I_APPLE, 1};
    packet(0, C_CONTAINER_CLOSE, 1);
    CHECK(!inv->window && !inv->s[INV_GRID].count && inv->s[INV_HOTBAR].item == I_APPLE && mirror_matches());
    fixture_table();
    // Disconnect with part of an inventory click still buffered.
    const uint8_t partial[] = {10, 0, C_CONTAINER_CLICK, 1};
    server_on_data(0, partial, sizeof partial);
    CHECK(p->rlen == sizeof partial);
    server_on_close(0);
    CHECK(!players_online());
}

// Wood value of every stored item: crafting conserves it, so nothing vanished.
static int wood(int item) {
    switch (item) {
    case I_BIRCH_LOG: case I_CRAFTING_TABLE: case I_WOODEN_PICKAXE: case I_WOODEN_AXE: return 24;
    case I_BIRCH_PLANKS: return 6;
    case I_STICK: return 3;
    case I_WOODEN_SHOVEL: return 12;
    case I_WOODEN_SWORD: return 15;
    case I_CHEST: return 48;
    case I_LADDER: return 7;
    }
    fprintf(stderr, "unexpected item %d\n", item);
    exit(1);
}
static int wood_value(const inventory_t *inv) {
    int n = 0;
    for (int i = 1; i < INV_STORE; ++i)
        if (inv->s[i].count) n += inv->s[i].count * wood(inv->s[i].item);
    return n;
}

static stack_t read_hashed(rbuf_t *r) {
    if (!rb_bool(r)) return (stack_t){0};
    int item = rb_varint(r), count = rb_varint(r);
    for (int group = 0; group < 2; ++group)
        for (int n = rb_varint(r); n > 0; --n) {
            rb_varint(r);
            if (!group) rb_i32(r);
        }
    return (stack_t){item, count};
}

// Without a resync, the client keeps its own predictions.
static void predict(const uint8_t *data, int len) {
    rbuf_t r;
    rb_init(&r, data, len);
    rb_u16(&r); rb_u8(&r); rb_varint(&r);
    for (int n = rb_varint(&r); n > 0; --n) {
        int slot = rb_u16(&r);
        CHECK(slot < SLOT_COUNT);
        mirror.slots[slot] = read_hashed(&r);
    }
    mirror.cursor = read_hashed(&r);
    CHECK(!r.err && r.pos == r.len);
}

static int hex(int ch) {
    return ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'a' && ch <= 'f' ? ch - 'a' + 10 : -1;
}

// Replay the clicks a vanilla client sent at a crafting table: drags,
// double-clicks, shift-crafting. With fresh_state the client has seen every
// resync; otherwise each click carries the capture's stale state id.
static void replay(const char *path, bool fresh_state) {
    FILE *f = fopen(path, "r");
    CHECK(f);
    inventory_t *inv = &s_conn[0].inv;
    memset(inv->s, 0, sizeof inv->s);
    inv->window = 0;
    inv->s[INV_HOTBAR] = (stack_t){I_BIRCH_LOG, 2}; // as in the capture
    fixture_table();
    CHECK(mirror_matches());
    int value = wood_value(inv), clicks = 0, resyncs = 0, modes[7] = {0};
    char line[256];
    while (fgets(line, sizeof line, f)) {
        uint8_t pkt[128];
        int n = 0;
        for (const char *q = line; hex(q[0]) >= 0 && hex(q[1]) >= 0 && n < (int)sizeof pkt; q += 2)
            pkt[n++] = (uint8_t)(hex(q[0]) * 16 + hex(q[1]));
        if (line[0] == '#' || !n) continue;
        rbuf_t r;
        rb_init(&r, pkt, n);
        CHECK(rb_varint(&r) == C_CONTAINER_CLICK);
        int window = rb_varint(&r), state = rb_varint(&r), head = r.pos;
        rb_u16(&r); rb_u8(&r);
        int mode = rb_varint(&r);
        CHECK(!r.err && mode >= 0 && mode < 7);
        ++modes[mode];
        begin(0, C_CONTAINER_CLICK);
        wb_varint(&w, window);
        wb_varint(&w, fresh_state ? inv->state : state);
        wb_bytes(&w, pkt + head, n - head);
        int sent = seen[S_CONTAINER_CONTENT];
        deliver();
        ++clicks;
        if (seen[S_CONTAINER_CONTENT] == sent) predict(pkt + head, n - head);
        else ++resyncs;
        CHECK(mirror_matches());          // the client shows exactly the server's items
        CHECK(wood_value(inv) == value);  // and none vanished
    }
    fclose(f);
    CHECK(clicks == 151 && modes[5] == 91 && modes[6] == 6 && modes[1] == 3);
    CHECK(inv->window && !inv->drag);
    CHECK(inventory_close(inv) && wood_value(inv) == value);
    printf("trace replay (%s state ids): %d clicks, %d resyncs, conserved\n",
           fresh_state ? "current" : "captured", clicks, resyncs);
}

static bool predicts_locked(const uint8_t *data, int len, int window) {
    rbuf_t r;
    rb_init(&r, data, len);
    rb_u16(&r); rb_u8(&r); rb_varint(&r);
    bool locked = false;
    for (int n = rb_varint(&r); n > 0; --n) {
        locked |= inventory_index(window, rb_u16(&r)) == INV_LOCKED;
        read_hashed(&r);
    }
    return locked;
}

typedef struct { uint8_t data[128]; int len, window, head, button, mode; } captured_t;
static captured_t trace[200];

static int load_trace(const char *path) {
    FILE *f = fopen(path, "r");
    CHECK(f);
    int count = 0;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        captured_t *t = &trace[count];
        t->len = 0;
        for (const char *q = line; hex(q[0]) >= 0 && hex(q[1]) >= 0 && t->len < (int)sizeof t->data; q += 2)
            t->data[t->len++] = (uint8_t)(hex(q[0]) * 16 + hex(q[1]));
        if (line[0] == '#' || !t->len) continue;
        rbuf_t r;
        rb_init(&r, t->data, t->len);
        CHECK(rb_varint(&r) == C_CONTAINER_CLICK);
        t->window = rb_varint(&r);
        rb_varint(&r);
        t->head = r.pos;
        rb_u16(&r);
        t->button = rb_u8(&r);
        t->mode = rb_varint(&r);
        CHECK(!r.err && ++count < (int)(sizeof trace / sizeof *trace));
    }
    fclose(f);
    return count;
}

// Changed slots and cursor that a click predicts.
static int predictions(const captured_t *t, int *slots, stack_t *stacks, stack_t *cursor) {
    rbuf_t r;
    rb_init(&r, t->data + t->head, t->len - t->head);
    rb_u16(&r); rb_u8(&r); rb_varint(&r);
    int n = rb_varint(&r);
    for (int i = 0; i < n; ++i) {
        slots[i] = rb_u16(&r);
        stacks[i] = read_hashed(&r);
    }
    *cursor = read_hashed(&r);
    CHECK(!r.err && r.pos == r.len);
    return n;
}

// Each captured drag again, from the state its client saw: the start's cursor,
// and target slots holding their predicted counts less an even share of what
// left the cursor. The server must agree with every prediction of the real
// client. Only a new crafting result (never predicted) may need a resync.
static void replay_drags(int count) {
    inventory_t *inv = &s_conn[0].inv;
    int drags = 0, result_syncs = 0, locked = 0;
    for (int k = 0; k < count; ++k) {
        captured_t *t = &trace[k];
        if (t->mode != 5 || (t->button & 3) != 0) continue;
        int e = k + 1;
        while (e < count && !(trace[e].mode == 5 && (trace[e].button & 3) == 2)) ++e;
        CHECK(e < count);
        int slots[SLOT_COUNT], unused[SLOT_COUNT];
        stack_t stacks[SLOT_COUNT], start, end, none[SLOT_COUNT];
        predictions(t, unused, none, &start);
        int n = predictions(&trace[e], slots, stacks, &end);
        int moved = start.count - end.count;
        ++drags;
        memset(inv, 0, sizeof *inv);
        inv->window = t->window;
        inv->s[INV_CURSOR] = start;
        bool to_locked = false;
        for (int i = 0; i < n; ++i) {
            int index = inventory_index(t->window, slots[i]);
            to_locked |= index == INV_LOCKED;
            if (index > INV_RESULT && n && moved % n == 0)
                inv->s[index] = (stack_t){stacks[i].item, stacks[i].count - moved / n};
        }
        CHECK(n && moved >= 0);
        inventory_update_result(inv);
        send_inventory(0);
        int sent = 0;
        for (int i = k; i <= e; ++i) {
            begin(0, C_CONTAINER_CLICK);
            wb_varint(&w, trace[i].window);
            wb_varint(&w, inv->state);
            wb_bytes(&w, trace[i].data + trace[i].head, trace[i].len - trace[i].head);
            sent = seen[S_CONTAINER_CONTENT];
            deliver();
            if (i < e) CHECK(seen[S_CONTAINER_CONTENT] == sent && inv->drag);
        }
        CHECK(!inv->drag);
        if (to_locked) {
            // Captured before main slots were locked: the items stay on the cursor.
            CHECK(seen[S_CONTAINER_CONTENT] == sent + 1 && mirror_matches());
            CHECK(inv->s[INV_CURSOR].count == start.count);
            ++locked;
            continue;
        }
        stack_t result = inv->s[INV_RESULT];
        if (seen[S_CONTAINER_CONTENT] != sent) {
            CHECK(result.count); // only the result differs from the prediction
            ++result_syncs;
        }
        predict(trace[e].data + trace[e].head, trace[e].len - trace[e].head);
        mirror.slots[0] = result;
        CHECK(mirror_matches());
    }
    CHECK(drags == 22 && locked < 3);
    printf("trace drags: %d match the vanilla client's predictions (%d resyncs for a new result),"
           " %d resynced: they targeted now-locked slots\n", drags - locked, result_syncs, locked);
}

#include "inventory.inc"

int main(int argc, char **argv) {
    server_init();
    inventory_packets();
    server_init();
    admission();
    play();
    login(0, "Test_0");
    finish(0);
    CHECK(!s_conn[0].inv.window && !s_conn[0].inv.s[INV_CURSOR].count);
    CHECK(argc > 1);
    replay(argv[1], true);
    replay(argv[1], false);
    replay_drags(load_trace(argv[1]));
    CHECK(sizeof s_conn[0].sent == 16);
    uint32_t chunks = g_chunk_stats.chunks;
    server_tick();
    CHECK(g_chunk_stats.chunks > chunks && g_chunk_stats.chunks - chunks <= 2);
    fail_after = 1;
    server_tick();
    CHECK(!players_online() && closed[0] == 2);
    return 0;
}
