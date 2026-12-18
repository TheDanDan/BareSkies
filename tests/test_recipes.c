// Recipe and furnace tests. Includes both translation units to reach the
// recipe table and the server internals without firmware test hooks.
#include <stdlib.h>
#include "../src/inventory.c"
#include "../src/server.c"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); exit(1); } } while (0)

// ---------------- transport and persistence stubs ----------------
static uint32_t ms = 100, us;
static int dirty, contents, data_packets;
static uint16_t window_data[4];
uint32_t net_millis(void) { return ms; }
uint32_t net_micros(void) { return us += 10; }
uint32_t net_random32(void) { return WORLD_SEED; }
void log_printf(const char *fmt, ...) {}
void net_flush(int c) {}
void net_close(int c) {}
bool persist_load(uint32_t *seed, uint8_t *phase) { (void)seed; (void)phase; return false; }
bool persist_save(void) { return true; }
void persist_poll(uint32_t now) {}
void persist_mark_dirty(void) { ++dirty; }
void persist_request(void) { persist_mark_dirty(); }
bool persist_prepare(void) { return false; }
bool persist_read_only(void) { return false; }

bool net_send(int c, const void *data, int len) {
    if (s_conn[c].state != ST_PLAY) return true;
    rbuf_t r;
    rb_init(&r, data, len);
    int n = rb_varint(&r);
    if (r.err || n != len - r.pos || rb_varint(&r)) return true;
    int id = rb_varint(&r);
    if (id == S_CONTAINER_CONTENT) ++contents;
    if (id == SM_S_CONTAINER_DATA) {
        CHECK(rb_varint(&r) == WIN_FURNACE);
        int property = (int16_t)rb_u16(&r), value = (int16_t)rb_u16(&r);
        CHECK(property >= 0 && property < 4 && value >= 0 && !r.err && r.pos == r.len);
        window_data[property] = (uint16_t)value;
        ++data_packets;
    }
    return true;
}

// ---------------- crafting ----------------
#define H(i) inv.s[INV_HOTBAR + (i)]
#define RES inv.s[INV_RESULT]
#define CUR inv.s[INV_CURSOR]

static stack_t st(int item, int count) { return (stack_t){item, count}; }
static bool is(stack_t s, int item, int count) {
    return count ? s.item == item && s.count == count : !s.item && !s.count;
}

// Items listed row by row in a width x width grid.
static stack_t craft(int width, const int *items, int n) {
    stack_t grid[9] = {0};
    for (int i = 0; i < n; ++i) if (items[i]) grid[i] = st(items[i], 1);
    return craft_match(grid, width);
}
#define CRAFT(width, ...) craft(width, (const int[]){__VA_ARGS__}, sizeof (const int[]){__VA_ARGS__} / sizeof (int))
#define MAKES(width, item, count, ...) CHECK(is(CRAFT(width, __VA_ARGS__), item, count))
#define NOTHING(width, ...) CHECK(!CRAFT(width, __VA_ARGS__).count)

// An item accepted by a recipe cell.
static int example(uint16_t want) {
    return want == UINT16_MAX ? I_OAK_PLANKS : want == UINT16_MAX - 1 ? I_APPLE :
           want == UINT16_MAX - 2 ? I_GLOWSTONE : want;
}

// No recipe is shadowed by an earlier one, at any offset or shapeless rotation.
static void every_recipe(void) {
    g_game.story.metal = g_game.story.ritual = 1;
    int count = (int)(sizeof recipes / sizeof *recipes);
    for (int k = 0; k < count; ++k) {
        const recipe_t *r = &recipes[k];
        CHECK(r->count && r->count <= stack_limit(r->result));
        int n = 0;
        while (!r->width && n < 9 && r->cells[n]) ++n;
        for (int width = 2; width <= 3; ++width) {
            if (r->width > width || r->height > width || n > width * width) continue;
            int shifts = r->width ? (width - r->width + 1) * (width - r->height + 1) : width * width;
            for (int shift = 0; shift < shifts; ++shift) {
                stack_t grid[9] = {0};
                for (int i = 0; i < (r->width ? r->width * r->height : n); ++i) {
                    int at = r->width
                        ? (shift / (width - r->width + 1) + i / r->width) * width +
                          shift % (width - r->width + 1) + i % r->width
                        : (i + shift) % (width * width);
                    if (r->cells[i]) grid[at] = st(example(r->cells[i]), 1);
                }
                CHECK(is(craft_match(grid, width), r->result, r->count));
            }
        }
    }
    g_game.story.metal = g_game.story.ritual = 0;
    printf("%d recipes, %u table bytes\n", count, (unsigned)sizeof recipes);
}

// Section 5 of A_final, in order.
static void story_recipes(void) {
    const int fe = I_IRON_INGOT, cu = I_COPPER_INGOT, st_ = I_STICK, gl = I_GLOWSTONE, dust = 1011;
    g_game.story.metal = g_game.story.ritual = 0;
    MAKES(2, I_IRON_PICKAXE, 1, fe, fe, fe, I_STONE_PICKAXE);
    MAKES(2, I_IRON_SWORD, 1, I_STONE_SWORD, fe, 0, fe);
    MAKES(2, I_HOOK, 1, fe, cu, st_, fe);
    MAKES(2, I_LONG_HOOK, 1, I_HOOK, I_DIAMOND);
    NOTHING(2, I_HOOK, gl, gl);
    NOTHING(2, I_HOOK, dust, dust);
    MAKES(2, I_GUST, 1, cu, I_PEARLESCENT_FROGLIGHT, cu, cu);
    NOTHING(2, gl, cu, cu, cu);
    MAKES(2, I_ANCHOR, 1, fe, fe, I_LODESTONE, fe);
    NOTHING(2, gl, fe, fe, fe);
    NOTHING(2, cu, cu, cu, fe); // the bell needs struck metal
    MAKES(2, I_SOUP, 4, I_APPLE, I_GLOW_BERRIES);
    MAKES(3, I_SOUP, 4, 0, 0, I_APPLE, 0, 0, 0, 0, I_APPLE);
    MAKES(2, I_SOUP, 4, I_RED_MUSHROOM, I_BROWN_MUSHROOM);
    MAKES(2, I_SOUP, 4, I_CRIMSON_FUNGUS, I_WARPED_FUNGUS);
    MAKES(2, I_CRIMSON_PLANKS, 4, I_CRIMSON_STEM);
    MAKES(2, I_WARPED_PLANKS, 4, I_WARPED_STEM);
    MAKES(2, I_STICK, 4, I_CRIMSON_PLANKS, 0, I_WARPED_PLANKS);
    NOTHING(2, I_APPLE);
    NOTHING(2, I_APPLE, I_APPLE, I_APPLE);
    NOTHING(2, I_APPLE, I_STICK);
    NOTHING(2, fe, fe, fe);
    NOTHING(3, fe, fe, fe, I_STONE_PICKAXE, fe);
    NOTHING(2, I_HOOK, I_DIAMOND, I_DIAMOND);

    g_game.story.metal = 2;
    MAKES(2, I_BELL, 1, cu, cu, fe, cu);
    MAKES(3, I_BELL, 1, cu, 0, cu, 0, fe, 0, 0, 0, cu);
    NOTHING(2, cu, cu, cu);
    g_game.story.ritual = 1;
    for (int g = 0; g < 2; ++g) {
        int x = g ? dust : gl;
        MAKES(2, I_LONG_HOOK, 1, x, I_HOOK, x);
        MAKES(2, I_GUST, 1, x, cu, cu, cu);
        MAKES(2, I_ANCHOR, 1, x, fe, fe, fe);
    }
    MAKES(2, I_LONG_HOOK, 1, I_HOOK, gl, dust);
    g_game.story.metal = g_game.story.ritual = 0;

    // Vanilla shapes for iron and diamond, and the hoe and axe mirrored.
    MAKES(3, I_IRON_PICKAXE, 1, fe, fe, fe, 0, st_, 0, 0, st_);
    MAKES(3, I_DIAMOND_SWORD, 1, 0, I_DIAMOND, 0, 0, I_DIAMOND, 0, 0, st_);
    MAKES(3, I_IRON_AXE, 1, fe, fe, 0, st_, fe, 0, st_);
    MAKES(3, 921, 1, fe, fe, fe, fe, 0, fe);
    MAKES(3, 922, 1, fe, 0, fe, fe, fe, fe, fe, fe, fe);
    MAKES(3, 927, 1, I_DIAMOND, I_DIAMOND, I_DIAMOND, I_DIAMOND, 0, I_DIAMOND, I_DIAMOND, 0, I_DIAMOND);
    MAKES(3, 928, 1, 0, 0, 0, I_DIAMOND, 0, I_DIAMOND, I_DIAMOND, 0, I_DIAMOND);
    NOTHING(2, fe, fe, fe, fe);
    CHECK(furnace_input(I_RAW_GOLD) && !furnace_input(I_COAL) && !furnace_input(-1));
    CHECK(!furnace_input(0x10000 + I_RAW_IRON));
    CHECK(furnace_fuel(I_COAL) == 1600 && furnace_fuel(I_OAK_LOG) == 400 && !furnace_fuel(I_LOG));
}

static void load(inventory_t *inv, const int *grid) {
    for (int i = 0; i < 9; ++i) inv->s[INV_GRID + i] = grid[i] ? st(grid[i], 1) : st(0, 0);
    inventory_update_result(inv);
}

// Gear flags come only from an actual craft, by every way of taking a result.
static void gear_and_stale(void) {
    const int fe = I_IRON_INGOT, cu = I_COPPER_INGOT;
    static const int ways[][2] = { {0,0}, {0,1}, {3,2}, {40,2}, {0,4}, {1,4} }; // button, mode
    for (unsigned w = 0; w < sizeof ways / sizeof *ways; ++w) {
        inventory_t inv = {.window = 1};
        g_game.story.gear = 0;
        load(&inv, (const int[9]){fe, fe, cu, I_STICK});
        CHECK(is(RES, I_HOOK, 1) && !g_game.story.gear); // a preview earns nothing
        CHECK(inventory_click(&inv, 0, ways[w][0], ways[w][1], false));
        CHECK(g_game.story.gear == G_HOOK && !inv.s[INV_GRID].count && !RES.count);
    }
    static const struct { int flag, grid[9]; } flags[] = {
        { G_PICK, {I_IRON_INGOT, I_IRON_INGOT, I_IRON_INGOT, I_STONE_PICKAXE} },
        { G_PICK, {I_DIAMOND, I_DIAMOND, I_DIAMOND, 0, I_STICK, 0, 0, I_STICK} },
        { G_SWORD, {I_IRON_INGOT, I_IRON_INGOT, I_STONE_SWORD} },
        { G_LONG, {I_HOOK, I_DIAMOND} },
        { G_GUST, {I_PEARLESCENT_FROGLIGHT, I_COPPER_INGOT, I_COPPER_INGOT, I_COPPER_INGOT} },
        { G_ANCHOR, {I_LODESTONE, I_IRON_INGOT, I_IRON_INGOT, I_IRON_INGOT} },
        { 0, {I_OAK_LOG} },
    };
    for (unsigned k = 0; k < sizeof flags / sizeof *flags; ++k) {
        inventory_t inv = {.window = 1};
        g_game.story.gear = 0;
        load(&inv, flags[k].grid);
        CHECK(RES.count && inventory_click(&inv, 0, 0, 1, false));
        CHECK(g_game.story.gear == flags[k].flag);
    }
    // Refused takes earn nothing: cursor occupied, no room, occupied swap slot.
    inventory_t inv = {.window = 1};
    g_game.story.gear = 0;
    load(&inv, (const int[9]){fe, fe, cu, I_STICK});
    CUR = st(I_DIRT, 1);
    for (int i = 0; i < 9; ++i) H(i) = st(I_DIRT, 64);
    CHECK(inventory_click(&inv, 0, 0, 0, false) && inventory_click(&inv, 0, 0, 1, false) &&
          inventory_click(&inv, 0, 0, 2, false) && inventory_click(&inv, 0, 0, 4, false));
    CHECK(!g_game.story.gear && inv.s[INV_GRID].count == 1 && is(RES, I_HOOK, 1));

    // A preview left over from a lost flag, or forged outright, yields nothing.
    for (unsigned w = 0; w < sizeof ways / sizeof *ways; ++w) {
        inventory_t stale = {.window = 1};
        g_game.story.metal = 1;
        load(&stale, (const int[9]){cu, cu, cu, fe});
        CHECK(is(stale.s[INV_RESULT], I_BELL, 1));
        g_game.story.metal = 0;
        g_game.story.gear = 0;
        CHECK(inventory_click(&stale, 0, ways[w][0], ways[w][1], false));
        CHECK(!stale.s[INV_CURSOR].count && !stale.s[INV_HOTBAR].count && !stale.s[INV_OFFHAND].count);
        CHECK(!stale.s[INV_HOTBAR + 3].count && !stale.s[INV_HOTBAR + 8].count);
        CHECK(stale.s[INV_GRID].count == 1 && !stale.s[INV_RESULT].count && !g_game.story.gear);

        inventory_t forged = {.window = 1};
        forged.s[INV_RESULT] = st(I_DIAMOND, 64);
        CHECK(inventory_click(&forged, 0, ways[w][0], ways[w][1], false));
        for (int i = 0; i < INV_STORE; ++i) CHECK(!forged.s[i].count);
    }
}

static void soup(void) {
    CHECK(stack_limit(I_SOUP) == 4);
    inventory_t inv = {.window = 1};
    inv.s[INV_GRID] = st(I_APPLE, 3);
    inv.s[INV_GRID + 1] = st(I_APPLE, 3);
    inventory_update_result(&inv);
    CHECK(is(RES, I_SOUP, 4) && inventory_click(&inv, 0, 0, 1, false)); // shift: all three
    CHECK(is(H(8), I_SOUP, 4) && is(H(7), I_SOUP, 4) && is(H(6), I_SOUP, 4));
    CHECK(!inv.s[INV_GRID].count && !inv.s[INV_GRID + 1].count && !RES.count);
    CHECK(inventory_click(&inv, 45, 0, 0, false) && is(CUR, I_SOUP, 4));
    CHECK(inventory_click(&inv, 44, 0, 0, false) && is(CUR, I_SOUP, 4) && is(H(7), I_SOUP, 4));
    // Shift-crafting never takes a batch that doesn't fit whole.
    for (int i = 0; i < 9; ++i) H(i) = st(I_SOUP, i == 8 ? 3 : 4); // room for one
    CUR = st(0, 0);
    inv.s[INV_GRID] = inv.s[INV_GRID + 1] = st(I_APPLE, 1);
    inventory_update_result(&inv);
    CHECK(inventory_click(&inv, 0, 0, 1, false) && inv.s[INV_GRID].count == 1 && is(H(8), I_SOUP, 3));
}

// ---------------- furnaces ----------------
static void deliver(int c, int id, const void *body, int len) {
    uint8_t buf[128];
    wbuf_t w;
    wb_init(&w, buf + 5, sizeof buf - 5);
    if (s_conn[c].compress) wb_varint(&w, 0);
    wb_varint(&w, id);
    wb_bytes(&w, body, len);
    int n = varint_size(w.len);
    varint_put(buf + 5 - n, w.len);
    server_on_data(c, buf + 5 - n, w.len + n);
}

static void join(int c, const char *name) {
    uint8_t body[64];
    wbuf_t w;
    server_on_open(c);
    wb_init(&w, body, sizeof body);
    wb_varint(&w, MC_PROTOCOL_VERSION); wb_string(&w, "x"); wb_u16(&w, 25565); wb_varint(&w, 2);
    deliver(c, 0, body, w.len);
    wb_init(&w, body, sizeof body);
    wb_string(&w, name); wb_i64(&w, 0); wb_i64(&w, c);
    deliver(c, 0, body, w.len);
    deliver(c, 3, body, 0);
    wb_init(&w, body, sizeof body);
    wb_varint(&w, 0);
    deliver(c, C_CFG_KNOWN_PACKS, body, w.len);
    deliver(c, C_CFG_FINISH_ACK, body, 0);
    CHECK(s_conn[c].in_world);
}

static furnace_t *place(int i, int raw, int inputs, int fuel, int fuels) {
    furnace_t *f = &g_game.furnaces[i];
    int x = g_world.spawn_x + i % 4, y = g_world.spawn_y + 8 + i / 4, z = g_world.spawn_z;
    CHECK(world_set_block(x, y, z, B_FURNACE));
    *f = (furnace_t){ .pos = {(int16_t)x, (int16_t)z, (uint8_t)y, 1},
                      .slots = { {raw, inputs}, {fuel, fuels} } };
    if (!inputs) f->slots[0] = st(0, 0);
    if (!fuels) f->slots[1] = st(0, 0);
    return f;
}

static void run(int ticks) {
    while (ticks--) { ++s_tick; smelting_tick(); }
}

static void furnaces(void) {
    CHECK(sizeof g_game.furnaces <= 512);
    // One coal smelts exactly eight ores.
    furnace_t *f = place(0, I_RAW_IRON, 10, I_COAL, 1);
    run(199);
    CHECK(f->cook == 199 && !f->slots[2].count && !f->slots[1].count && f->burn == 1402);
    run(1);
    CHECK(is(f->slots[2], I_IRON_INGOT, 1) && is(f->slots[0], I_RAW_IRON, 9) && !f->cook);
    run(1400);
    CHECK(is(f->slots[2], I_IRON_INGOT, 8) && is(f->slots[0], I_RAW_IRON, 2) && f->burn == 1);
    run(1);
    CHECK(!f->burn && !f->cook);
    run(1000);
    CHECK(is(f->slots[2], I_IRON_INGOT, 8) && is(f->slots[0], I_RAW_IRON, 2));
    // One log smelts two.
    f = place(0, I_RAW_COPPER, 5, I_OAK_LOG, 2);
    run(400);
    CHECK(is(f->slots[2], I_COPPER_INGOT, 2) && f->slots[1].count == 1);
    run(1000);
    CHECK(is(f->slots[2], I_COPPER_INGOT, 4) && !f->slots[1].count && is(f->slots[0], I_RAW_COPPER, 1));

    // A full or mismatched output, a bad fuel and broken stacks burn nothing.
    f = place(0, I_RAW_GOLD, 5, I_COAL, 3);
    f->slots[2] = st(I_GOLD_INGOT, 63);
    run(5000);
    CHECK(is(f->slots[2], I_GOLD_INGOT, 64) && f->slots[0].count == 4 && f->slots[1].count == 2 && !f->burn);
    const stack_t bad[][3] = {
        { {I_RAW_IRON, 1}, {I_COAL, 1}, {I_COPPER_INGOT, 1} },
        { {I_RAW_IRON, 1}, {I_STICK, 1}, {0, 0} },
        { {I_DIRT, 1}, {I_COAL, 1}, {0, 0} },
        { {I_RAW_IRON, 200}, {I_COAL, 1}, {0, 0} },
        { {I_RAW_IRON, 1}, {I_COAL, 65}, {0, 0} },
        { {I_RAW_IRON, 1}, {I_COAL, 1}, {I_IRON_INGOT, 65} },
    };
    for (unsigned k = 0; k < sizeof bad / sizeof *bad; ++k) {
        f = place(0, 0, 0, 0, 0);
        memcpy(f->slots, bad[k], sizeof f->slots);
        run(500);
        CHECK(!memcmp(f->slots, bad[k], sizeof f->slots) && !f->burn && !f->cook);
    }

    // Removing the input drops the progress; a fire with nothing to do dies down.
    f = place(0, I_RAW_IRON, 1, I_COAL, 1);
    run(150);
    stack_t held = f->slots[0];
    f->slots[0] = st(0, 0);
    run(1);
    CHECK(!f->cook && f->burn);
    f->slots[0] = held;
    run(199);
    CHECK(!f->slots[2].count);
    run(1);
    CHECK(f->slots[2].count == 1);
    run(2000);
    CHECK(!f->burn && f->slots[2].count == 1);
    // A fire that goes out mid-smelt loses two ticks of progress per tick.
    f = place(0, I_RAW_IRON, 1, 0, 0);
    f->burn = 1; f->fuel_time = 1600; f->cook = 100;
    run(1);
    CHECK(!f->burn && f->cook == 98);
    run(60);
    CHECK(!f->cook && !f->slots[2].count);

    // A missing block or an unused record pauses it with contents intact.
    f = place(0, I_RAW_IRON, 3, I_COAL, 1);
    run(300);
    CHECK(world_set_block(f->pos.x, f->pos.y, f->pos.z, B_AIR));
    furnace_t frozen = *f;
    run(1000);
    CHECK(!memcmp(f, &frozen, sizeof frozen));
    CHECK(world_set_block(f->pos.x, f->pos.y, f->pos.z, B_FURNACE));
    f->pos.used = 0;
    run(1000);
    f->pos.used = 1;
    CHECK(!memcmp(f, &frozen, sizeof frozen));
    // The whole record round-trips, as a save would.
    static game_t saved;
    saved = g_game;
    memset(&g_game, 0, sizeof g_game);
    run(10);
    g_game = saved;
    run(300);
    CHECK(f->slots[2].count == 3 && !f->slots[0].count);

    // All sixteen run at once.
    for (int i = 0; i < FURNACE_COUNT; ++i) place(i, I_RAW_IRON, 8, I_COAL, 1);
    run(1600);
    for (int i = 0; i < FURNACE_COUNT; ++i) CHECK(is(g_game.furnaces[i].slots[2], I_IRON_INGOT, 8));
    memset(g_game.furnaces, 0, sizeof g_game.furnaces);
}

// Random slot edits between ticks: ore only turns into its ingot, one for one,
// and a coal is only lit when something can smelt.
static void furnace_property(void) {
    uint32_t seed = 9973;
    #define RND(n) ((seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5, seed) % (n))
    furnace_t *f = place(0, 0, 0, 0, 0);
    for (int step = 0; step < 200000; ++step) {
        if (!RND(400)) f->slots[0] = RND(4) ? st(I_RAW_IRON, 1 + RND(64)) : st(0, 0);
        if (!RND(900)) f->slots[1] = RND(3) ? st(I_COAL, 1 + RND(64)) : st(0, 0);
        if (!RND(700)) f->slots[2] = RND(3) ? st(0, 0) : st(RND(4) ? I_IRON_INGOT : I_COPPER_INGOT, 1 + RND(64));
        furnace_t before = *f;
        bool ready = sm_ready(f);
        run(1);
        int smelted = before.slots[0].count - f->slots[0].count;
        CHECK(smelted == 0 || smelted == 1);
        CHECK(f->slots[2].count - before.slots[2].count == smelted);
        CHECK(!smelted || f->slots[2].item == I_IRON_INGOT);
        CHECK(f->slots[2].count <= 64 && f->cook < SM_COOK_TICKS && f->burn <= 1600);
        CHECK(f->slots[1].count == before.slots[1].count || (ready && f->slots[1].count + 1 == before.slots[1].count));
    }
    #undef RND
    memset(g_game.furnaces, 0, sizeof g_game.furnaces);
}

static void viewers(void) {
    join(0, "Watcher");
    join(1, "Elsewhere");
    furnace_t *f = place(3, I_RAW_IRON, 2, I_COAL, 1);
    s_conn[0].inv.window = WIN_FURNACE;
    s_conn[0].inv.station = 3;
    s_conn[1].inv.window = WIN_FURNACE;
    s_conn[1].inv.station = 4;
    contents = data_packets = dirty = 0;
    furnace_sync(1); // unused station
    CHECK(!data_packets);
    furnace_sync(0);
    CHECK(data_packets == 4 && window_data[3] == 200 && !window_data[0]);
    s_tick = 0;
    contents = data_packets = 0;
    run(1); // lit: slots and progress go out at once
    CHECK(contents == 1 && data_packets == 4 && window_data[0] == 1600 && window_data[1] == 1600 && dirty);
    contents = data_packets = dirty = 0;
    run(40);
    CHECK(!contents && data_packets == 40 && !dirty); // every fourth tick, no flash writes
    run(159);
    CHECK(contents == 1 && f->slots[2].count == 1 && dirty == 1);
    run(1401);
    CHECK(!f->burn && !window_data[0] && !window_data[2]);
    contents = data_packets = 0;
    run(100);
    CHECK(!contents && !data_packets); // idle furnaces are silent
    // New gear is saved even though crafting can't reach persist itself.
    g_game.story.gear = 0;
    run(1);
    dirty = 0;
    g_game.story.gear = G_HOOK;
    run(2);
    CHECK(dirty == 1);
    // server_tick drives the furnaces.
    f = place(3, I_RAW_IRON, 1, I_COAL, 1);
    server_tick();
    CHECK(f->cook == 1);
    s_conn[0].inv.station = 200;
    furnace_sync(0);
    server_on_close(0);
    server_on_close(1);
    memset(g_game.furnaces, 0, sizeof g_game.furnaces);
}

int main(void) {
    server_init();
    every_recipe();
    story_recipes();
    gear_and_stale();
    soup();
    furnaces();
    furnace_property();
    viewers();
    puts("recipes and furnaces OK");
    return 0;
}
