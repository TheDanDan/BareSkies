// BareSkies protocol core: connection state machine, play logic, multiplayer sync.
// Transport-agnostic: see net.h. Rule: net_send() never calls back into the server,
// so the shared packet buffer can't be clobbered mid-send.
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "server.h"
#include "config.h"
#include "net.h"
#include "mcbuf.h"
#include "world.h"
#include "chunk.h"
#include "gen_data.h"
#include "persist.h"
#include "edits.h"
#include "game.h"
#include "game_api.h"

// ---------------- packet ids (1.21.8) ----------------
// clientbound
#define S_STATUS_RESPONSE     0x00
#define S_PONG                0x01
#define S_LOGIN_DISCONNECT    0x00
#define S_LOGIN_SUCCESS       0x02
#define S_LOGIN_COMPRESSION   0x03
#define S_CFG_PLUGIN          0x01
#define S_CFG_FINISH          0x03
#define S_CFG_FEATURES        0x0C
#define S_ADD_ENTITY          0x01
#define S_ANIMATE             0x02
#define S_BLOCK_ACK           0x04
#define S_BLOCK_UPDATE        0x08
#define S_CLOSE_CONTAINER     0x11
#define S_CONTAINER_CONTENT   0x12
#define S_DAMAGE_EVENT        0x19
#define S_DISCONNECT          0x1C
#define S_ENTITY_POS_SYNC     0x1F
#define S_FORGET_CHUNK        0x21
#define S_GAME_EVENT          0x22
#define S_HURT_ANIMATION      0x24
#define S_KEEP_ALIVE          0x26
#define S_LOGIN               0x2B
#define S_MOVE_ENTITY_POSROT  0x2F
#define S_OPEN_SCREEN         0x34
#define S_PLAYER_ABILITIES    0x39
#define S_COMBAT_DEATH        0x3D
#define S_PLAYER_INFO_REMOVE  0x3E
#define S_PLAYER_INFO_UPDATE  0x3F
#define S_PLAYER_POSITION     0x41
#define S_REMOVE_ENTITIES     0x46
#define S_RESPAWN             0x4B
#define S_ROTATE_HEAD         0x4C
#define S_SET_CENTER_CHUNK    0x57
#define S_SPAWN_POSITION      0x5A
#define S_SET_HEALTH          0x61
#define S_SET_HELD            0x62
#define S_PLAYER_INVENTORY    0x65
#define S_SET_TIME            0x6A
#define S_SYSTEM_CHAT         0x72
#define S_UPDATE_ATTRIBUTES   0x7C
// serverbound
#define C_CFG_CLIENT_INFO     0x00
#define C_CFG_FINISH_ACK      0x03
#define C_CFG_KNOWN_PACKS     0x07
#define C_ACCEPT_TELEPORT     0x00
#define C_CHAT_COMMAND        0x06
#define C_CHAT                0x08
#define C_CLIENT_COMMAND      0x0B
#define C_CONTAINER_CLICK     0x11
#define C_CONTAINER_CLOSE     0x12
#define C_KEEP_ALIVE          0x1B
#define C_MOVE_POS            0x1D
#define C_MOVE_POS_ROT        0x1E
#define C_MOVE_ROT            0x1F
#define C_MOVE_STATUS         0x20
#define C_PLAYER_ACTION       0x28
#define C_SET_CARRIED_ITEM    0x34
#define C_SET_CREATIVE_SLOT   0x37
#define C_SWING               0x3C
#define C_USE_ITEM_ON         0x3F

enum { ST_HANDSHAKE, ST_STATUS, ST_LOGIN, ST_CONFIG, ST_FINISH, ST_PLAY };

#define WIN       (2 * VIEW_RADIUS + 1)
#define WIN_CELLS (WIN * WIN)

typedef struct {
    bool     used;
    bool     closing;
    uint8_t  state;
    int      rlen;

    char     name[17];
    uint8_t  uuid[16];
    int32_t  eid;
    bool     in_world;
    bool     compress;           // Set Compression sent: packets carry a data-length field
    uint8_t  gamemode;

    double   x, y, z;
    float    yaw, pitch;
    life_t   life;
    double   bx, by, bz;         // last position broadcast to others
    float    byaw, bpitch;

    int32_t  ccx, ccz;           // centre of the chunk window the client has
    uint8_t  sent[(WIN_CELLS + 7) / 8];

    uint32_t last_rx, last_ka;
    int64_t  ka_id;
    int32_t  tp_id;
    bool     awaiting_tp;

    bool sneaking, light;
    uint8_t food;
    uint8_t record;              // 1 + index into g_game.players, 0 none
    uint8_t eat, eat_slot;       // ticks left to finish eating, inventory index
    uint16_t hunger;             // moving ticks toward the next food point
    uint32_t swung_at, active_at, damaged_at;
    inventory_t inv;
    station_t table; // the physical crafting table, while its menu is open
    struct {
        int32_t x, y, z;
        uint32_t start;
        uint16_t state, tool;   // state 0 means idle
    } dig;
    uint8_t  rbuf[RECV_BUF_SIZE]; // last: fields past a big array cost code to reach
} conn_t;

static conn_t   s_conn[MAX_CONNS];
static int32_t  s_next_eid = 1;
static uint32_t s_tick;
#ifdef BARESKIES_TEST_COMMANDS
// Measure the complete tick, including chunk streaming and USB flushes.
// Track combat independently so a chunk stall cannot be blamed on AI.
static struct {
    uint32_t ticks, worst, combat, mobs, wick, sync, full_ticks, full_worst;
    uint32_t peak_bytes, bytes[MAX_CONNS];
    int peak_mobs;
    bool measuring;
} perf;

static uint32_t measure_step(uint32_t start, uint32_t *peak) {
    uint32_t now = net_micros();
    if (now - start > *peak) *peak = now - start;
    return now;
}
#endif
static int64_t  s_world_age;
static int64_t  s_time_offset = 1000;   // time of day = age + offset

// Chunk offsets sorted nearest-first, for streaming.
static int8_t   s_spiral[WIN_CELLS][2];

// ---------------- packet building ----------------
static uint8_t s_pkt[PKT_BUF_SIZE];
static wbuf_t  s_w;

// Payload starts at s_pkt + 6; the prefix room holds the length varint and, once
// compression is on, the "data length = 0" (uncompressed) marker.
static wbuf_t *pk(int id) {
    wb_init(&s_w, s_pkt + 6, PKT_BUF_SIZE - 6);
    wb_varint(&s_w, id);
    return &s_w;
}

static bool pk_frame(bool comp, const uint8_t **out, int *len) {
    if (s_w.overflow) { LOG("packet overflow (id buffer %d)\n", s_w.len); return false; }
    int body = s_w.len + (comp ? 1 : 0);
    int vs = varint_size(body);
    uint8_t *start = s_pkt + 6 - (comp ? 1 : 0) - vs;
    varint_put(start, body);
    if (comp) s_pkt[5] = 0;
    *out = start;
    *len = body + vs;
    return true;
}

static void pk_send(int c) {
    const uint8_t *p; int n;
    if (!s_conn[c].used || s_conn[c].closing) return;
    if (!pk_frame(s_conn[c].compress, &p, &n)) return;
#ifdef BARESKIES_TEST_COMMANDS
    if (perf.measuring) perf.bytes[c] += n;
#endif
    if (!net_send(c, p, n)) s_conn[c].closing = true;
}

// Send to every in-world player except `except` (-1 for all). In-world players always
// use compressed framing.
static void pk_broadcast(int except) {
    const uint8_t *p; int n;
    if (!pk_frame(true, &p, &n)) return;
    for (int i = 0; i < MAX_CONNS; i++) {
        conn_t *o = &s_conn[i];
        if (i == except || !o->used || o->closing || !o->in_world) continue;
#ifdef BARESKIES_TEST_COMMANDS
        if (perf.measuring) perf.bytes[i] += n;
#endif
        if (!net_send(i, p, n)) o->closing = true;
    }
}

// Send pre-framed packets (gen_data.c), re-framing them if compression is on.
static void send_raw(int c, const uint8_t *data, int len) {
    conn_t *p = &s_conn[c];
    if (!p->used || p->closing) return;
    if (!p->compress) { if (!net_send(c, data, len)) p->closing = true; return; }
    while (len > 0 && !p->closing) {
        int32_t plen;
        int h = varint_try_decode(data, len, &plen);
        if (h <= 0 || h + plen > len) break;
        uint8_t hdr[6];
        int hn = varint_put(hdr, plen + 1);
        hdr[hn++] = 0;
        if (!net_send(c, hdr, hn) || !net_send(c, data + h, plen)) p->closing = true;
        data += h + plen; len -= h + plen;
    }
}

static inline uint8_t angle_byte(float deg) {
    return (uint8_t)(int)floorf(deg * 256.0f / 360.0f);
}

// ---------------- helpers ----------------
static int players_online(void) {
    int n = 0;
    for (int i = 0; i < MAX_CONNS; i++) if (s_conn[i].used && s_conn[i].in_world) n++;
    return n;
}

static void system_chat(int c, const char *msg) {
    wbuf_t *w = pk(S_SYSTEM_CHAT);
    wb_text(w, msg);
    wb_bool(w, false);
    if (c < 0) pk_broadcast(-1); else pk_send(c);
}

static void kick(int c, const char *msg) {
    conn_t *p = &s_conn[c];
    if (p->state == ST_LOGIN) {
        static char json[160];
        snprintf(json, sizeof(json), "{\"text\":\"%s\"}", msg);
        wb_string(pk(S_LOGIN_DISCONNECT), json);
        pk_send(c);
    } else if (p->state == ST_PLAY) {
        wb_text(pk(S_DISCONNECT), msg);
        pk_send(c);
    }
    net_flush(c);
    p->closing = true;
}

static void build_spiral(void) {
    int n = 0;
    for (int ring = 0; ring <= VIEW_RADIUS; ring++)
        for (int dz = -ring; dz <= ring; dz++)
            for (int dx = -ring; dx <= ring; dx++)
                if ((dx < 0 ? -dx : dx) == ring || (dz < 0 ? -dz : dz) == ring) {
                    s_spiral[n][0] = (int8_t)dx; s_spiral[n][1] = (int8_t)dz; n++;
                }
}

static inline int win_idx(int dx, int dz) { return (dz + VIEW_RADIUS) * WIN + (dx + VIEW_RADIUS); }
static inline bool win_get(const conn_t *p, int i) { return (p->sent[i >> 3] >> (i & 7)) & 1; }
static inline void win_set(conn_t *p, int i) { p->sent[i >> 3] |= (uint8_t)(1 << (i & 7)); }

static int32_t floor_chunk(double v) { return (int32_t)floor(v) >> 4; }

// ---------------- chunk window ----------------
static void recenter(int c, int32_t ncx, int32_t ncz) {
    conn_t *p = &s_conn[c];
    if (ncx == p->ccx && ncz == p->ccz) return;
    uint8_t ns[sizeof(p->sent)];
    memset(ns, 0, sizeof(ns));
    for (int dz = -VIEW_RADIUS; dz <= VIEW_RADIUS; dz++) {
        for (int dx = -VIEW_RADIUS; dx <= VIEW_RADIUS; dx++) {
            int i = win_idx(dx, dz);
            if (!win_get(p, i)) continue;
            int32_t wx = p->ccx + dx, wz = p->ccz + dz;
            int ndx = wx - ncx, ndz = wz - ncz;
            if (ndx >= -VIEW_RADIUS && ndx <= VIEW_RADIUS && ndz >= -VIEW_RADIUS && ndz <= VIEW_RADIUS) {
                int j = win_idx(ndx, ndz);
                ns[j >> 3] |= (uint8_t)(1 << (j & 7));
            } else {
                wbuf_t *w = pk(S_FORGET_CHUNK);
                wb_i32(w, wz);
                wb_i32(w, wx);
                pk_send(c);
            }
        }
    }
    memcpy(p->sent, ns, sizeof(ns));
    p->ccx = ncx; p->ccz = ncz;
    wbuf_t *w = pk(S_SET_CENTER_CHUNK);
    wb_varint(w, ncx);
    wb_varint(w, ncz);
    pk_send(c);
}

// Send up to `budget` missing chunks, nearest first, within CHUNK_TIME_BUDGET_US per call.
static void stream_chunks(int c, int budget) {
    conn_t *p = &s_conn[c];
    uint32_t start = net_micros();
    int online = players_online();
    uint32_t limit = CHUNK_TIME_BUDGET_US / (uint32_t)(online > 0 ? online : 1);
    for (int k = 0; k < WIN_CELLS && budget > 0; k++) {
        int dx = s_spiral[k][0], dz = s_spiral[k][1];
        int i = win_idx(dx, dz);
        if (win_get(p, i)) continue;
        if (!chunk_send(c, p->ccx + dx, p->ccz + dz, p->compress)) { p->closing = true; return; }
        win_set(p, i);
        budget--;
        if (net_micros() - start > limit) break;   // always sends at least one
    }
}

// ---------------- player visibility ----------------
static void write_player_info_add(wbuf_t *w, const conn_t *o) {
    wb_bytes(w, o->uuid, 16);
    wb_string(w, o->name);
    wb_varint(w, 0);               // properties
    wb_varint(w, o->gamemode);
    wb_bool(w, true);              // listed
    wb_varint(w, 0);               // latency
}

static void send_spawn_entity(int to, const conn_t *o) {
    wbuf_t *w = pk(S_ADD_ENTITY);
    wb_varint(w, o->eid);
    wb_bytes(w, o->uuid, 16);
    wb_varint(w, MC_ENTITY_PLAYER);
    wb_f64(w, o->x); wb_f64(w, o->y); wb_f64(w, o->z);
    wb_u8(w, angle_byte(o->pitch));
    wb_u8(w, angle_byte(o->yaw));
    wb_u8(w, angle_byte(o->yaw));
    wb_varint(w, 0);
    wb_u16(w, 0); wb_u16(w, 0); wb_u16(w, 0);
    if (to < 0) pk_broadcast((int)(o - s_conn)); else pk_send(to);
}

static void teleport(int c, double x, double y, double z, float yaw, float pitch) {
    conn_t *p = &s_conn[c];
    travel_leave(c); // invalidate sky return and scripted arrivals across teleports
    p->dig.state = 0;
    p->life.peak = y;
    p->life.grounded = true;
    recenter(c, floor_chunk(x), floor_chunk(z));
    p->x = x; p->y = y; p->z = z; p->yaw = yaw; p->pitch = pitch;
    wbuf_t *w = pk(S_PLAYER_POSITION);
    p->awaiting_tp = true;
    p->tp_id = p->tp_id == INT32_MAX ? 1 : p->tp_id + 1;
    wb_varint(w, p->tp_id);
    wb_f64(w, x); wb_f64(w, y); wb_f64(w, z);
    wb_f64(w, 0); wb_f64(w, 0); wb_f64(w, 0);
    wb_f32(w, yaw); wb_f32(w, pitch);
    wb_i32(w, 0);                  // flags: all absolute
    pk_send(c);
}

// ---------------- inventory packets ----------------
static void write_stack(wbuf_t *w, stack_t s) {
    wb_varint(w, s.count);
    if (s.count) {
        wb_varint(w, s.item);
        wb_varint(w, 0); // no added or removed components
        wb_varint(w, 0);
    }
}

static void send_inventory(int c) {
    inventory_t *inv = &s_conn[c].inv;
    wbuf_t *w = pk(S_CONTAINER_CONTENT);
    wb_varint(w, inv->window);
    inv->state = (inv->state + 1) & 0x7fff;
    wb_varint(w, inv->state);
    int slots = inventory_slots(inv->window);
    wb_varint(w, slots);
    // Every resync carries the cursor too, so the client never shows phantom items.
    for (int i = 0; i < slots; ++i) write_stack(w, inventory_view(inv, i));
    write_stack(w, inv->s[INV_CURSOR]);
    pk_send(c);
    if (inv->window) { // F also changes a slot outside this menu.
        w = pk(S_PLAYER_INVENTORY);
        wb_varint(w, 40);
        write_stack(w, inv->s[INV_OFFHAND]);
        pk_send(c);
    }
}

static stack_t read_prediction(rbuf_t *r) {
    if (!rb_bool(r)) return (stack_t){0};
    int item = rb_varint(r), count = rb_varint(r);
    if (count <= 0 || count > stack_limit(item)) r->err = true;
    for (int group = 0; group < 2 && !r->err; ++group) {
        int n = rb_varint(r);
        if (n < 0 || n > r->len - r->pos) r->err = true;
        for (int i = 0; i < n && !r->err; ++i) {
            rb_varint(r);
            if (!group) rb_i32(r); // component hash
        }
    }
    return (stack_t){item, count};
}

static bool equal_stack(stack_t a, stack_t b) {
    return a.item == b.item && a.count == b.count;
}

static bool storage_valid(int c, int slot);
static void storage_changed(int c, int old_input);

static void container_click(int c, rbuf_t *r) {
    inventory_t *inv = &s_conn[c].inv;
    bool creative = s_conn[c].gamemode;
    int window = rb_varint(r), state = rb_varint(r);
    int slot = (int16_t)rb_u16(r), button = (int8_t)rb_u8(r), mode = rb_varint(r);
    int n = rb_varint(r);
    int slots = inventory_slots(inv->window);
    bool shared = inv->window >= WIN_CHEST;
    if (inv->window && !storage_valid(c, slot)) return;
    if (window != inv->window || n < 0 || n > slots || state < 0 || state > 32767 ||
        (shared && state != inv->state)) {
        // A peer may have replaced the stack under a queued Q or swap.
        inv->drag = inv->drag_set = 0;
        send_inventory(c);
        return;
    }
    // Omitted slots are predicted unchanged. Predictions never become inventory.
    static stack_t predicted[SLOT_COUNT];
    for (int i = 0; i < slots; ++i) predicted[i] = inventory_view(inv, i);
    stack_t before[9];
    int external = shared ? slots - 36 : 0;
    for (int i = 0; i < external; ++i) before[i] = predicted[i];
    for (int i = 0; i < n && !r->err; ++i) {
        int index = rb_u16(r);
        if (index >= slots) { r->err = true; break; }
        predicted[index] = read_prediction(r);
    }
    stack_t cursor = read_prediction(r);
    // Private menus can process queued clicks on the latest state, then resync.
    if (r->err || r->pos != r->len || !inventory_click(inv, slot, button, mode, creative)) {
        inv->drag = inv->drag_set = 0;
        send_inventory(c);
        return;
    }
    bool sync = state != inv->state || !equal_stack(inv->s[INV_CURSOR], cursor);
    for (int i = 0; i < slots && !sync; ++i)
        sync = !equal_stack(inventory_view(inv, i), predicted[i]);
    if (sync) send_inventory(c);
    for (int i = 0; i < external; ++i)
        if (!equal_stack(before[i], inventory_view(inv, i))) {
            storage_changed(c, before[0].item);
            break;
        }
}

static void show_menu(int c) {
    inventory_t *inv = &s_conn[c].inv;
    wbuf_t *w = pk(S_OPEN_SCREEN);
    wb_varint(w, inv->window);
    bool table = inv->window == WIN_TABLE, chest = inv->window == WIN_CHEST;
    wb_varint(w, table ? MENU_CRAFTING : chest ? 0 : 14); // generic_9x1 / furnace
    wb_text(w, table ? "Crafting" : chest ? "Chest" : "Furnace");
    pk_send(c);
    send_inventory(c);
    if (inv->window == WIN_FURNACE) furnace_sync(c);
}

static void reopen_table(int c) {
    show_menu(c);
    system_chat(c, "Make room in your inventory to close the crafting table.");
}

// Items left in the 2x2 grid appear in the table's grid.
static void open_table(int c) {
    if (s_conn[c].inv.window) return;
    inventory_open_table(&s_conn[c].inv);
    show_menu(c);
}

// ---------------- player state ----------------
static void send_abilities(int c) {
    wbuf_t *w = pk(S_PLAYER_ABILITIES);
    wb_u8(w, s_conn[c].gamemode ? 0x0D : 0); // invulnerable | may fly | instabuild
    wb_f32(w, 0.05f);
    wb_f32(w, 0.1f);
    pk_send(c);
}

// Attribute ids (1.21.8 registry order) the client uses for movement and fall damage.
static void send_attributes(int c) {
    static const struct { uint8_t id; double v; } attrs[] = {
        {11, FALL_DAMAGE_MULT}, {14, PLAYER_GRAVITY}, {24, SAFE_FALL_DISTANCE},
    };
    wbuf_t *w = pk(S_UPDATE_ATTRIBUTES);
    wb_varint(w, s_conn[c].eid);
    wb_varint(w, 3);
    for (int i = 0; i < 3; ++i) {
        wb_varint(w, attrs[i].id);
        wb_f64(w, attrs[i].id == 14 && s_conn[c].light ? 0.012 : attrs[i].v);
        wb_varint(w, 0);                // no modifiers
    }
    pk_send(c);
}

static void send_health(int c) {
    wbuf_t *w = pk(S_SET_HEALTH);
    wb_f32(w, s_conn[c].life.health);
    wb_varint(w, s_conn[c].food);
    wb_f32(w, 5.0f);
    pk_send(c);
}

static void write_spawn_info(wbuf_t *w, const conn_t *p) {
    wb_varint(w, 0);                    // dimension type id (only one sent)
    wb_string(w, "minecraft:overworld");
    wb_i64(w, (int64_t)g_world.seed);
    wb_u8(w, p->gamemode);
    wb_u8(w, 0xFF);                     // previous gamemode: none
    wb_bool(w, false);                  // debug
    wb_bool(w, false);                  // flat
    wb_bool(w, false);                  // death location
    wb_varint(w, 0);                    // portal cooldown
    wb_varint(w, 63);                   // sea level
}

static void start_level(int c) {
    wbuf_t *w = pk(S_GAME_EVENT);
    wb_u8(w, 13);                       // start waiting for level chunks
    wb_f32(w, 0);
    pk_send(c);
}

static void join_world(int c) {
    conn_t *p = &s_conn[c];
    p->eid = s_next_eid++;
    p->gamemode = 0;
    life_spawn(&p->life, g_world.spawn_y);
    p->x = g_world.spawn_x + 0.5; p->y = g_world.spawn_y; p->z = g_world.spawn_z + 0.5;
    p->yaw = 0; p->pitch = 0;
    p->food = 20;
    records_join(c);
    p->bx = p->x; p->by = p->y; p->bz = p->z;

    wbuf_t *w = pk(S_LOGIN);
    wb_i32(w, p->eid);
    wb_bool(w, false);                  // hardcore
    wb_varint(w, 1);
    wb_string(w, "minecraft:overworld");
    wb_varint(w, MAX_PLAYERS);
    wb_varint(w, VIEW_RADIUS);
    wb_varint(w, VIEW_RADIUS);          // simulation distance
    wb_bool(w, false);                  // reduced debug info
    wb_bool(w, false);                  // respawn screen: players respawn at once
    wb_bool(w, false);                  // limited crafting
    write_spawn_info(w, p);
    wb_bool(w, false);                  // enforces secure chat
    pk_send(c);

    w = pk(S_GAME_EVENT);
    wb_u8(w, 11);                       // immediate respawn, like doImmediateRespawn
    wb_f32(w, 1);
    pk_send(c);
    send_abilities(c);
    send_attributes(c);
    send_health(c);
    send_inventory(c);
    wb_varint(pk(S_SET_HELD), p->inv.held);
    pk_send(c);

    w = pk(S_SPAWN_POSITION);
    wb_position(w, g_world.spawn_x, g_world.spawn_y, g_world.spawn_z);
    wb_f32(w, 0);
    pk_send(c);

    w = pk(S_SET_TIME);
    wb_i64(w, s_world_age);
    wb_i64(w, s_world_age + s_time_offset);
    wb_bool(w, true);
    pk_send(c);

    start_level(c);

    // Chunk window: centre + the 3x3 around the player first, so the client can spawn.
    p->ccx = floor_chunk(p->x); p->ccz = floor_chunk(p->z);
    memset(p->sent, 0, sizeof(p->sent));
    w = pk(S_SET_CENTER_CHUNK);
    wb_varint(w, p->ccx); wb_varint(w, p->ccz);
    pk_send(c);
    if (p->closing) return;
    stream_chunks(c, 9);
    if (p->closing) return;

    life_t saved = p->life;          // a fall in progress survives a rejoin
    teleport(c, p->x, p->y, p->z, p->yaw, p->pitch);
    p->life.peak = saved.peak;
    p->life.grounded = saved.grounded;

    // Tab list: everyone (including self) to the new player; the new player to everyone else.
    int n = 0;
    for (int i = 0; i < MAX_CONNS; i++) if (s_conn[i].used && (s_conn[i].in_world || i == c)) n++;
    w = pk(S_PLAYER_INFO_UPDATE);
    wb_u8(w, 0x01 | 0x04 | 0x08 | 0x10);
    wb_varint(w, n);
    for (int i = 0; i < MAX_CONNS; i++)
        if (s_conn[i].used && (s_conn[i].in_world || i == c)) write_player_info_add(w, &s_conn[i]);
    pk_send(c);

    w = pk(S_PLAYER_INFO_UPDATE);
    wb_u8(w, 0x01 | 0x04 | 0x08 | 0x10);
    wb_varint(w, 1);
    write_player_info_add(w, p);
    pk_broadcast(c);

    for (int i = 0; i < MAX_CONNS; i++)
        if (i != c && s_conn[i].used && s_conn[i].in_world && s_conn[i].life.health)
            send_spawn_entity(c, &s_conn[i]);
    p->in_world = true;
    story_join(c);
    send_spawn_entity(-1, p);

    static char msg[96];
    snprintf(msg, sizeof(msg), "\u00a7e%s joined the sky (%d online)", p->name, players_online());
    system_chat(-1, msg);
    system_chat(c, "\u00a7bWelcome to BareSkies! \u00a77Commands: /islands /seed /perf");
    LOG("[join] %s eid=%d slot=%d\n", p->name, (int)p->eid, c);
}

static void remove_entity(int c) {
    wbuf_t *w = pk(S_REMOVE_ENTITIES);
    wb_varint(w, 1); wb_varint(w, s_conn[c].eid);
    pk_broadcast(c);
}

static void leave_world(int c) {
    conn_t *p = &s_conn[c];
    if (!p->in_world) return;
    wick_leave(c);
    travel_leave(c);
    combat_leave(c);
    records_leave(c);
    p->in_world = false;
    if (p->life.health) remove_entity(c);
    wbuf_t *w = pk(S_PLAYER_INFO_REMOVE);
    wb_varint(w, 1); wb_bytes(w, p->uuid, 16);
    pk_broadcast(c);
    static char msg[64];
    snprintf(msg, sizeof(msg), "\u00a7e%s left the sky", p->name);
    system_chat(-1, msg);
    LOG("[leave] %s\n", p->name);
}

// ---------------- block interaction ----------------
static uint16_t item_to_block(uint16_t item) {
    int lo = 0, hi = GEN_ITEM_BLOCK_COUNT - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (GEN_ITEM_BLOCK[mid].item == item) return GEN_ITEM_BLOCK[mid].state;
        if (GEN_ITEM_BLOCK[mid].item < item) lo = mid + 1; else hi = mid - 1;
    }
    return 0;
}

static bool replaceable(uint16_t s) {
    return s == B_AIR || s == B_SHORT_GRASS || s == B_FERN || s == B_SNOW_LAYER ||
           s == B_DEAD_BUSH || s == B_WATER;
}

static void block_update_all(int32_t x, int32_t y, int32_t z, uint16_t state) {
    wbuf_t *w = pk(S_BLOCK_UPDATE);
    wb_position(w, x, y, z);
    wb_varint(w, state);
    pk_broadcast(-1);
}

static void ack_block(int c, int32_t seq) {
    wb_varint(pk(S_BLOCK_ACK), seq);
    pk_send(c);
}

static void restore_block(int c, int x, int y, int z) {
    wbuf_t *w = pk(S_BLOCK_UPDATE);
    wb_position(w, x, y, z);
    wb_varint(w, world_get_block(x, y, z));
    pk_send(c);
}

static bool set_block(int c, int32_t x, int32_t y, int32_t z, uint16_t state) {
    if (wick_protected(x,y,z) || story_protected(x,y,z) || storage_blocked(x,y,z)) {
        restore_block(c,x,y,z);
        return false;
    }
    if (persist_read_only()) {
        system_chat(c, "World is read-only after repeated save failures.");
        restore_block(c, x, y, z);
        return false;
    }
    if (!world_set_block(x, y, z, state)) {
        system_chat(c, "\u00a7cThe sky can't hold any more changes (edit table full).");
        restore_block(c, x, y, z);
        return false;
    }
    persist_mark_dirty();
    block_update_all(x, y, z, state);
    return true;
}

static bool in_reach(const conn_t *p, int x, int y, int z) {
    double dx = x + 0.5 - p->x, dy = y + 0.5 - (p->y + 1.62), dz = z + 0.5 - p->z;
    return dx*dx + dy*dy + dz*dz <= 36;
}

static void mine(int c, int action, int x, int y, int z) {
    conn_t *p = &s_conn[c];
    uint16_t started = p->dig.state;
    p->dig.state = 0;
    if (action == 1) return;
    if (!in_reach(p, x, y, z)) { restore_block(c, x, y, z); return; }
    if (!action && !p->gamemode) story_strike(c,x,y,z);
    if (p->gamemode) {
        set_block(c, x, y, z, B_AIR);
        return;
    }
    uint32_t now = net_millis();
    uint16_t state = world_get_block(x, y, z);
    uint16_t tool = inventory_hand(&p->inv, false)->item;
    int ms = mining_time(state, tool);
    if (action == 0 && ms > 0) {
        p->dig.x = x; p->dig.y = y; p->dig.z = z;
        p->dig.start = now;
        p->dig.state = state;
        p->dig.tool = tool;
        return;
    }
    if (ms < 0 || (action == 2 &&
        (!started || started != state || p->dig.tool != tool ||
         p->dig.x != x || p->dig.y != y || p->dig.z != z ||
         now - p->dig.start < (uint32_t)ms * 3 / 5))) {
        restore_block(c, x, y, z);
        return;
    }
    if (!set_block(c, x, y, z, B_AIR)) return;
    static uint32_t random = WORLD_SEED;
    random ^= random << 13;
    random ^= random >> 17;
    random ^= random << 5;
    uint16_t drop = story_drop(state, mining_drop(state, tool, random));
    if (drop) {
        inventory_add(&p->inv, (stack_t){drop, 1});
        send_inventory(c);
    }
}

static bool game_use(int c, int hand, int x, int y, int z) {
    int item = inventory_hand(&s_conn[c].inv, hand)->item;
    return wick_use(c,item,x,y,z) || story_use(c,item,x,y,z) || travel_use(c,hand,item,x,y,z);
}

static void use_block(int c, int hand, int face, int x, int y, int z) {
    conn_t *p = &s_conn[c];
    static const int8_t off[6][3] = { {0,-1,0},{0,1,0},{0,0,-1},{0,0,1},{-1,0,0},{1,0,0} };
    if (hand < 0 || hand > 1 || face < 0 || face >= 6 || !in_reach(p, x, y, z)) {
        restore_block(c, x, y, z);
        send_inventory(c);
        return;
    }
    if (p->inv.window) { send_inventory(c); return; }
    uint16_t target = world_get_block(x, y, z);
    if (storage_open(c,x,y,z,target) || game_use(c,hand,x,y,z)) return;
    if (target == B_CRAFTING_TABLE) {
        p->table = (station_t){x, z, y, 1};
        open_table(c);
        return;
    }
    if (!replaceable(target)) {
        x += off[face][0]; y += off[face][1]; z += off[face][2];
    }
    stack_t *s = inventory_hand(&p->inv, hand);
    uint16_t state = s->count ? item_to_block(s->item) : 0;
    if (!state || y < WORLD_MIN_Y || y >= WORLD_MIN_Y + WORLD_HEIGHT ||
        !replaceable(world_get_block(x, y, z))) {
        restore_block(c, x, y, z);
        send_inventory(c);
    } else if (!set_block(c, x, y, z, state)) {
        send_inventory(c);
    } else if (!p->gamemode) {
        stack_take(s, 1);
        send_inventory(c);
    }
}

// ---------------- commands ----------------
#ifdef BARESKIES_TEST_COMMANDS
static void fight_test(int c, const char *arg);
#endif
static void handle_command(int c, const char *cmd) {
    static char buf[160];
#ifdef BARESKIES_TEST_COMMANDS
    conn_t *p = &s_conn[c];
    if (!strcmp(cmd, "perf reset")) {
        memset(&perf, 0, sizeof perf);
        system_chat(c, "Tick counters cleared");
        return;
    }
    if (!strcmp(cmd, "fight") || !strncmp(cmd, "fight ", 6)) {
        fight_test(c, cmd[5] ? cmd + 6 : "");
        return;
    }
    if (!strcmp(cmd, "perf mobs")) {
        for (int i = 0; i < 8; ++i) mob_wave(ENT_DECKHAND + i % 4, 0, c);
        system_chat(c, "Requested eight hostiles");
        return;
    }
    if (!strcmp(cmd, "gamemode survival") || !strcmp(cmd, "gamemode creative")) {
        p->gamemode = !strcmp(cmd, "gamemode creative");
        p->life.peak = p->y;
        p->dig.state = 0;
        wbuf_t *w = pk(S_GAME_EVENT);
        wb_u8(w, 3);
        wb_f32(w, p->gamemode);
        pk_send(c);
        send_abilities(c);
        w = pk(S_PLAYER_INFO_UPDATE);
        wb_u8(w, 0x04);
        wb_varint(w, 1);
        wb_bytes(w, p->uuid, 16);
        wb_varint(w, p->gamemode);
        pk_broadcast(-1);
        send_inventory(c);
    } else if (!strcmp(cmd, "spawn")) {
        teleport(c, g_world.spawn_x + 0.5, g_world.spawn_y, g_world.spawn_z + 0.5, p->yaw, p->pitch);
    } else
#endif
    if (!strcmp(cmd, "seed")) {
        snprintf(buf, sizeof(buf), "\u00a77Seed: \u00a7f%lu", (unsigned long)g_world.seed);
        system_chat(c, buf);
    } else if (!strcmp(cmd, "islands")) {
        static const char *bn[] = {
            "sky meadow", "forest", "cloud sea", "ember isle", "cherry grove", "sunlit highlands",
            "world tree", "sky ruins", "badlands", "crystal grove", "mushroom fields", "lush caves", "ice spikes"
        };
        static const char *shapes[] = { "ridge", "mesa", "plateau", "spires", "crescent" };
        _Static_assert(sizeof shapes / sizeof *shapes == SHAPE_COUNT, "missing island shape");
        _Static_assert(sizeof bn / sizeof *bn == MC_BIOME_COUNT, "missing biome name");
        for (int i = 0; i < g_world.island_count; i++) {
            const island_t *is = &g_world.islands[i];
            int len = snprintf(buf, sizeof(buf), "\u00a77#%d \u00a7f%s %s \u00a77at %d %d %d", i,
                               bn[is->biome], shapes[is->shape], is->x,
                               is->top + ISLAND_LANDING_RISE + 1, is->z);
            if (is->spire && !g_world.phase[i] && len > 0 && len < (int)sizeof buf)
                snprintf(buf + len, sizeof buf - len, "  \u00a7dGrotto X/Z %d %d",
                         is->x + is->peak_x + GROTTO_SHAFT_X, is->z + is->peak_z);
            system_chat(c, buf);
        }
#ifdef BARESKIES_TEST_COMMANDS
    } else if (!strncmp(cmd, "island ", 7)) {
        // Tiny parser instead of sscanf: sscanf drags ~45 KB of libc into the firmware.
        int i = 0, digits = 0;
        for (const char *q = cmd + 7; *q >= '0' && *q <= '9' && digits < 4; q++, digits++) i = i * 10 + (*q - '0');
        if (digits > 0 && i < g_world.island_count) {
            const island_t *is = &g_world.islands[i];
            teleport(c, is->x + 0.5, is->top + ISLAND_LANDING_RISE + 1, is->z + 0.5, p->yaw, p->pitch);
        } else system_chat(c, "\u00a7cUsage: /island <number>");
    } else if (!strncmp(cmd, "lightmode ", 10)) {
        g_light_mode = cmd[10] == '1' ? 1 : 0;
        g_chunk_stats = (chunk_stats_t){0};
        memset(p->sent, 0, sizeof(p->sent));      // resend every chunk with the new mode
        snprintf(buf, sizeof(buf), "\u00a77Light mode %d: %s", g_light_mode,
                 g_light_mode ? "no light data" : "full-bright sky light");
        system_chat(c, buf);
    } else if (!strncmp(cmd, "time ", 5)) {
        int64_t want = !strcmp(cmd + 5, "night") ? 14000 : !strcmp(cmd + 5, "noon") ? 6000 : 1000;
        int64_t day = (s_world_age + s_time_offset) % 24000;
        s_time_offset += (want - day + 24000) % 24000;
        wbuf_t *w = pk(S_SET_TIME);
        wb_i64(w, s_world_age);
        wb_i64(w, s_world_age + s_time_offset);
        wb_bool(w, true);
        pk_broadcast(-1);
    } else if (!strcmp(cmd, "newworld confirm")) {
        uint32_t seed = net_random32() | 1u;
        LOG("[world] %s generated a new world (seed %lu)\n", p->name, (unsigned long)seed);
        edits_clear();
        world_init(seed);
        // Nothing carries over: unlink everyone so no record is written back.
        for (int i = 0; i < MAX_CONNS; i++) s_conn[i].record = 0;
        memset(&g_game, 0, sizeof g_game);
        persist_save();
        for (int i = 0; i < MAX_CONNS; i++)
            if (s_conn[i].used && s_conn[i].state == ST_PLAY) kick(i, "A new sky was created. Rejoin to explore it!");
        return;
    } else if (!strcmp(cmd, "newworld")) {
        system_chat(c, "\u00a7cThis deletes the world and every build. Type /newworld confirm to do it.");
#endif
    } else if (!strcmp(cmd, "perf")) {
        chunk_stats_t *s = &g_chunk_stats;
        uint32_t n = s->chunks ? s->chunks : 1;
        snprintf(buf, sizeof(buf), "\u00a77chunks %lu, avg %lu us (pass1 %lu us), avg %lu B, edits %d/%d",
                 (unsigned long)s->chunks, (unsigned long)(s->total_us / n), (unsigned long)(s->gen_us / n),
                 (unsigned long)(s->bytes / n), edits_count(), EDIT_MAX_RECORDS);
        system_chat(c, buf);
        LOG("[perf] %s\n", buf + 3);
#ifdef BARESKIES_TEST_COMMANDS
        snprintf(buf, sizeof buf, "ticks %lu worst %lu us, hostiles %d, full %lu ticks worst %lu us",
                 (unsigned long)perf.ticks, (unsigned long)perf.worst, perf.peak_mobs,
                 (unsigned long)perf.full_ticks, (unsigned long)perf.full_worst);
        system_chat(c, buf);
        snprintf(buf, sizeof buf, "peaks us combat %lu mobs %lu Wick %lu sync %lu, entity traffic %lu B/s",
                 (unsigned long)perf.combat, (unsigned long)perf.mobs, (unsigned long)perf.wick,
                 (unsigned long)perf.sync, (unsigned long)perf.peak_bytes);
        system_chat(c, buf);
#endif
    } else {
        system_chat(c, "\u00a77Commands: /islands /seed /perf");
    }
}

// ---------------- packet handlers ----------------
static void send_status(int c) {
    static char json[256];
    snprintf(json, sizeof(json),
             "{\"version\":{\"name\":\"%s\",\"protocol\":%d},"
             "\"players\":{\"max\":%d,\"online\":%d},"
             "\"description\":{\"text\":\"%s\"},\"enforcesSecureChat\":false}",
             MC_VERSION_NAME, MC_PROTOCOL_VERSION, MAX_PLAYERS, players_online(), MC_MOTD);
    wb_string(pk(S_STATUS_RESPONSE), json);
    pk_send(c);
}

typedef enum {
    HURT_FALL = DAMAGE_FALL, HURT_VOID = DAMAGE_VOID, HURT_GENERIC = DAMAGE_GENERIC
} damage_source_t;

static void respawn(int c);
// Set by combat around hurt(): attacker entity id, tilt yaw and killer name.
static int32_t s_hurt_by;
static float s_hurt_yaw;
static const char *s_hurt_killer;

// Returns true if the player died. Death respawns at once at spawn, keeping
// the inventory (no death screen).
static bool hurt(int c, int amount, damage_source_t source) {
    conn_t *p = &s_conn[c];
    if (!p->life.health || amount <= 0 || p->gamemode) return false;
    p->damaged_at = s_tick;
    p->life.health -= amount < p->life.health ? amount : p->life.health;
    wbuf_t *w = pk(S_DAMAGE_EVENT);
    wb_varint(w, p->eid);
    wb_varint(w, source);
    wb_varint(w, s_hurt_by ? s_hurt_by + 1 : 0);
    wb_varint(w, s_hurt_by ? s_hurt_by + 1 : 0);
    wb_bool(w, false);
    pk_broadcast(-1);
    w = pk(S_HURT_ANIMATION);
    wb_varint(w, p->eid);
    wb_f32(w, s_hurt_yaw);
    pk_broadcast(-1);
    send_health(c);
    if (p->life.health) return false;

    wick_leave(c);
    int window = p->inv.window;
    // If the grid cannot be returned, retain it and reopen after respawn.
    if (inventory_close(&p->inv) && window) {
        wb_varint(pk(S_CLOSE_CONTAINER), window);
        pk_send(c);
    }
    p->dig.state = 0;
    static char message[80];
    if (s_hurt_killer) snprintf(message, sizeof message, "%s was slain by %s", p->name, s_hurt_killer);
    else snprintf(message, sizeof message, "%s %s", p->name,
                  source == HURT_VOID ? "fell out of the world" :
                  source == HURT_FALL ? "fell from a high place" : "died");
    w = pk(S_COMBAT_DEATH);
    wb_varint(w, p->eid);
    wb_text(w, message);
    pk_send(c);
    remove_entity(c);
    system_chat(-1, message);
    respawn(c);
    return true;
}

static void respawn(int c) {
    conn_t *p = &s_conn[c];
    life_spawn(&p->life, g_world.spawn_y);
    p->food = 20;
    p->eat = 0;
    wbuf_t *w = pk(S_RESPAWN);
    write_spawn_info(w, p);
    wb_u8(w, 0);
    pk_send(c);
    send_abilities(c);
    wb_varint(pk(S_SET_HELD), p->inv.held);
    pk_send(c);
    start_level(c);
    teleport(c, g_world.spawn_x + 0.5, g_world.spawn_y, g_world.spawn_z + 0.5, 0, 0);
    p->bx = p->x; p->by = p->y; p->bz = p->z;
    p->byaw = p->bpitch = 0;
    send_spawn_entity(-1, p);
    send_attributes(c);                 // a respawn resets the client's attributes
    send_health(c);
    if (p->inv.window) reopen_table(c);
    else send_inventory(c);
}

static bool cushions_fall(uint16_t state) {
    return (state >= FIRST_LADDER_STATE && state <= LAST_LADDER_STATE) ||
           (state >= FIRST_VINE_STATE && state <= LAST_VINE_STATE) ||
           (state >= FIRST_SCAFFOLDING_STATE && state <= LAST_SCAFFOLDING_STATE) ||
           (state >= FIRST_WATER_STATE && state <= LAST_WATER_STATE);
}

// Highest non-air block of a column, or -1 over empty sky.
static int column_ground(int32_t x, int32_t z) {
    for (int y = WORLD_MIN_Y + WORLD_HEIGHT - 1; y >= WORLD_MIN_Y; --y)
        if (!wick_protected(x,y,z) && world_get_block(x, y, z) != B_AIR) return y;
    return -1;
}

// The void doesn't kill outright. Each fall in a streak costs twice the last,
// then the player drops back from the sky above the same column, or above the
// nearest island, without fall damage.
static void void_fall(int c) {
    if (wick_void(c)) return;
    conn_t *p = &s_conn[c];
    if (!p->gamemode && hurt(c, life_void(&p->life, net_millis()), HURT_VOID)) return;
    int32_t x = (int32_t)floor(p->x), z = (int32_t)floor(p->z);
    double tx = p->x, tz = p->z;
    int ground = column_ground(x, z);
    const island_t *best = NULL;
    int64_t best_d = 0;
    for (int i = 0; ground < 0 && i < g_world.island_count; ++i) {
        const island_t *is = &g_world.islands[i];
        int64_t dx = is->x - x, dz = is->z - z, d = dx*dx + dz*dz;
        if (!best || d < best_d) { best = is; best_d = d; }
    }
    if (best) {
        tx = best->x + 0.5; tz = best->z + 0.5;
        ground = column_ground(best->x, best->z);
        if (ground < 0) ground = best->top + ISLAND_LANDING_RISE;
    } else if (ground < 0) {
        tx = g_world.spawn_x + 0.5; tz = g_world.spawn_z + 0.5;
        ground = g_world.spawn_y - 1;
    }
    system_chat(c, "\u00a77You fell through the clouds...");
    teleport(c, tx, ground + 1 + VOID_RETURN_RISE, tz, p->yaw, p->pitch);
}

static void on_move(int c, bool has_pos, bool has_rot, rbuf_t *r) {
    conn_t *p = &s_conn[c];
    if (p->awaiting_tp) return;
    double x = p->x, y = p->y, z = p->z;
    float yaw = p->yaw, pitch = p->pitch;
    if (has_pos) { x = rb_f64(r); y = rb_f64(r); z = rb_f64(r); }
    if (has_rot) { yaw = rb_f32(r); pitch = rb_f32(r); }
    bool grounded = rb_u8(r) & 1;
    if (r->err || !(fabs(x) <= 30000000 && fabs(z) <= 30000000 && fabs(y) <= 20000000 &&
                    fabsf(yaw) <= 10000000 && fabsf(pitch) <= 10000000)) return;
    if (x != p->x || z != p->z || y != p->y) p->active_at = s_tick;
    p->x = x; p->y = y; p->z = z; p->yaw = yaw; p->pitch = pitch;
    if (!p->gamemode && y < p->life.peak && y >= WORLD_MIN_Y - 1 && y < WORLD_MIN_Y + WORLD_HEIGHT) {
        int bx = (int)floor(x), by = (int)floor(y), bz = (int)floor(z);
        if (cushions_fall(world_get_block(bx, by, bz)) ||
            cushions_fall(world_get_block(bx, by + 1, bz))) p->life.peak = y;
    }
    if (y < VOID_Y) { void_fall(c); return; }
    int damage = life_move(&p->life, y, grounded, p->gamemode);
    if (damage && hurt(c, damage, HURT_FALL)) return;
    recenter(c, floor_chunk(p->x), floor_chunk(p->z));
}

static void handle_play(int c, int id, rbuf_t *r) {
    conn_t *p = &s_conn[c];
    if (!p->life.health) {
        if (id == C_CLIENT_COMMAND && rb_varint(r) == 0 && !r->err) respawn(c);
        return;
    }
    switch (id) {
    case C_ACCEPT_TELEPORT:
        if (rb_varint(r) == p->tp_id && !r->err && r->pos == r->len) p->awaiting_tp = false;
        break;
    case C_KEEP_ALIVE: break;               // last_rx already updated
    case C_MOVE_POS:     on_move(c, true, false, r); break;
    case C_MOVE_POS_ROT: on_move(c, true, true, r); break;
    case C_MOVE_ROT:     on_move(c, false, true, r); break;
    case C_MOVE_STATUS:  on_move(c, false, false, r); break;
    case C_CHAT: {
        static char line[20 + 257];
        int prefix = snprintf(line, sizeof line, "<%s> ", p->name);
        int n = rb_string_limit(r, line + prefix, 257, 256);
        if (r->err) break;
        wbuf_t *w = pk(S_SYSTEM_CHAT);
        wb_text_n(w, line, prefix + n);
        wb_bool(w, false);
        pk_broadcast(-1);
        LOG("[chat] %s\n", line);
        break;
    }
    case C_CHAT_COMMAND: {
        static char cmd[257];
        int n = rb_string_limit(r, cmd, sizeof cmd, 256);
        if (r->err || memchr(cmd, 0, n)) break;
        handle_command(c, cmd);
        break;
    }
    case C_CONTAINER_CLICK: container_click(c, r); break;
    case C_CONTAINER_CLOSE:
        if (rb_varint(r) == p->inv.window && !r->err && r->pos == r->len && !inventory_close(&p->inv)) {
            p->inv.drag = p->inv.drag_set = 0;
            reopen_table(c);
            break;
        }
        send_inventory(c);
        break;
    case C_PLAYER_ACTION: {
        int32_t status = rb_varint(r), x, y, z;
        rb_position(r, &x, &y, &z);
        rb_u8(r);                           // face
        int32_t seq = rb_varint(r);
        if (r->err) break;
        if (status >= 0 && status <= 2) {
            mine(c, status, x, y, z);
            ack_block(c, seq);
        } else if (status == 3 || status == 4) {
            stack_t *s = inventory_hand(&p->inv, false);
            if (s->item != I_LOG) stack_take(s, status == 3 ? s->count : 1);
            send_inventory(c);
        } else if (status == 5) {
            p->eat = 0;                     // released the food early
        } else if (status == 6) {          // swap the held item with the offhand (F)
            stack_t *s = inventory_hand(&p->inv, false), *o = inventory_hand(&p->inv, true), held = *s;
            *s = *o;
            *o = held;
            send_inventory(c);
        }
        break;
    }
    case C_USE_ITEM_ON: {
        int32_t hand = rb_varint(r), x, y, z;
        rb_position(r, &x, &y, &z);
        int32_t face = rb_varint(r);
        rb_f32(r); rb_f32(r); rb_f32(r);
        rb_bool(r); rb_bool(r);
        int32_t seq = rb_varint(r);
        if (r->err) break;
        use_block(c, hand, face, x, y, z);
        ack_block(c, seq);
        break;
    }
    case C_SET_CARRIED_ITEM: {
        int s = (int16_t)rb_u16(r);
        if (!r->err && s >= 0 && s < 9) {
            if (s != p->inv.held) p->dig.state = 0;
            p->inv.held = (uint8_t)s;
        }
        break;
    }
    case C_SET_CREATIVE_SLOT: {
        int slot = (int16_t)rb_u16(r);
        int32_t count = rb_varint(r);
        int32_t item = count > 0 ? rb_varint(r) : 0;
        int index = inventory_index(0, slot); // always player-menu numbering
        bool armor = index >= INV_ARMOR;
        if (count > 0 && (rb_varint(r) || rb_varint(r))) r->err = true;
        if (!p->gamemode || r->err || r->pos != r->len || index < INV_HOTBAR ||
            count < 0 || count > stack_limit(item) || (count && armor &&
            (count != 1 || ITEM_INFO[item].armor_slot != slot)) ||
            item == I_LOG || p->inv.s[index].item == I_LOG) {
            send_inventory(c);
        } else {
            p->inv.s[index] = count ? (stack_t){item, count} : (stack_t){0};
        }
        break;
    }
    case 0x19: combat_interact(c, r); break;
    case 0x2a: {
        int flags = rb_u8(r);
        if (!r->err && r->pos == r->len) p->sneaking = (flags & 32) != 0;
        break;
    }
    case 0x40: {
        int hand = rb_varint(r), seq = rb_varint(r);
        float yaw = rb_f32(r), pitch = rb_f32(r);
        if (!r->err && r->pos == r->len && (unsigned)hand < 2 &&
            fabsf(yaw) <= 10000000 && fabsf(pitch) <= 90 && !p->awaiting_tp) {
            p->yaw = yaw; p->pitch = pitch;
            if (!game_use(c,hand,0,-1,0)) records_use(c,hand);
            ack_block(c,seq);
        }
        break;
    }
    case C_SWING: {
        p->swung_at = p->active_at = s_tick;
        wbuf_t *w = pk(S_ANIMATE);
        wb_varint(w, p->eid);
        wb_u8(w, rb_varint(r) == 1 ? 3 : 0);
        pk_broadcast(c);
        break;
    }
    default: break;
    }
}

static bool valid_name(const char *name, int n) {
    if (n < 3 || n > 16) return false;
    for (int i = 0; i < n; ++i) {
        char ch = name[i];
        if (!(ch >= 'a' && ch <= 'z') && !(ch >= 'A' && ch <= 'Z') &&
            !(ch >= '0' && ch <= '9') && ch != '_') return false;
    }
    return true;
}

// Compression starts exactly when Login Start reserves a slot and name.
// The reservation lasts through configuration and play until server_on_close.
static bool can_join(int c) {
    int others = 0;
    for (int i = 0; i < MAX_CONNS; ++i) {
        if (i == c || !s_conn[i].used || !s_conn[i].compress) continue;
        if (!strcmp(s_conn[i].name, s_conn[c].name)) return false;
        ++others;
    }
    return others < MAX_PLAYERS && records_admit(s_conn[c].name);
}

static void handle_packet(int c, int id, rbuf_t *r) {
    conn_t *p = &s_conn[c];
    switch (p->state) {
    case ST_HANDSHAKE:
        if (id == 0x00) {
            int32_t proto = rb_varint(r);
            static char addr[256];
            rb_string_limit(r, addr, sizeof addr, 255);
            rb_u16(r);
            int32_t intent = rb_varint(r);
            if (r->err) { p->closing = true; break; }
            p->state = intent == 1 ? ST_STATUS : ST_LOGIN;
            if (p->state == ST_LOGIN && proto != MC_PROTOCOL_VERSION) {
                kick(c, "BareSkies needs Minecraft " MC_VERSION_NAME);
            }
        }
        break;
    case ST_STATUS:
        if (id == 0x00) send_status(c);
        else if (id == 0x01) {
            int64_t v = rb_i64(r);
            wb_i64(pk(S_PONG), v);
            pk_send(c);
            net_flush(c);
            p->closing = true;
        }
        break;
    case ST_LOGIN:
        if (id == 0x00) {
            if (p->compress) { p->closing = true; break; }
            // Validate the full field before narrowing to the ASCII name buffer.
            static char name[3 * 16 + 1];
            int n = rb_string_limit(r, name, sizeof name, 16);
            rb_bytes(r, p->uuid, 16);
            if (r->err || !valid_name(name, n)) { kick(c, "Invalid player name"); break; }
            memcpy(p->name, name, n + 1);
            if (!records_admit(p->name)) { kick(c, "This sky's crew list is full"); break; }
            if (!can_join(c)) { kick(c, "Server full or name in use"); break; }
            wb_varint(pk(S_LOGIN_COMPRESSION), COMPRESS_THRESHOLD);
            pk_send(c);
            p->compress = true;
            wbuf_t *w = pk(S_LOGIN_SUCCESS);
            wb_bytes(w, p->uuid, 16);
            wb_string(w, p->name);
            wb_varint(w, 0);
            pk_send(c);
        } else if (id == 0x03) {            // login acknowledged
            if (!p->compress) { p->closing = true; break; }
            p->state = ST_CONFIG;
            send_raw(c, GEN_KNOWN_PACKS, sizeof(GEN_KNOWN_PACKS));
            wbuf_t *w = pk(S_CFG_PLUGIN);
            wb_string(w, "minecraft:brand");
            wb_string(w, MC_BRAND);
            pk_send(c);
            w = pk(S_CFG_FEATURES);
            wb_varint(w, 1);
            wb_string(w, "minecraft:vanilla");
            pk_send(c);
        }
        break;
    case ST_CONFIG:
        if (id == C_CFG_KNOWN_PACKS) {
            send_raw(c, GEN_REGISTRIES, sizeof(GEN_REGISTRIES));
            send_raw(c, GEN_TAGS, sizeof(GEN_TAGS));
            pk(S_CFG_FINISH);
            pk_send(c);
            p->state = ST_FINISH;
        } else if (id == C_CFG_FINISH_ACK) p->closing = true;
        break;
    case ST_FINISH:
        if (id == C_CFG_FINISH_ACK) {
            if (!p->compress || !can_join(c)) { p->closing = true; break; }
            p->state = ST_PLAY;
            p->last_ka = net_millis();
            join_world(c);
        }
        break;
    case ST_PLAY:
        handle_play(c, id, r);
        break;
    }
}

// ---------------- transport callbacks ----------------
void server_on_open(int c) {
    conn_t *p = &s_conn[c];
    memset(p, 0, sizeof(*p));
    p->used = true;
    p->state = ST_HANDSHAKE;
    p->last_rx = net_millis();
}

void server_on_close(int c) {
    conn_t *p = &s_conn[c];
    if (!p->used) return;
    leave_world(c);
    p->used = false;
}

void server_on_data(int c, const uint8_t *data, int len) {
    conn_t *p = &s_conn[c];
    if (!p->used || p->closing) return;
    p->last_rx = net_millis();
    while (len > 0) {
        int space = RECV_BUF_SIZE - p->rlen;
        int n = len < space ? len : space;
        memcpy(p->rbuf + p->rlen, data, (size_t)n);
        p->rlen += n; data += n; len -= n;

        int off = 0;
        while (off < p->rlen && !p->closing) {
            int32_t plen;
            int h = varint_try_decode(p->rbuf + off, p->rlen - off, &plen);
            if (h == 0) break; // fragmented length prefix, plen is not set yet
            if (h < 0 || plen < 0 || plen > RECV_BUF_SIZE - 5) { LOG("bad packet length\n"); p->closing = true; break; }
            if (off + h + plen > p->rlen) break;      // incomplete
            rbuf_t r;
            rb_init(&r, p->rbuf + off + h, plen);
            if (p->compress && rb_varint(&r) != 0) {
                // Client compressed a large packet (>= threshold). We don't inflate on the
                // device; such packets (huge item NBT, books) are rare and safe to ignore.
                LOG("ignoring compressed client packet (%d B)\n", (int)plen);
                if (p->in_world) send_inventory(c); // may have been a large predicted click
            } else {
                int32_t id = rb_varint(&r);
                if (!r.err) handle_packet(c, id, &r);
            }
            off += h + plen;
        }
        if (off > 0) {
            memmove(p->rbuf, p->rbuf + off, (size_t)(p->rlen - off));
            p->rlen -= off;
        }
        if (p->rlen == RECV_BUF_SIZE) { LOG("recv buffer full\n"); p->closing = true; }
        if (p->closing) return;
    }
}

// ---------------- tick ----------------
static void sync_movement(int c) {
    conn_t *p = &s_conn[c];
    double dx = p->x - p->bx, dy = p->y - p->by, dz = p->z - p->bz;
    bool moved = dx != 0 || dy != 0 || dz != 0;
    bool turned = p->yaw != p->byaw || p->pitch != p->bpitch;
    if (!moved && !turned) return;
    wbuf_t *w;
    if (fabs(dx) < 7.9 && fabs(dy) < 7.9 && fabs(dz) < 7.9) {
        w = pk(S_MOVE_ENTITY_POSROT);
        wb_varint(w, p->eid);
        wb_u16(w, (uint16_t)(int16_t)(lround(p->x * 4096) - lround(p->bx * 4096)));
        wb_u16(w, (uint16_t)(int16_t)(lround(p->y * 4096) - lround(p->by * 4096)));
        wb_u16(w, (uint16_t)(int16_t)(lround(p->z * 4096) - lround(p->bz * 4096)));
        wb_u8(w, angle_byte(p->yaw));
        wb_u8(w, angle_byte(p->pitch));
        wb_bool(w, p->life.grounded);
    } else {
        w = pk(S_ENTITY_POS_SYNC);
        wb_varint(w, p->eid);
        wb_f64(w, p->x); wb_f64(w, p->y); wb_f64(w, p->z);
        wb_f64(w, 0); wb_f64(w, 0); wb_f64(w, 0);
        wb_f32(w, p->yaw); wb_f32(w, p->pitch);
        wb_bool(w, p->life.grounded);
    }
    pk_broadcast(c);
    if (turned) {
        w = pk(S_ROTATE_HEAD);
        wb_varint(w, p->eid);
        wb_u8(w, angle_byte(p->yaw));
        pk_broadcast(c);
    }
    // Keep sub-unit precision consistent with what clients reconstructed.
    p->bx = lround(p->x * 4096) / 4096.0;
    p->by = lround(p->y * 4096) / 4096.0;
    p->bz = lround(p->z * 4096) / 4096.0;
    p->byaw = p->yaw; p->bpitch = p->pitch;
}

static void game_refresh(void) {
    for (int c=0; c<MAX_CONNS; ++c)
        if (s_conn[c].in_world) memset(s_conn[c].sent, 0, sizeof s_conn[c].sent);
}

#include "combat.inc"
#include "mobs.inc"
#include "wick.inc"
#include "story.inc"
#include "travel.inc"
#include "storage.inc"
#include "smelting.inc"
#include "records.inc"
#ifdef BARESKIES_TEST_COMMANDS
#include "fight_test.inc"
#endif

void server_init(void) {
    memset(world_layers, 0, sizeof world_layers);
    memset(&g_game, 0, sizeof g_game);
    memset(s_conn, 0, sizeof(s_conn));
    build_spiral();
    // Reuse the saved world if there is one; otherwise roll a random seed and save it at once,
    // so the world survives reboots even before anyone builds.
    uint32_t seed;
    uint8_t phase[sizeof g_world.phase];
    bool loaded = persist_load(&seed, phase);
    if (!loaded) seed = net_random32() | 1u;
    world_init(seed);
    if (loaded) memcpy(g_world.phase, phase, sizeof phase);
    combat_init();
    mobs_init();
    story_init();
    wick_init();
    records_init();
    if (!loaded) persist_save();
    LOG("[BareSkies] world seed %lu: %d islands, spawn %ld %ld %ld\n",
        (unsigned long)g_world.seed, g_world.island_count,
        (long)g_world.spawn_x, (long)g_world.spawn_y, (long)g_world.spawn_z);
}

static uint32_t s_idle_tick;

// Flash work runs between ticks, not inside one.
void server_idle(void) {
    s_idle_tick = s_tick;
    if (!persist_prepare()) persist_poll(net_millis());
}

void server_tick(void) {
#ifdef BARESKIES_TEST_COMMANDS
    uint32_t started = net_micros();
#endif
    uint32_t now = net_millis();
    s_tick++;
    s_world_age++;
    if (s_tick - s_idle_tick > TICKS_PER_SECOND) persist_poll(now); // never idle: save anyway
    smelting_tick();
    storage_tick();
    story_tick();
    records_tick();
#ifndef COMBAT_FIXTURE
    travel_tick();
#endif
#ifdef BARESKIES_TEST_COMMANDS
    perf.measuring = true;
    uint32_t mark = net_micros();
    int active = 0;
    for (int i=1; i<=8; ++i) active += entities[i].kind != ENT_NONE;
    if (active > perf.peak_mobs) perf.peak_mobs = active;
#endif
    combat_tick();
#ifdef BARESKIES_TEST_COMMANDS
    mark = measure_step(mark, &perf.combat);
#endif
#ifndef COMBAT_FIXTURE
    mobs_tick();
#endif
#ifdef BARESKIES_TEST_COMMANDS
    mark = measure_step(mark, &perf.mobs);
#endif
#ifndef COMBAT_FIXTURE
    wick_tick();
#endif
#ifdef BARESKIES_TEST_COMMANDS
    mark = measure_step(mark, &perf.wick);
#endif
    entity_sync();
#ifdef BARESKIES_TEST_COMMANDS
    measure_step(mark, &perf.sync);
    perf.measuring = false;
    if (++perf.ticks % TICKS_PER_SECOND == 0) {
        for (int i=0; i<MAX_CONNS; ++i) {
            if (perf.bytes[i] > perf.peak_bytes) perf.peak_bytes = perf.bytes[i];
            perf.bytes[i] = 0;
        }
    }
#endif
    for (int c = 0; c < MAX_CONNS; c++) {
        conn_t *p = &s_conn[c];
        if (!p->used) continue;
        if (!p->closing && now - p->last_rx > TIMEOUT_MS) { LOG("timeout slot %d\n", c); kick(c, "Timed out"); }
        if (!p->closing && p->state == ST_PLAY && p->in_world) {
            if (now - p->last_ka >= KEEPALIVE_MS) {
                p->last_ka = now;
                wb_i64(pk(S_KEEP_ALIVE), (int64_t)now);
                pk_send(c);
            }
            if (p->life.health) sync_movement(c);
            stream_chunks(c, 64);
        }
        if (p->closing) {
            net_flush(c);
            net_close(c);
            server_on_close(c);
            continue;
        }
        net_flush(c);
    }
#ifdef BARESKIES_TEST_COMMANDS
    uint32_t elapsed = measure_step(started, &perf.worst) - started;
    if (active == 8) {
        ++perf.full_ticks;
        if (elapsed > perf.full_worst) perf.full_worst = elapsed;
    }
#endif
}
