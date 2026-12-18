// Story stream tests: outcrops on every seed, seeps, strikes, the Log, the
// Seven Strokes, every sanctuary, firerooms and all three solo trials, the
// Long One, First Watch and an end-to-end playthrough. Includes the server
// core so the static story hooks and RAM state are reachable.
#include <stdlib.h>
#include <time.h>
#include "../src/server.c"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); exit(1); } } while (0)

static uint32_t ms = 100, us;
static int saves, save_ok = 1, events[64], sounds, particles;
static char said[16384];
static int said_len;
uint32_t net_millis(void) { return ms; }
uint32_t net_micros(void) { return us += 1000; }
void log_printf(const char *fmt, ...) {}
void net_flush(int c) {}
void net_close(int c) {}
bool persist_load(uint32_t *seed, uint8_t *phase) { return false; }
uint32_t net_random32(void) { return WORLD_SEED; }
bool persist_save(void) { ++saves; return save_ok; }
void persist_poll(uint32_t now) {}
void persist_mark_dirty(void) {}
void persist_request(void) { persist_mark_dirty(); }
bool persist_prepare(void) { return false; }
bool persist_read_only(void) { return false; }

// Record chat text, game events, sounds and particles sent to connection 0.
bool net_send(int c, const void *data, int len) {
    if (c || s_conn[c].state != ST_PLAY) return true;
    rbuf_t r;
    rb_init(&r, data, len);
    int n = rb_varint(&r);
    if (r.err || n != len - r.pos || rb_varint(&r)) return true;
    int id = rb_varint(&r);
    if (id == S_SYSTEM_CHAT && said_len + len < (int)sizeof said) {
        memcpy(said + said_len, (const char *)data + r.pos, len - r.pos);
        said_len += len - r.pos;
        said[said_len++] = '\n';
    } else if (id == S_GAME_EVENT) {
        ++events[rb_u8(&r) & 63];
    } else if (id == 0x6E) ++sounds;
    else if (id == 0x29) ++particles;
    return true;
}
static bool heard(const char *text) {
    int n = (int)strlen(text);
    for (int i = 0; i + n <= said_len; ++i) if (!memcmp(said + i, text, n)) return true;
    return false;
}
static void forget(void) { said_len = 0; }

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
    wb_varint(&w, MC_PROTOCOL_VERSION);
    wb_string(&w, "localhost");
    wb_u16(&w, 25565);
    wb_varint(&w, 2);
    deliver();
    begin(c, 0);
    wb_string(&w, name);
    wb_i64(&w, 0);
    wb_i64(&w, c);
    deliver();
    packet(c, 3, -1);
    packet(c, C_CFG_KNOWN_PACKS, 0);
    packet(c, C_CFG_FINISH_ACK, -1);
    CHECK(s_conn[c].in_world);
    s_conn[c].awaiting_tp = false;
}
static void place(int c, double x, double y, double z) {
    s_conn[c].x = x; s_conn[c].y = y; s_conn[c].z = z;
    s_conn[c].life.health = 20;
}
static void ticks(int n) { while (n-- > 0) { ms += 50; story_tick(); ++s_tick; } }
static void use_on(int c, int item, int x, int y, int z) {
    inventory_hand(&s_conn[c].inv, false)->item = (uint16_t)item;
    inventory_hand(&s_conn[c].inv, false)->count = 1;
    story_tick();
    ++s_tick;
    CHECK(game_use(c, 0, x, y, z));
}
static int count(int c, int item) { return st_count(&s_conn[c].inv, item); }
static void clear_inventory(int c) {
    for (int i = INV_GRID; i <= INV_CURSOR; ++i) s_conn[c].inv.s[i] = (stack_t){0};
}

// Strike via the real dig-start packet path.
static void strike(int c, int x, int y, int z) {
    place(c, x + 0.5, y + 1, z + 2.5);
    begin(c, C_PLAYER_ACTION);
    wb_varint(&w, 0);
    wb_position(&w, x, y, z);
    wb_u8(&w, 1);
    wb_varint(&w, 1);
    deliver();
}

static int island_of(int biome) {
    for (int i = 0; i < g_world.island_count; ++i) if (g_world.islands[i].biome == biome) return i;
    return -1;
}
static int top_at(int x, int z) {
    for (int y = 250; y > 0; --y) if (world_get_block(x, y, z) != B_AIR) return y;
    return -1;
}

// ---------------- outcrops ----------------
static int crop_y(int x, int z, int biome) {
    int y = world_surface_y(x, z);
    return world_get_block(x, y, z) == OUTCROP_BLOCK(biome) ? y : -2;
}
static void check_outcrops(void) {
    bool seen[MC_BIOME_COUNT] = {0};
    for (int i = 1; i < g_world.island_count; ++i) {
        const island_t *a = &g_world.islands[i];
        if (!(OUTCROP_BIOMES >> a->biome & 1)) { CHECK(!a->crop_x && !a->crop_z); continue; }
        seen[a->biome] = true;
        int d = a->crop_x * a->crop_x + a->crop_z * a->crop_z;
        CHECK(d >= 25 && d <= 15 * 15);
        int x = a->x + a->crop_x, z = a->z + a->crop_z, y = crop_y(x, z, a->biome);
        for (int n = 0; n < 3; ++n) {
            int cx = x + (n == 1), cz = z + (n == 2);
            CHECK(crop_y(cx, cz, a->biome) == y);  // level, with headroom
            CHECK(world_get_block(cx, y, cz) == OUTCROP_BLOCK(a->biome));
            CHECK(world_get_block(cx, y + 1, cz) == B_AIR && world_get_block(cx, y + 2, cz) == B_AIR);
        }
    }
    for (int b = 0; b < MC_BIOME_COUNT; ++b) CHECK(seen[b] == !!(OUTCROP_BIOMES >> b & 1));
}

static void outcrops(int seeds) {
    clock_t t0 = clock();
    for (int s = 0; s < seeds; ++s) {
        world_init(0x1234567u + (uint32_t)s * 2654435761u);
        check_outcrops();
    }
    double per = (double)(clock() - t0) / CLOCKS_PER_SEC / seeds;
    for (int s = 0; s < 16; ++s) {
        world_init_fallback(77u + s);
        check_outcrops();
    }
    // Outcrops are terrain: mined, they restore to the signature on undo.
    world_init(WORLD_SEED);
    int i = island_of(BIOME_EMBER_ISLE);
    const island_t *a = &g_world.islands[i];
    int x = a->x + a->crop_x, z = a->z + a->crop_z, y = top_at(x, z);
    CHECK(!story_protected(x, y, z));
    CHECK(world_set_block(x, y, z, B_AIR) && world_get_block(x, y, z) == B_AIR);
    CHECK(world_set_block(x, y, z, B_MAGMA_BLOCK) && edits_get(x, y, z) < 0);
    printf("outcrops ok: %d seeds + fallback, %.0f us per world\n", seeds, per * 1e6);
}

// ---------------- seeps, drops, the Log ----------------
static void seeps_and_log(void) {
    const island_t *h = &g_world.islands[0];
    int y = h->top + ISLAND_LANDING_RISE;
    CHECK(world_get_block(h->x - 1, y, h->z + 2) == B_RAW_IRON_BLOCK);
    CHECK(world_get_block(h->x, y, h->z + 2) == B_RAW_COPPER_BLOCK);
    CHECK(world_get_block(h->x + 1, y, h->z + 2) == B_COAL_BLOCK);
    CHECK(story_protected(h->x, y, h->z + 2) && !set_block(0, h->x, y, h->z + 2, B_AIR));
    CHECK(count(0, I_LOG) == 1 && s_conn[0].inv.s[INV_HOTBAR + 8].item == I_LOG); // late slot
    CHECK(!s_conn[0].inv.s[INV_HOTBAR].count);
    CHECK(events[1] && events[7]);               // the haze: rain, no stars
    clear_inventory(0);
    place(0, h->x + 0.5, y + 1, h->z + 0.5);
    for (int k = 0; k < 40; ++k) { use_on(0, I_STICK, h->x - 1, y, h->z + 2); ticks(4); }
    CHECK(count(0, I_RAW_IRON) == 8);            // one per 0.5 s until eight
    use_on(0, I_STICK, h->x + 1, y, h->z + 2);
    CHECK(count(0, I_COAL) == 1);
    use_on(0, I_STICK, h->x + 1, y, h->z + 2);   // too soon
    CHECK(count(0, I_COAL) == 1);
    CHECK(count(0, I_STICK) == 1);               // the held item is untouched

    // Signature drops for every island type, and their uses.
    for (int b = 0; b < MC_BIOME_COUNT; ++b) CHECK(story_drop(ISLAND_SIGNATURE[b], 1) == ST_SIG_ITEM[b]);
    CHECK(story_drop(ISLAND_SIGNATURE[BIOME_WORLD_TREE], 0) == 206 && story_drop(B_BLUE_ICE, 0) == 650);
    CHECK(story_drop(B_LODESTONE, 0) == 0);       // tool tiers still apply
    CHECK(story_drop(B_CAVE_VINES, 0) == 1301);   // glow berries from every Lush tip
    for (int b = 0; b < MC_BIOME_COUNT; ++b) {    // every signature item has a use
        clear_inventory(0);
        s_conn[0].life.health = 10;
        forget();
        use_on(0, ST_SIG_ITEM[b], 0, -1, 0);
        CHECK(ST_SIG_HEAL[b] ? s_conn[0].life.health == 10 + ST_SIG_HEAL[b] && !count(0, ST_SIG_ITEM[b])
                             : heard("maybe.") && count(0, ST_SIG_ITEM[b]) == 1);
    }
    s_conn[0].life.health = 20;
    CHECK(story_drop(B_AMETHYST, 7) == 866 && story_drop(B_STONE, 35) == 35);
    clear_inventory(0);
    s_conn[0].inv.s[INV_HOTBAR].item = 193;       // sponge: heals 6
    s_conn[0].inv.s[INV_HOTBAR].count = 2;
    s_conn[0].life.health = 10;
    story_tick(); ++s_tick;
    CHECK(game_use(0, 0, 0, -1, 0));
    CHECK(s_conn[0].life.health == 16 && s_conn[0].inv.s[INV_HOTBAR].count == 1);
    CHECK(game_use(0, 0, 0, -1, 0) && s_conn[0].inv.s[INV_HOTBAR].count == 1); // once per tick
    forget();
    use_on(0, 1310, 0, -1, 0);                    // lodestone points the way
    CHECK(heard("maybe."));
    CHECK(count(0, 1310) == 1);

    // The Log: one page per use, sneak-use reissues earned tools.
    clear_inventory(0);
    forget();
    use_on(0, I_LOG, 0, -1, 0);
    CHECK(heard("A hook: two iron"));
    watch->gear = G_PICK | G_HOOK | G_SWORD | G_BLADE;
    s_conn[0].sneaking = true;
    clear_inventory(0);
    use_on(0, I_LOG, 0, -1, 0);
    CHECK(count(0, I_IRON_PICKAXE) == 1 && count(0, I_HOOK) == 1 && count(0, I_BLADE) == 1);
    CHECK(!count(0, I_IRON_SWORD) && count(0, I_WHITE_WOOL) == 32);
    s_conn[0].inv.s[INV_HOTBAR].item = I_LOG;
    ticks(1);
    use_on(0, I_LOG, 0, -1, 0);                   // nothing duplicated
    CHECK(count(0, I_IRON_PICKAXE) == 1 && count(0, I_WHITE_WOOL) == 32 && count(0, I_BLADE) == 1);
    s_conn[0].sneaking = false;
    watch->gear = 0;
    clear_inventory(0);
    s_conn[0].inv.s[INV_HOTBAR] = (stack_t){I_LOG, 1};
}

// ---------------- strikes ----------------
static void strikes(void) {
    int voices[4] = {BIOME_CLOUD_SEA, BIOME_EMBER_ISLE, BIOME_SKY_RUINS, BIOME_WORLD_TREE};
    // A placed signature block counts for nothing.
    const island_t *h = &g_world.islands[0];
    int hy = top_at(h->x + 4, h->z + 4);
    CHECK(world_set_block(h->x + 4, hy + 1, h->z + 4, B_MAGMA_BLOCK));
    strike(0, h->x + 4, hy + 1, h->z + 4);
    CHECK(!watch->voices);
    for (int k = 0; k < 3; ++k) {
        const island_t *a = &g_world.islands[island_of(voices[k])];
        int x = a->x + a->crop_x, z = a->z + a->crop_z;
        forget();
        strike(0, x, top_at(x, z), z);
        CHECK(watch->voices == (1 << (k + 1)) - 1);
        CHECK(heard("Test_0 found the Voice of"));
        strike(0, x + 1, top_at(x, z), z);     // once only
        CHECK(watch->voices == (1 << (k + 1)) - 1);
    }
    CHECK(st_need() == 0x30);
    const island_t *b = &g_world.islands[island_of(BIOME_BADLANDS)];
    strike(0, b->x + b->crop_x, top_at(b->x + b->crop_x, b->z + b->crop_z), b->z + b->crop_z);
    CHECK(watch->metal == 1 && !st_need());
}

// ---------------- the Seven Strokes ----------------
static void ring_all(int c, int n) {
    for (int k = 0; k < n; ++k) {
        use_on(c, I_LOG, st_bell.x, st_bell.y, st_bell.z);
        ticks(20);
    }
}

static void ritual(int sanctuary) {
    const island_t *a = &g_world.islands[sanctuary];
    int x = a->x + 3, z = a->z, y = top_at(x, z);
    // Towers aren't natural ground.
    for (int k = 1; k <= 4; ++k) CHECK(world_set_block(x, y + k, z, B_COBBLESTONE));
    place(0, x + 0.5, y + 6, z + 1.5);
    forget();
    use_on(0, I_BELL, x, y + 4, z);
    CHECK(!st_bell.on && heard("natural ground"));
    for (int k = 4; k >= 1; --k) CHECK(world_set_block(x, y + k, z, B_AIR));
    place(0, x + 0.5, y + 1, z + 1.5);
    use_on(0, I_BELL, x, y, z);
    CHECK(st_bell.on && st_bell.island == sanctuary && world_get_block(x, y + 1, z) == B_BELL);
    CHECK(story_protected(x, y + 1, z));
    // A second player far away blocks the count until they come or the ringer sneaks 20 s.
    join(1, "Friend");
    place(1, x + 30.5, y + 1, z + 0.5);
    forget();
    ring_all(0, 1);
    CHECK(!st_bell.strokes && heard("within 8 blocks"));
    s_conn[0].sneaking = true;
    ticks(400);
    ring_all(0, 1);
    CHECK(st_bell.strokes == 1);
    s_conn[0].sneaking = false;
    place(1, x + 2.5, y + 1, z + 0.5);
    ring_all(1, 1);                               // anyone may carry on the count
    CHECK(st_bell.strokes == 2);
    server_on_close(1);
    // Everyone walking off resets it for free.
    place(0, x + 40.5, y + 1, z + 0.5);
    ticks(300);
    CHECK(!st_bell.on && !watch->ritual);
    place(0, x + 0.5, y + 1, z + 1.5);
    use_on(0, I_BELL, x, y, z);
    // A failed save changes nothing.
    save_ok = 0;
    ring_all(0, 7);
    ticks(60);
    CHECK(!watch->ritual && !g_world.phase[(sanctuary + 1) % g_world.island_count] && !st_bell.on);
    save_ok = 1;
    use_on(0, I_BELL, x, y, z);
    int before = saves;
    ring_all(0, 7);
    CHECK(st_bell.strokes == 7 && !watch->ritual);
    ticks(60);
    CHECK(watch->ritual && watch->sanctuary == sanctuary && saves == before + 1);
    for (int i = 0; i < g_world.island_count; ++i) CHECK(g_world.phase[i] == (i != sanctuary));
    CHECK(g_world.spawn_x == a->x && g_world.spawn_z == a->z);
    CHECK(st_abs((int)s_conn[0].x - a->x) <= 1 && st_abs((int)s_conn[0].z - a->z) <= 1);
    // The sanctuary keeps a seep.
    CHECK(world_get_block(a->x, a->top + ISLAND_LANDING_RISE, a->z + 2) == B_RAW_COPPER_BLOCK);
    ticks(40 * 14);
    CHECK(!st_firing && particles);
}

// Three distinct non-sanctuary islands with in-range rooms, for every sanctuary.
static void every_sanctuary(int seeds) {
    for (int s = 0; s < seeds; ++s) {
        if (s & 1) world_init(0xC0FFEEu + s * 977u); else world_init_fallback(5u + s);
        for (int sanct = 0; sanct < g_world.island_count; ++sanct) {
            memset(watch, 0, sizeof *watch);
            watch->sanctuary = (uint8_t)sanct;
            watch->ritual = 1;
            st_pick_rooms();
            st_setup();
            for (int k = 0; k < 3; ++k) {
                CHECK(st_rooms[k].exit >= 8 && st_rooms[k].exit <= 40);
                CHECK(st_rooms[k].island != sanct);
                for (int j = 0; j < k; ++j) CHECK(st_rooms[j].island != st_rooms[k].island);
            }
        }
    }
    memset(watch, 0, sizeof *watch);
    memset(g_world.phase, 0, sizeof g_world.phase);
    printf("every sanctuary ok over %d layouts\n", seeds);
}

// ---------------- firerooms and trials ----------------
static void room_point(int k, int u, int v, int h, int *x, int *y, int *z) {
    st_world(&st_rooms[k], u, v, x, z);
    *y = st_rooms[k].y + h;
}
static void stand(int c, int k, int u, int v) {
    int x, y, z;
    room_point(k, u, v, 0, &x, &y, &z);
    place(c, x + 0.5, y, z + 0.5);
}

static void rooms(void) {
    int x, y, z;
    for (int k = 0; k < 3; ++k) {
        room_point(k, -5, 0, 0, &x, &y, &z);
        int b = world_get_block(x, y, z);
        CHECK(b >= 19483 && b <= 19490 && (b & 1) == 0);          // unlit blast furnace
        room_point(k, 0, 0, 2, &x, &y, &z);
        CHECK(world_set_block(x, y, z, B_COBBLESTONE));             // an old edit in the room...
        CHECK(world_get_block(x, y, z) == B_AIR);                   // ...is masked until morning
        CHECK(story_protected(x, y, z) && !set_block(0, x, y, z, B_STONE));
        room_point(k, 3, 3, -1, &x, &y, &z);
        CHECK(world_get_block(x, y, z) == ST_SHELL && story_protected(x, y, z));
        room_point(k, 0, 0, 7, &x, &y, &z);                         // the hatch is open ground
        CHECK(!story_protected(x, y, z) && !story_protected(x, y - 1, z));
        CHECK(set_block(0, x, y - 1, z, B_AIR) && world_get_block(x, y - 1, z) == B_AIR);
        room_point(k, st_rooms[k].exit + 2, 0, -1, &x, &y, &z);     // gangway
        CHECK(world_get_block(x, y, z) == ST_PLANKS);
        room_point(k, st_rooms[k].exit - 1, 0, 1, &x, &y, &z);      // open tunnel
        CHECK(world_get_block(x, y, z) == B_AIR);
        // The chunk sent to clients agrees with the block query.
        chunkgen_t *g = malloc(sizeof *g);
        uint16_t *sec = malloc(4096 * sizeof *sec);
        room_point(k, -5, 0, 0, &x, &y, &z);
        chunkgen_prepare(g, x >> 4, z >> 4);
        CHECK(chunkgen_section_maybe_nonempty(g, y >> 4));
        chunkgen_fill_section(g, y >> 4, sec);
        CHECK(sec[((y & 15) * 16 + (z & 15)) * 16 + (x & 15)] == world_get_block(x, y, z));
        free(g); free(sec);
    }
    printf("rooms ok\n");
}

static void enter(int c, int k) {
    stand(c, k, 0, 0);
    int x, y, z;
    room_point(k, -5, 0, 0, &x, &y, &z);
    use_on(c, I_LOG, x, y, z);
}

// Solo Steam: an honest player steps off each line after the tell.
static void steam(int k) {
    clear_inventory(0);
    s_conn[0].inv.s[INV_HOTBAR + 3] = (stack_t){I_STONE_SWORD, 1};
    s_conn[0].inv.s[INV_HOTBAR + 5] = (stack_t){I_IRON_SWORD, 1};
    enter(0, k);
    CHECK(st_t.room == k && st_t.kind == 0);
    for (int n = 0; n < 1600 && st_t.room >= 0; ++n) {
        if (st_t.cycle == 35) {                     // dodge: a cell on neither line
            int line[2] = {99, 99};                  // u line, v line
            for (int j = 0; j < 2; ++j) if (st_t.g[j] != ST_NO_LINE) line[st_t.g[2] ^ j] = st_t.g[j];
            stand(0, k, line[0] == 99 ? 0 : line[0] >= 0 ? line[0] - 2 : line[0] + 2,
                  line[1] == 99 ? 0 : line[1] >= 0 ? line[1] - 2 : line[1] + 2);
        }
        ticks(1);
    }
    CHECK(st_lit(k) && st_t.room < 0 && s_conn[0].life.health == 20);
    CHECK(s_conn[0].inv.s[INV_HOTBAR + 5].item == I_BLADE);     // best sword, in place
    CHECK(s_conn[0].inv.s[INV_HOTBAR + 3].item == I_STONE_SWORD);
    CHECK(watch->gear & G_BLADE);
    int x, y, z;
    room_point(k, -5, 0, 0, &x, &y, &z);
    CHECK(world_get_block(x, y, z) & 1);                         // lit
}

static void pressure(int k) {
    enter(0, k);
    CHECK(st_t.room == k && st_t.kind == 1);
    int x, y, z;
    // Hitting the ceiling without a lift does nothing.
    room_point(k, 2, 2, 6, &x, &y, &z);
    stand(0, k, 4, 4);
    story_strike(0, x, y, z);
    CHECK(!st_t.count);
    // Ride two white rings without striking: the solo lever lights.
    for (int lifts = 0; lifts < 2; ) {
        if (st_t.cycle == 25) stand(0, k, st_t.g[0], st_t.g[1]);
        if (st_t.cycle == 31) { ++lifts; stand(0, k, 4, -4); }
        ticks(1);
        s_conn[0].life.health = 20;
        st_hits[0] = 0;
    }
    CHECK(st_t.misses >= 2 && world_get_block(st_rooms[k].x, st_rooms[k].y, st_rooms[k].z) == ST_LEVER);
    // Strike while lifted: a valve.
    while (st_t.cycle != 25) ticks(1);
    stand(0, k, st_t.g[0], st_t.g[1]);
    ticks(6);
    CHECK(st_lifted[0] > s_tick);
    story_strike(0, x, y, z);
    CHECK(st_t.count == 1 && !st_t.misses);
    // The lever (once lit again) and more valves finish it.
    while (st_t.count < 5 && st_t.room >= 0) {
        if (st_t.cycle == 25) stand(0, k, st_t.g[0], st_t.g[1]);
        if (st_t.cycle == 31) {
            if (st_lifted[0] > s_tick) story_strike(0, x, y, z);
            stand(0, k, 4, -4);
        }
        ticks(1);
        s_conn[0].life.health = 20;
        st_hits[0] = 0;
    }
    CHECK(st_lit(k) && watch->long_one && story_peace());
    ticks(ST_LONG_ONE);
    CHECK(!story_peace());
}

static void draw(int k) {
    s_conn[0].swung_at = 0;
    enter(0, k);
    CHECK(st_t.room == k && st_t.kind == 2 && story_trial(0));
    int x, y, z;
    room_point(k, -5, 0, 0, &x, &y, &z);
    stand(0, k, -3, 0);
    // A swing early in the breath forfeits the parry.
    while (st_t.cycle != 80) ticks(1);
    s_conn[0].swung_at = s_tick;
    while (st_t.cycle != 110) ticks(1);
    story_strike(0, x, y, z);
    CHECK(!st_t.count);
    s_conn[0].life.health = 20;
    st_hits[0] = 0;
    // Too early in the cast is not a parry either.
    while (st_t.cycle != 100) ticks(1);
    story_strike(0, x, y, z);
    CHECK(!st_t.count);
    // A clean strike in the last 16 ticks cancels the burst.
    while (st_t.cycle != 108) ticks(1);
    int hp = s_conn[0].life.health;
    story_strike(0, x, y, z);
    CHECK(st_t.count == 1);
    while (st_t.cycle != 5) ticks(1);
    CHECK(s_conn[0].life.health == hp);
    // After six breaths the window widens to 30 ticks.
    while (st_t.n < 6) { ticks(1); s_conn[0].life.health = 20; st_hits[0] = 0; }
    while (st_t.cycle != 95) ticks(1);
    story_strike(0, x, y, z);
    CHECK(st_lit(k) && st_t.room < 0 && watch->boilers == 7);
}

static void exploits(int k) {
    // A trial can't be started or run from outside, and empties out.
    int x, y, z;
    room_point(k, -5, 0, 0, &x, &y, &z);
    place(0, x + 0.5, y + 8, z + 0.5);
    use_on(0, I_LOG, x, y, z);
    CHECK(st_t.room < 0);
    enter(0, k);
    CHECK(st_t.room == k);
    stand(0, k, st_rooms[k].exit + 2, 0);           // out on the gangway
    int clock = st_t.clock;
    ticks(59);
    CHECK(st_t.clock == clock && st_t.room == k && !story_trial(0));
    ticks(1);
    CHECK(st_t.room < 0);
    // Three burns on one player fail the trial.
    enter(0, k);
    for (int n = 0; n < 3; ++n) st_hazard(0);
    CHECK(st_t.room < 0 && !st_lit(k));
    s_conn[0].life.health = 20;
}

// ---------------- First Watch ----------------
static void first_watch(bool early) {
    clear_inventory(0);
    watch->asleep = 1;
    if (!early) story_finish();                    // else: a power cut, replayed from the save
    memset(events, 0, sizeof events);
    forget();
    ticks(2);
    CHECK(heard("hold your breath"));
    if (early) {
        for (int n = 0; n < 3; ++n) { s_conn[0].sneaking = true; ticks(20); s_conn[0].sneaking = false; ticks(2); }
    } else {
        s_conn[0].sneaking = true;
        ticks(ST_FIRST_WATCH);
        CHECK(heard("you can let go") && !watch->ended);
        s_conn[0].sneaking = false;
        ticks(1);
    }
    CHECK(watch->ended && events[2] && count(0, I_FEATHER) == 1);
    for (int i = 0; i < g_world.island_count; ++i) CHECK(!g_world.phase[i]);
    CHECK(entities[0].kind == ENT_ALLAY);
    CHECK(!st_rooms[0].exit && !st_rooms[1].exit && !st_rooms[2].exit);
}

static void reset_world(void) {
    memset(watch, 0, sizeof *watch);
    world_init(WORLD_SEED);
    edits_clear();
    story_init();
}

int main(int argc, char **argv) {
    int seeds = argc > 1 ? atoi(argv[1]) : 3000;
    outcrops(seeds);
    every_sanctuary(seeds / 10 + 8);
    server_init();
    join(0, "Test_0");
    seeps_and_log();
    printf("seeps, drops and Log ok\n");

    // End to end on the default seed: strikes, ritual, rooms, three trials, First Watch.
    strikes();
    int sanct = island_of(BIOME_CHERRY_GROVE) >= 0 ? island_of(BIOME_CHERRY_GROVE) : island_of(BIOME_SKY_MEADOW);
    if (sanct < 0) sanct = island_of(BIOME_LUSH_CAVES);
    ritual(sanct);
    printf("ritual ok\n");
    rooms();
    exploits(0);
    steam(0);
    CHECK(st_bits(watch->boilers) == 1);
    pressure(1);
    draw(2);
    printf("trials ok\n");
    first_watch(false);
    printf("first watch ok\n");

    // Every island type as sanctuary works, including home and a room island.
    reset_world();
    watch->voices = 7; watch->metal = 2;
    ritual(0);
    CHECK(watch->ritual && watch->sanctuary == 0);
    reset_world();
    watch->voices = 15; watch->metal = 3;
    ritual(island_of(BIOME_EMBER_ISLE));
    for (int k = 0; k < 3; ++k) CHECK(g_world.islands[st_rooms[k].island].biome != BIOME_EMBER_ISLE);
    // A power cut after the Catch replays First Watch; early releases still end it.
    watch->boilers = 7;
    story_init();
    first_watch(true);
    // Strikes after the ritual or after morning do nothing new.
    reset_world();
    watch->ritual = 1;
    const island_t *a = &g_world.islands[island_of(BIOME_CLOUD_SEA)];
    strike(0, a->x + a->crop_x, top_at(a->x + a->crop_x, a->z + a->crop_z), a->z + a->crop_z);
    CHECK(!watch->voices);
    printf("story ok\n");
    return 0;
}
