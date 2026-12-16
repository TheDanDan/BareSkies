// Drive framed packets via the public transport callbacks. Include the core
// to inspect reservations and inventory without adding firmware test hooks.
#include <stdlib.h>
#include "../src/server.c"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); exit(1); } } while (0)

static int closed[MAX_CONNS], fail_after = -1, seen[128], damage_id;
static uint8_t chat[512];
static int chat_len;
static uint32_t us;
uint32_t net_millis(void) { return 100; }
uint32_t net_micros(void) { return us += 10000; }
void log_printf(const char *fmt, ...) {}
void net_flush(int c) {}
void net_close(int c) { ++closed[c]; }
bool persist_load(void) { return false; }
void persist_poll(uint32_t now) {}
void persist_mark_dirty(void) {}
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
    move(208, false);
    move(200, true);
    CHECK(p->life.health == 15 && damage_id == DAMAGE_FALL);
    hurt(0, 1, HURT_GENERIC);
    CHECK(p->life.health == 14 && damage_id == DAMAGE_GENERIC);

    open_table(0);
    inventory_t *inv = &p->inv;
    inv->grid[0] = (stack_t){I_OAK_LOG, 2};
    inv->slots[0] = craft_match(inv->grid, 3);
    int contents = seen[S_CONTAINER_CONTENT];
    begin(0, C_CONTAINER_CLICK);
    wb_varint(&w, 1);
    wb_varint(&w, inv->state);
    wb_u16(&w, 0); // result
    wb_u8(&w, 1);
    wb_varint(&w, 4);
    wb_varint(&w, 0);
    wb_bool(&w, false);
    deliver();
    CHECK(inv->grid[0].count == 2 && seen[S_CONTAINER_CONTENT] == contents + 1);
    inv->slots[0] = (stack_t){0};
    for (int i = MAIN; i < OFFHAND; ++i) inv->slots[i] = (stack_t){I_DIRT, 64};
    for (int i = 0; i < 6; ++i) inv->grid[i] = (stack_t){I_STONE_AXE, 1};
    int sync = seen[S_CONTAINER_CONTENT];
    packet(0, C_CONTAINER_CLOSE, 1);
    CHECK(inv->window && seen[S_OPEN_SCREEN] == 2 && seen[S_CONTAINER_CONTENT] > sync);
    CHECK(inv->grid[5].count && seen[S_SYSTEM_CHAT] > messages);
    move(-30, false);
    CHECK(!p->life.health && damage_id == DAMAGE_VOID);
    packet(0, C_CLIENT_COMMAND, 0);
    CHECK(inv->window && seen[S_OPEN_SCREEN] == 3 && inv->grid[5].count);
    move(-30, false);
    CHECK(p->life.health == 20 && seen[S_COMBAT_DEATH] == 1);
    inv->slots[MAIN] = (stack_t){0};
    packet(0, C_CONTAINER_CLOSE, 1);
    CHECK(!inv->window && inv->cursor.count && inv->slots[4].count);
    open_table(0);
    // Disconnect with part of an inventory click still buffered.
    const uint8_t partial[] = {10, 0, C_CONTAINER_CLICK, 1};
    server_on_data(0, partial, sizeof partial);
    CHECK(p->rlen == sizeof partial);
    server_on_close(0);
    CHECK(!players_online());
}

int main(void) {
    server_init();
    admission();
    play();
    login(0, "Test_0");
    finish(0);
    CHECK(!s_conn[0].inv.window && !s_conn[0].inv.cursor.count);
    CHECK(sizeof s_conn[0].sent == 16);
    uint32_t chunks = g_chunk_stats.chunks;
    server_tick();
    CHECK(g_chunk_stats.chunks > chunks && g_chunk_stats.chunks - chunks <= 2);
    fail_after = 1;
    server_tick();
    CHECK(!players_online() && closed[0] == 2);
    return 0;
}
