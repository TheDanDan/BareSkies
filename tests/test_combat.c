#define COMBAT_FIXTURE
// Combat stream: melee, damage to players and entity sync, driven through the
// transport callbacks. A mirror per connection decodes what each client would
// believe, so movement, visibility and bandwidth are checked from the wire.
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
static bool mock_mob_hit(int slot, int c, int damage);
static bool mock_wick_hit(int c, int damage);
static bool mock_wick_active(int c);
#define COMBAT_MOB_HIT mock_mob_hit
#define COMBAT_WICK_HIT mock_wick_hit
#define COMBAT_WICK_ACTIVE mock_wick_active
#include "../src/server.c"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); exit(1); } } while (0)

static uint32_t us, ms = 100;
uint32_t net_millis(void) { return ms; }
uint32_t net_micros(void) { return us += 10000; }
void log_printf(const char *fmt, ...) { (void)fmt; }
void net_flush(int c) { (void)c; }
void net_close(int c) { (void)c; }
bool persist_load(uint32_t *seed, uint8_t *phase) { (void)seed; (void)phase; return false; }
uint32_t net_random32(void) { return WORLD_SEED; }
bool persist_save(void) { return true; }
void persist_poll(uint32_t now) { (void)now; }
void persist_mark_dirty(void) {}
void persist_request(void) { persist_mark_dirty(); }
bool persist_prepare(void) { return false; }
bool persist_read_only(void) { return false; }

// ---------------- client mirror ----------------
enum { MIRROR = 64 };
typedef struct { int32_t eid; int type; int64_t x, y, z; uint8_t yaw; bool dead; } ment_t;
typedef struct {
    ment_t e[MIRROR];
    int counts[256];
    int64_t entity_bytes;          // entity traffic for non-player entities
    int last_damage_type, last_damage_cause, last_damage_eid, last_status, last_status_eid;
    int velocity[3], velocity_eid, meta_count, attr_count, equip_count, equip_eid, crit_eid;
    float hurt_yaw;
    char chat[160];
    int chat_len;
    uint32_t odd_tick_updates;     // entity packets in odd ticks: must stay 0
} mirror_t;
static mirror_t mir[MAX_CONNS];

static bool said(const mirror_t *m, const char *text) {
    int n = (int)strlen(text);
    for (int i = 0; i + n <= m->chat_len; ++i) if (!memcmp(m->chat + i, text, n)) return true;
    return false;
}
static bool is_player_eid(int32_t eid) {
    for (int c = 0; c < MAX_CONNS; ++c) if (s_conn[c].used && s_conn[c].eid == eid) return true;
    return false;
}
static ment_t *find(mirror_t *m, int32_t eid) {
    for (int i = 0; i < MIRROR; ++i) if (m->e[i].eid == eid) return &m->e[i];
    return NULL;
}

static void observe(int c, const uint8_t *data, int len) {
    rbuf_t r;
    rb_init(&r, data, len);
    int n = rb_varint(&r);
    if (r.err || n != len - r.pos || rb_varint(&r)) return;   // fragment or not ours
    int id = rb_varint(&r);
    if (r.err || id < 0 || id > 255) return;
    mirror_t *m = &mir[c];
    m->counts[id]++;
    int32_t eid = 0;
    switch (id) {
    case S_ADD_ENTITY: {
        eid = rb_varint(&r);
        uint8_t uuid[16]; rb_bytes(&r, uuid, 16);
        int type = rb_varint(&r);
        double x = rb_f64(&r), y = rb_f64(&r), z = rb_f64(&r);
        rb_u8(&r); uint8_t yaw = rb_u8(&r);
        if (type == MC_ENTITY_PLAYER) return;
        CHECK(!find(m, eid));            // never spawned twice
        ment_t *e = find(m, 0);
        CHECK(e);
        *e = (ment_t){eid, type, llround(x * 4096), llround(y * 4096), llround(z * 4096), yaw, false};
        break;
    }
    case S_MOVE_ENTITY_POS: case S_MOVE_ENTITY_POSROT: {
        eid = rb_varint(&r);
        int16_t dx = (int16_t)rb_u16(&r), dy = (int16_t)rb_u16(&r), dz = (int16_t)rb_u16(&r);
        ment_t *e = find(m, eid);
        if (!e) return;  // a player
        e->x += dx; e->y += dy; e->z += dz;
        if (id == S_MOVE_ENTITY_POSROT) e->yaw = rb_u8(&r);
        break;
    }
    case S_MOVE_ENTITY_ROT: {
        eid = rb_varint(&r);
        ment_t *e = find(m, eid);
        CHECK(e);
        e->yaw = rb_u8(&r);
        break;
    }
    case S_ENTITY_POS_SYNC: {
        eid = rb_varint(&r);
        ment_t *e = find(m, eid);
        if (!e) return;
        e->x = llround(rb_f64(&r) * 4096); e->y = llround(rb_f64(&r) * 4096); e->z = llround(rb_f64(&r) * 4096);
        rb_f64(&r); rb_f64(&r); rb_f64(&r);
        e->yaw = (uint8_t)lroundf(rb_f32(&r) * 256 / 360);
        break;
    }
    case S_REMOVE_ENTITIES: {
        int k = rb_varint(&r);
        for (int i = 0; i < k; ++i) {
            eid = rb_varint(&r);
            ment_t *e = find(m, eid);
            if (e) *e = (ment_t){0};
        }
        break;
    }
    case S_ENTITY_EVENT:
        eid = rb_i32(&r);
        m->last_status = (int8_t)rb_u8(&r);
        m->last_status_eid = eid;
        if (m->last_status == 3) { ment_t *e = find(m, eid); CHECK(e); e->dead = true; }
        break;
    case S_DAMAGE_EVENT:
        eid = m->last_damage_eid = rb_varint(&r);
        m->last_damage_type = rb_varint(&r);
        m->last_damage_cause = rb_varint(&r);
        break;
    case S_HURT_ANIMATION:
        rb_varint(&r);
        m->hurt_yaw = rb_f32(&r);
        return;
    case S_SET_ENTITY_MOTION:
        eid = m->velocity_eid = rb_varint(&r);
        for (int i = 0; i < 3; ++i) m->velocity[i] = (int16_t)rb_u16(&r);
        break;
    case S_SET_ENTITY_DATA: eid = rb_varint(&r); m->meta_count++; break;
    case S_UPDATE_ATTRIBUTES: eid = rb_varint(&r); if (!is_player_eid(eid)) m->attr_count++; break;
    case S_SET_EQUIPMENT: eid = m->equip_eid = rb_varint(&r); m->equip_count++; break;
    case S_ANIMATE: eid = rb_varint(&r); if (rb_u8(&r) == 4) m->crit_eid = eid; break;
    case S_ROTATE_HEAD: {
        eid = rb_varint(&r);
        ment_t *e = find(m, eid);
        if (e) e->yaw = rb_u8(&r);
        break;
    }
    case S_SYSTEM_CHAT: {
        int k = len - r.pos < (int)sizeof m->chat - 1 ? len - r.pos : (int)sizeof m->chat - 1;
        rb_bytes(&r, m->chat, k); m->chat_len = k;
        return;
    }
    default: return;
    }
    if (eid && !is_player_eid(eid)) {
        m->entity_bytes += len;
        if (s_tick & 1 && id != S_DAMAGE_EVENT && id != S_ANIMATE && id != S_ENTITY_EVENT &&
            id != S_REMOVE_ENTITIES && id != S_SET_ENTITY_MOTION) m->odd_tick_updates++;
    }
}

bool net_send(int c, const void *data, int len) {
    if (s_conn[c].state == ST_PLAY && s_conn[c].compress) observe(c, data, len);
    return true;
}

// ---------------- client input ----------------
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
    server_on_data(conn, p, w.len + n);
}
static void packet(int c, int id, int value) {
    begin(c, id);
    if (value >= 0) wb_varint(&w, value);
    deliver();
}
static void join(int c, const char *name) {
    server_on_open(c);
    begin(c, 0);
    wb_varint(&w, MC_PROTOCOL_VERSION); wb_string(&w, "localhost"); wb_u16(&w, 25565); wb_varint(&w, 2);
    deliver();
    begin(c, 0);
    wb_string(&w, name); wb_i64(&w, 0); wb_i64(&w, c);
    deliver();
    packet(c, 3, -1);
    packet(c, C_CFG_KNOWN_PACKS, 0);
    packet(c, C_CFG_FINISH_ACK, -1);
    CHECK(s_conn[c].in_world);
    packet(c, C_ACCEPT_TELEPORT, s_conn[c].tp_id);
    CHECK(!s_conn[c].awaiting_tp);
    memset(s_conn[c].sent, 0xff, sizeof s_conn[c].sent);   // the whole window is loaded
}
static void attack(int c, int32_t eid) {
    begin(c, 0x19);
    wb_varint(&w, eid); wb_varint(&w, 1); wb_bool(&w, false);
    deliver();
}
static void interact(int c, int32_t eid, int hand) {
    begin(c, 0x19);
    wb_varint(&w, eid); wb_varint(&w, 0); wb_varint(&w, hand); wb_bool(&w, false);
    deliver();
}
static void tick(int n) { while (n-- > 0) server_tick(); }
static void even(void) { if (!(s_tick & 1)) server_tick(); }   // next tick is a sync tick
static void place(int c, double x, double y, double z) {
    s_conn[c].x = x; s_conn[c].y = y; s_conn[c].z = z;
    s_conn[c].life.peak = y; s_conn[c].life.grounded = true;
}

// ---------------- encounter mocks ----------------
static int mob_calls, demo_mob_damage, mob_c, wick_calls, wick_damage;
static bool mob_counted = true, mob_kill_inside = true, wick_on;
static bool mock_mob_hit(int slot, int c, int damage) {
    ++mob_calls; demo_mob_damage = damage; mob_c = c;
    if (!mob_counted) return false;
    entity_t *e = &entities[slot];
    if (damage >= e->hp) {
        e->hp = 0;
        if (mob_kill_inside) entity_remove(slot);
    } else e->hp -= damage;
    return true;
}
static bool mock_wick_hit(int c, int damage) { (void)c; ++wick_calls; wick_damage = damage; return true; }
static bool mock_wick_active(int c) { (void)c; return wick_on; }

static int sx, sz;            // test origin, high above spawn
enum { SY = 230 };
static int32_t fpb(double v) { return (int32_t)floor(v * FP); }

// ---------------- tests ----------------
static void registry_ids(void) {
    // Walk the framed configuration packets for the damage_type registry.
    const uint8_t *d = GEN_REGISTRIES;
    int len = sizeof GEN_REGISTRIES, found = 0;
    while (len > 0) {
        int32_t plen;
        int h = varint_try_decode(d, len, &plen);
        CHECK(h > 0 && h + plen <= len);
        rbuf_t r; rb_init(&r, d + h, plen);
        int id = rb_varint(&r);
        char name[64];
        rb_string_limit(&r, name, sizeof name, 63);
        if (id == 7 && !strcmp(name, "minecraft:damage_type")) {
            int n = rb_varint(&r);
            for (int i = 0; i < n; ++i) {
                char e[64];
                rb_string_limit(&r, e, sizeof e, 63);
                CHECK(!rb_bool(&r));          // data-less, from the known pack
                if (!strcmp(e, "minecraft:mob_attack")) { CHECK(i == DAMAGE_MOB_ATTACK); ++found; }
                if (!strcmp(e, "minecraft:player_attack")) { CHECK(i == DAMAGE_PLAYER_ATTACK); ++found; }
                if (!strcmp(e, "minecraft:generic")) { CHECK(i == DAMAGE_GENERIC); ++found; }
            }
        }
        d += h + plen; len -= h + plen;
    }
    CHECK(found == 3);
}

static void los(void) {
    int y = SY * FP + 128;
    CHECK(combat_los(sx * FP, y, sz * FP, (sx + 10) * FP + 100, y, (sz + 3) * FP));
    CHECK(world_set_block(sx + 5, SY, sz + 1, B_STONE));
    CHECK(!combat_los(sx * FP, y, sz * FP + 128, (sx + 10) * FP, y, sz * FP + 400));
    // Clear blocks: water and short grass don't stop a ray.
    CHECK(world_set_block(sx + 5, SY, sz + 1, B_WATER));
    CHECK(combat_los(sx * FP, y, sz * FP + 128, (sx + 10) * FP, y, sz * FP + 400));
    CHECK(world_set_block(sx + 5, SY, sz + 1, B_SHORT_GRASS));
    CHECK(combat_los(sx * FP, y, sz * FP + 128, (sx + 10) * FP, y, sz * FP + 400));
    CHECK(world_set_block(sx + 5, SY, sz + 1, B_AIR));
    // Both end cells count; long rays are refused.
    CHECK(world_set_block(sx, SY, sz, B_STONE));
    CHECK(!combat_los(sx * FP + 10, y, sz * FP + 10, (sx + 2) * FP, y, sz * FP));
    CHECK(!combat_los((sx + 2) * FP, y, sz * FP, sx * FP + 10, y, sz * FP + 10));
    CHECK(world_set_block(sx, SY, sz, B_AIR));
    CHECK(!combat_los(sx * FP, y, sz * FP, (sx + 70) * FP, y, sz * FP));
    // Diagonal through a corner gap: the tie steps x first and checks that cell.
    CHECK(world_set_block(sx + 1, SY, sz, B_STONE));
    CHECK(!combat_los(sx * FP + 128, y, sz * FP + 128, (sx + 1) * FP + 128, y, (sz + 1) * FP + 128));
    CHECK(world_set_block(sx + 1, SY, sz, B_AIR));
    CHECK(combat_los(sx * FP + 128, y, sz * FP + 128, (sx + 1) * FP + 128, y, (sz + 1) * FP + 128));
    // Vertical and same-cell rays.
    CHECK(combat_los(sx * FP, y, sz * FP, sx * FP, y + 5 * FP, sz * FP));
    CHECK(combat_los(sx * FP + 3, y, sz * FP + 3, sx * FP + 9, y + 2, sz * FP + 9));
    CHECK(cb_weapon(0) == 1 && cb_weapon(I_WOODEN_SWORD) == 3 && cb_weapon(I_STONE_SWORD) == 4 &&
          cb_weapon(I_IRON_SWORD) == 6 && cb_weapon(I_BLADE) == 9 && cb_weapon(I_IRON_AXE) == 5 &&
          cb_weapon(I_WOODEN_PICKAXE) == 2 && cb_weapon(I_COBBLESTONE) == 1);
    float a = cb_atan2(1, 0), b = cb_atan2(-1, -1), c = cb_atan2(0, -3), d = cb_atan2(1, 2);
    CHECK(fabsf(a - 90) < 0.5f && fabsf(b + 135) < 0.5f && fabsf(c - 180) < 0.5f && fabsf(d - 26.565f) < 0.5f);
}

// Spawn, metadata, movement, rotation, hiding and showing, seen from the wire.
static void sync(void) {
    place(0, sx + 0.5, SY, sz + 0.5);
    place(1, sx + 0.5, SY, sz + 40.5);
    even();
    entity_spawn(1, ENT_DECKHAND, fpb(sx + 2.5), SY * FP, fpb(sz + 0.5), 16);
    entity_spawn(0, ENT_WICK, fpb(sx - 4.5), SY * FP, fpb(sz + 0.5), 720);
    entities[0].flags = POSE_INHALE << 4;
    int32_t deck = entities[1].eid, wick = entities[0].eid;
    CHECK(deck != wick && deck > s_conn[1].eid);
    tick(1);
    ment_t *e = find(&mir[0], deck);
    CHECK(e && e->type == 65 && e->x == llround((sx + 2.5) * 4096) && e->y == SY * 4096);
    CHECK(find(&mir[0], wick) && find(&mir[0], wick)->type == 17);
    CHECK(mir[0].attr_count == 1 && mir[0].meta_count >= 1);      // Wick scale and pose
    CHECK(find(&mir[1], deck));                                  // 40 blocks away: still in view
    // Movement: relative under 8 blocks, absolute beyond, never in odd ticks.
    entities[1].x += 300; entities[1].yaw = 64;
    tick(1);
    CHECK(find(&mir[0], deck)->x != (int64_t)entities[1].x * 16);  // odd tick: not yet sent
    tick(1);
    CHECK(find(&mir[0], deck)->x == (int64_t)entities[1].x * 16 && find(&mir[0], deck)->yaw == 64);
    entities[1].z += 12 * FP;
    tick(2);
    CHECK(find(&mir[0], deck)->z == (int64_t)entities[1].z * 16 && mir[0].counts[S_ENTITY_POS_SYNC]);
    int metas = mir[0].meta_count;
    entities[1].flags |= EF_AGGRO;
    tick(2);
    CHECK(mir[0].meta_count == metas + 1);
    tick(4);
    CHECK(mir[0].meta_count == metas + 1);                       // unchanged flags send nothing
    // Out of range for player 1 only: removed there, kept for player 0.
    entities[1].z = fpb(sz - 30.5);
    tick(2);
    CHECK(!find(&mir[1], deck) && find(&mir[0], deck));
    entities[1].z = fpb(sz + 0.5);
    tick(2);
    CHECK(find(&mir[1], deck) && find(&mir[1], deck)->z == (int64_t)entities[1].z * 16);
    // A refreshed chunk window doesn't hide what is already shown.
    game_refresh();
    tick(2);
    CHECK(find(&mir[0], deck));
    memset(s_conn[0].sent, 0xff, sizeof s_conn[0].sent);
    memset(s_conn[1].sent, 0xff, sizeof s_conn[1].sent);
    // Silent despawn of Wick and an alternate-model Deckhand in the same tick.
    entity_remove(0);
    entity_spawn(2, ENT_DECKHAND, fpb(sx + 1.5), SY * FP, fpb(sz + 3.5), 16);
    entities[2].flags = EF_ALT;
    tick(2);
    CHECK(!find(&mir[0], wick) && mir[0].last_status_eid != wick);
    CHECK(find(&mir[0], entities[2].eid)->type == 148);
    // Overwriting a slot without entity_remove still retires the old entity.
    int32_t old = entities[2].eid;
    entity_spawn(2, ENT_STOKER, fpb(sx + 1.5), SY * FP + 512, fpb(sz + 3.5), 20);
    tick(2);
    CHECK(!find(&mir[0], old) && find(&mir[0], entities[2].eid)->type == 14);
    entity_remove(2);
    entity_spawn(9, ENT_POT, fpb(sx + 3), SY * FP, fpb(sz + 3), 1);
    tick(2);
    CHECK(find(&mir[0], entities[9].eid)->type == 15);
    entity_remove(9);
    entity_spawn(10, ENT_DECKHAND, 0, 0, 0, 1);   // out of range: ignored
    entity_spawn(3, 99, 0, 0, 0, 1);
    CHECK(!entities[3].kind);
    tick(2);
    CHECK(!mir[0].odd_tick_updates && !mir[1].odd_tick_updates);
}

static void melee(void) {
    place(0, sx + 0.5, SY, sz + 0.5);
    entities[1].x = fpb(sx + 2.5); entities[1].z = fpb(sz + 0.5); entities[1].hp = 1000;
    tick(2);
    int32_t deck = entities[1].eid;
    // Bare hand, then the 12-tick gate, then an iron sword.
    attack(0, deck);
    CHECK(mob_calls == 1 && demo_mob_damage == 1 && mob_c == 0);
    CHECK(mir[0].last_damage_eid == deck && mir[0].last_damage_type == DAMAGE_PLAYER_ATTACK &&
          mir[0].last_damage_cause == s_conn[0].eid + 1 && s_conn[0].swung_at == s_tick);
    s_conn[0].inv.s[INV_HOTBAR] = (stack_t){I_IRON_SWORD, 1};
    tick(1); attack(0, deck);
    tick(10); attack(0, deck);
    CHECK(mob_calls == 1);
    tick(1); attack(0, deck);
    CHECK(mob_calls == 2 && demo_mob_damage == 6);
    // Uncounted attempts don't spend the gate.
    mob_counted = false;
    tick(12); attack(0, deck);
    CHECK(mob_calls == 3);
    mob_counted = true;
    tick(1); attack(0, deck);
    CHECK(mob_calls == 4);
    // Flooding one tick processes one request.
    tick(12);
    for (int i = 0; i < 50; ++i) attack(0, deck);
    CHECK(mob_calls == 5);
    // Reach is 3.5 blocks to the hurtbox: 3.4 to the box face hits, 3.6 misses.
    entities[1].x = fpb(sx + 0.5 + 3.6 + 0.3); tick(2); tick(12); attack(0, deck);
    CHECK(mob_calls == 5);
    entities[1].x = fpb(sx + 0.5 + 3.4 + 0.3); tick(2); attack(0, deck);
    CHECK(mob_calls == 6);
    // A wall between blocks the hit.
    entities[1].x = fpb(sx + 2.5); tick(2); tick(12);
    CHECK(world_set_block(sx + 1, SY + 1, sz, B_STONE));
    CHECK(world_set_block(sx + 1, SY, sz, B_STONE));
    attack(0, deck);
    CHECK(mob_calls == 6);
    CHECK(world_set_block(sx + 1, SY + 1, sz, B_AIR) && world_set_block(sx + 1, SY, sz, B_AIR));
    // Unknown ids, players, unseen entities, a pending teleport and malformed packets.
    attack(0, 99999); attack(0, s_conn[1].eid);
    s_cb_sent[1].viewers &= (uint8_t)~1; attack(0, deck); s_cb_sent[1].viewers |= 1;
    s_conn[0].awaiting_tp = true; attack(0, deck); s_conn[0].awaiting_tp = false;
    begin(0, 0x19); wb_varint(&w, deck); wb_varint(&w, 1); deliver();                  // no sneak flag
    begin(0, 0x19); wb_varint(&w, deck); wb_varint(&w, 1); wb_bool(&w, 0); wb_u8(&w, 0); deliver();
    begin(0, 0x19); wb_varint(&w, deck); wb_varint(&w, 7); wb_bool(&w, 0); deliver();
    CHECK(mob_calls == 6);
    attack(0, deck);                 // same tick as the walled attempt: one request per tick
    CHECK(mob_calls == 6);
    tick(1); attack(0, deck);
    CHECK(mob_calls == 7);
    // Crits: falling and airborne, x1.5 on mobs; Wick takes base damage.
    tick(12);
    s_conn[0].life.grounded = false; s_conn[0].life.peak = SY + 1;
    attack(0, deck);
    CHECK(mob_calls == 8 && demo_mob_damage == 9 && mir[0].crit_eid == deck);
    entity_spawn(0, ENT_WICK, fpb(sx - 2), SY * FP, fpb(sz + 0.5), 720);
    tick(2); tick(12);
    attack(0, entities[0].eid);
    CHECK(wick_calls == 1 && wick_damage == 6);
    place(0, sx + 0.5, SY, sz + 0.5);
    // Interact: the Allay accepts a click with an item, nothing else does.
    entity_remove(0);
    entity_spawn(0, ENT_ALLAY, fpb(sx - 1), SY * FP, fpb(sz + 0.5), 1);
    tick(2);
    interact(0, entities[0].eid, 0);
    CHECK(wick_calls == 1 && mob_calls == 8);
    entity_remove(0);
    // Death inside a hit: status 3, then poof and removal 20 ticks later.
    mob_kill_inside = true;
    entities[1].hp = 6;
    tick(2); tick(12);
    s_conn[0].life.grounded = true;
    attack(0, deck);
    CHECK(!entities[1].kind && mob_calls == 9);
    tick(1);
    CHECK(mir[0].last_status == 3 && mir[0].last_status_eid == deck && find(&mir[0], deck)->dead);
    CHECK(mir[1].last_status == 3);
    tick(18);
    CHECK(find(&mir[0], deck));
    tick(3);
    CHECK(!find(&mir[0], deck) && mir[0].last_status == 60);
    // Death outside a hit (hp set to 0 first) also animates; a plain despawn doesn't.
    entity_spawn(4, ENT_CAULKER, fpb(sx + 2.5), SY * FP, fpb(sz + 2.5), 24);
    tick(2);
    int32_t caulk = entities[4].eid;
    entities[4].hp = 0; entity_remove(4);
    tick(1);
    CHECK(mir[0].last_status == 3 && mir[0].last_status_eid == caulk);
    tick(22);
    entity_spawn(4, ENT_BOLTER, fpb(sx + 2.5), SY * FP, fpb(sz + 2.5), 30);
    tick(2);
    caulk = entities[4].eid;
    entity_remove(4);
    tick(1);
    CHECK(!find(&mir[0], caulk) && mir[0].last_status_eid != caulk);
}

static void damage(void) {
    conn_t *p = &s_conn[0];
    place(0, sx + 0.5, SY, sz + 0.5);
    entity_spawn(1, ENT_DECKHAND, fpb(sx + 2.5), SY * FP, fpb(sz + 0.5), 16);
    tick(40);
    CHECK(p->life.health == 20);
    damage_t shove = {1, 4, 0, 64, -256, false};
    CHECK(!combat_damage(0, shove));
    CHECK(p->life.health == 16);
    CHECK(mir[0].last_damage_type == DAMAGE_MOB_ATTACK && mir[0].last_damage_cause == entities[1].eid + 1);
    // Attacker is +x of the victim facing yaw 0 (south): tilt atan2(0, 2) - 0.
    CHECK(fabsf(mir[0].hurt_yaw) < 1);
    CHECK(mir[0].velocity_eid == p->eid && mir[0].velocity[1] == 2000 && mir[0].velocity[2] == -8000);
    CHECK(mir[1].velocity_eid != p->eid);                        // only to the player hit
    // Ordinary i-frames: 16 ticks, not extended by blocked hits.
    tick(10); CHECK(!combat_damage(0, shove)); CHECK(p->life.health == 16);
    tick(5); CHECK(!combat_damage(0, shove)); CHECK(p->life.health == 16);
    tick(1);
    int velocities = mir[0].counts[S_SET_ENTITY_MOTION];
    CHECK(!combat_damage(0, shove)); CHECK(p->life.health == 12);
    CHECK(mir[0].counts[S_SET_ENTITY_MOTION] == velocities);       // knockback gate: 30 ticks
    // Boss hits skip i-frames and don't start them.
    damage_t gale = {-1, 2, 0, 0, 0, true};
    CHECK(!combat_damage(0, gale)); CHECK(p->life.health == 10);
    CHECK(!combat_damage(0, gale)); CHECK(p->life.health == 8);
    CHECK(mir[0].last_damage_type == DAMAGE_GENERIC && mir[0].last_damage_cause == 0);
    tick(30);
    p->life.health = 20;
    // Anchor: no knockback, half while the Wick encounter is active.
    p->inv.s[INV_OFFHAND] = (stack_t){I_ANCHOR, 1};
    velocities = mir[0].counts[S_SET_ENTITY_MOTION];
    CHECK(!combat_damage(0, shove));
    CHECK(mir[0].counts[S_SET_ENTITY_MOTION] == velocities);
    tick(30);
    wick_on = true;
    CHECK(!combat_damage(0, shove));
    CHECK(mir[0].counts[S_SET_ENTITY_MOTION] == velocities + 1 && mir[0].velocity[2] == -4000);
    wick_on = false;
    p->inv.s[INV_OFFHAND] = (stack_t){0};
    // player_velocity is never gated.
    player_velocity(0, 0, 100, 0); player_velocity(0, 0, 100, 0);
    CHECK(mir[0].counts[S_SET_ENTITY_MOTION] == velocities + 3 && mir[0].velocity[1] == 3125);
    player_velocity(0, 0, 1 << 20, 0);
    CHECK(mir[0].velocity[1] == 32767);
    // Armor: full iron (15 points) turns 4 HP into 1.92, carried in fractions.
    p->life.health = 20;
    for (int i = 0; i < 4; ++i) p->inv.s[INV_ARMOR + i] = (stack_t){921 + i, 1};
    int toughness, netherite;
    CHECK(cb_armor(0, &toughness, &netherite) == 15 && !toughness);
    damage_t hit = {1, 4, 0, 0, 0, true};
    for (int i = 0; i < 10; ++i) CHECK(!combat_damage(0, hit));
    CHECK(p->life.health == 1 && s_cb[0].rem == 46);              // 10 * 491/256
    // Wrong cells give nothing; diamond adds toughness, netherite resists knockback.
    p->inv.s[INV_ARMOR] = (stack_t){924, 1};
    CHECK(cb_armor(0, &toughness, &netherite) == 13);
    for (int i = 0; i < 4; ++i) p->inv.s[INV_ARMOR + i] = (stack_t){933 + i, 1};
    CHECK(cb_armor(0, &toughness, &netherite) == 20 && toughness == 12 && netherite == 4);
    p->life.health = 20; s_cb[0].rem = 0;
    tick(31);
    CHECK(!combat_damage(0, shove));
    CHECK(mir[0].velocity[2] == -153 * 125 / 4);                   // 0.6 of the push
    CHECK(p->life.health == 20 && s_cb[0].rem == 237);             // 4 HP absorbed to 237/256
    for (int i = 0; i < 4; ++i) p->inv.s[INV_ARMOR + i] = (stack_t){0};
    // Death by a mob names it; creative and dead players take nothing.
    p->life.health = 3;
    tick(20);
    CHECK(combat_damage(0, shove));
    CHECK(said(&mir[0], "Alpha was slain by a Deckhand"));
    CHECK(p->life.health == 20 && p->awaiting_tp);
    packet(0, C_ACCEPT_TELEPORT, p->tp_id);
    p->gamemode = 1;
    CHECK(!combat_damage(0, gale) && p->life.health == 20);
    p->gamemode = 0;
    CHECK(!combat_damage(7, gale) && !combat_damage(0, (damage_t){-1, 0, 0, 0, 0, true}));
    entity_remove(1);
    tick(2);
}

static void gear(void) {
    tick(2);
    int before = mir[1].equip_count;
    s_conn[0].inv.s[INV_HOTBAR] = (stack_t){I_STONE_SWORD, 1};
    tick(2);
    CHECK(mir[1].equip_count == before + 1 && mir[1].equip_eid == s_conn[0].eid);
    CHECK(mir[0].equip_eid != s_conn[0].eid || mir[0].equip_count == 0);
    tick(4);
    CHECK(mir[1].equip_count == before + 1);
}

// 10 entities, all moving and turning, 4 viewers: wire budget and exact
// client positions, including entities that jump far each update.
static void bandwidth(bool jumps) {
    for (int c = 0; c < 4; ++c) place(c, sx + 0.5 + c, SY, sz + 0.5);
    for (int i = 0; i < ENTITY_CAP; ++i)
        entity_spawn(i, i ? ENT_DECKHAND : ENT_WICK, fpb(sx + 4 + i), SY * FP, fpb(sz + 4), 16);
    tick(40);
    int64_t start[4];
    for (int c = 0; c < 4; ++c) start[c] = mir[c].entity_bytes;
    int64_t ring[4][21] = {{0}};
    int32_t base[ENTITY_CAP];
    for (int i = 0; i < ENTITY_CAP; ++i) base[i] = entities[i].x;
    int64_t worst = 0;
    for (int t = 0; t < 400; ++t) {
        for (int i = 0; i < ENTITY_CAP; ++i) {
            entity_t *e = &entities[i];
            if (jumps) e->x = base[i] + (t >> 1 & 1 ? 18 * FP : 0) + t;
            else e->x += (t / 50 & 1) ? -(i + 1) * 23 : (i + 1) * 23;
            e->y += (t & 3) - 1;
            e->yaw += 7; e->pitch = (uint8_t)t;
            if (t % 17 == i) e->flags ^= EF_AGGRO;
        }
        tick(1);
        for (int c = 0; c < 4; ++c) {
            ring[c][t % 21] = mir[c].entity_bytes;
            if (t >= 20) {
                int64_t sec = mir[c].entity_bytes - ring[c][(t + 1) % 21];
                if (sec > worst) worst = sec;
            }
        }
    }
    tick(60);    // settle: stale viewers catch up
    for (int c = 0; c < 4; ++c)
        for (int i = 0; i < ENTITY_CAP; ++i) {
            ment_t *m = find(&mir[c], entities[i].eid);
            CHECK(m && m->x == (int64_t)entities[i].x * 16 && m->y == (int64_t)entities[i].y * 16 &&
                  m->z == (int64_t)entities[i].z * 16 && m->yaw == entities[i].yaw);
        }
    printf("bandwidth%s: worst 1 s window %lld B, average %lld B/s per player\n", jumps ? " (jumps)" : "",
           (long long)worst, (long long)((mir[0].entity_bytes - start[0]) * 20 / 460));
    CHECK(worst <= 4096);
    CHECK(!mir[0].odd_tick_updates);
    for (int i = 0; i < ENTITY_CAP; ++i) entity_remove(i);
    tick(2);
}

static void bench(void) {
    for (int c = 0; c < 4; ++c) place(c, sx + 0.5 + c, SY, sz + 0.5);
    for (int i = 0; i < ENTITY_CAP; ++i)
        entity_spawn(i, ENT_DECKHAND, fpb(sx + 2 + (i & 1)), SY * FP, fpb(sz + 0.5 + (i % 3 - 1)), 60000);
    tick(4);
    int calls = mob_calls;
    clock_t t0 = clock();
    enum { N = 4000 };
    for (int t = 0; t < N; ++t) {
        for (int i = 0; i < ENTITY_CAP; ++i) { entities[i].x += t & 2 ? 20 : -20; entities[i].yaw += 3; }
        ++s_tick;
        combat_tick();
        for (int c = 0; c < 4; ++c) {
            s_cb[c].hit_ready = s_tick;          // force the full counted-hit path every tick
            s_cb[c].attack_tick = 0;
            attack(c, entities[(t + c) % ENTITY_CAP].eid);
        }
        entity_sync();
    }
    double per = (double)(clock() - t0) / CLOCKS_PER_SEC * 1e6 / N;
    printf("bench: %.1f us per tick on host (10 entities, 4 viewers, 4 melee raycasts/tick, %d hits)\n",
           per, mob_calls - calls);
    CHECK(mob_calls - calls >= N * 36 / 10);   // slot 0 goes to wick_hit
    // Rays through generated terrain cost far more than sky: time melee-length
    // rays at the spawn surface and the 64-cell worst case.
    int gy = g_world.spawn_y;
    volatile int clear = 0;
    t0 = clock();
    for (int t = 0; t < N; ++t)
        for (int k = 0; k < 4; ++k)
            clear += combat_los(fpb(sx + 0.5 + k), fpb(gy + 2.62), fpb(sz + 0.5), fpb(sx + 3.5 + k), fpb(gy + 2.1), fpb(sz + 2.5 - t % 5));
    double melee_rays = (double)(clock() - t0) / CLOCKS_PER_SEC * 1e6 / N;
    t0 = clock();
    for (int t = 0; t < N; ++t)
        clear += combat_los(fpb(sx - 30 + t % 7), fpb(gy + 12.5), fpb(sz + 0.5), fpb(sx + 30), fpb(gy + 12.5), fpb(sz + 3.5));
    double long_ray = (double)(clock() - t0) / CLOCKS_PER_SEC * 1e6 / N;
    printf("bench: 4 surface melee rays %.1f us per tick, one 64-cell surface ray %.1f us (%d clear)\n",
           melee_rays, long_ray, clear);
    for (int i = 0; i < ENTITY_CAP; ++i) entity_remove(i);
    tick(2);
}

int main(void) {
    server_init();
    sx = g_world.spawn_x; sz = g_world.spawn_z;
    registry_ids();
    los();
    join(0, "Alpha");
    join(1, "Bravo");
    sync();
    melee();
    damage();
    gear();
    join(2, "Charlie");
    join(3, "Delta");
    bandwidth(false);
    bandwidth(true);
    bench();
    // Leaving clears that viewer; rejoining in the same slot starts fresh.
    entity_spawn(1, ENT_DECKHAND, fpb(sx + 2.5), SY * FP, fpb(sz + 0.5), 16);
    tick(2);
    CHECK(s_cb_sent[1].viewers & 8);
    server_on_close(3);
    CHECK(!(s_cb_sent[1].viewers & 8) && !s_cb[3].eid);
    memset(&mir[3], 0, sizeof mir[3]);
    join(3, "Delta");
    place(3, sx + 0.5, SY, sz + 0.5);
    tick(2);
    CHECK(find(&mir[3], entities[1].eid) && s_cb[3].eid == s_conn[3].eid);
    printf("combat tests passed\n");
    return 0;
}
