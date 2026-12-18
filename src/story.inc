// The Relief Watch story: flags, the Log, outcrop strikes, seeps, the Seven
// Strokes, firerooms and their trials, the Long One, First Watch and morning.
// Shares server.c scope, so private names start with st_. Everything that must
// survive a reboot lives in g_game.story; the rest is RAM only and restartable.
// Player positions are cached once a tick in quarter blocks, so the story code
// stays integer-only (no soft-float in the hot paths) and small.

#pragma GCC push_options
#pragma GCC optimize("Os")

enum { ST_SHELL = 8056, ST_PLANKS = 15, ST_LEVER = 5802, ST_BLAST = 19483 };
enum { SND_BELL = 156, SND_HEART = 1583, SND_CHIME = 31, SND_BOOM = 616, SND_BREATH = 1173, SND_PAGE = 181 };
enum { PT_FLAME = 31, PT_PETAL = 33, PT_STEAM = 60, PT_CLOUD = 4, PT_SMOKE = 74 };
enum { ST_FIRST_WATCH = 240, ST_LONG_ONE = 2000, ST_NO_LINE = 127 };

typedef struct { int16_t x, z; uint8_t y, dir, exit, island; } st_room_t; // exit 0: no room
static story_t *const watch = &g_game.story;
static st_room_t st_rooms[3];
static int32_t st_pq[MAX_CONNS][3];  // feet position in quarter blocks, refreshed every tick
static uint16_t st_sneak[MAX_CONNS], st_seep[MAX_CONNS];
static uint32_t st_used[MAX_CONNS], st_arrive[MAX_CONNS], st_lifted[MAX_CONNS];
static int8_t st_isl[MAX_CONNS];
static uint8_t st_hits[MAX_CONNS];
static struct { int16_t x, z; uint8_t y, on, strokes, island; uint16_t away, wait; uint32_t last; } st_bell;
static struct { int8_t room, g[6]; uint8_t kind, count, misses, flag, hitmask; uint16_t clock, empty, cycle, n; } st_t;
static uint16_t st_burned, st_dusk, st_long, st_watch;
static uint8_t st_firing, st_early, st_posted, st_fire_t;
static uint32_t st_last_flag, st_rng = 0x9E3779B9u;
static char st_buf[200];

static const char *const ST_DESC[MC_BIOME_COUNT] = {
    "the pale meadow, soft underfoot", "home, under the front step", "the white one, light under its belly",
    "the black one, tall tables of rock", "the pink one, petals on the wind", "the bright heights, chalk and sun",
    "the great tree, life in its crown", "the ruin, memory in its stones", "the red one, gold in its bones",
    "the violet one, it rings when struck", "the mushroom one, warm lights", "the green hollow, berries hanging",
    "the frozen one, blue at the tips"
};
// Voices (bits 0-3) and bell metal (bits 4-5): the block struck and where it grows.
static const uint16_t ST_FLAG_BLOCK[6] = { B_PEARLESCENT_FROGLIGHT, B_MAGMA_BLOCK, B_LODESTONE,
    B_FLOWERING_AZALEA_LEAVES, B_GOLD_ORE, B_AMETHYST_CLUSTER };
static const uint8_t ST_FLAG_BIOME[6] = { BIOME_CLOUD_SEA, BIOME_EMBER_ISLE, BIOME_SKY_RUINS,
    BIOME_WORLD_TREE, BIOME_BADLANDS, BIOME_CRYSTAL_GROVE };
static const char *const ST_FLAG_NAME[6] = { "the Voice of Light", "the Voice of Heat", "the Voice of Memory",
    "the Voice of Life", "bell metal, a deep note", "bell metal, a high note" };
// Signature drop of each island type. Using one: heal > 0 eats it, 0 points the way.
static const uint16_t ST_SIG_ITEM[MC_BIOME_COUNT] = { 193, 864, 1349, 546, 246, 1347, 206, 1310, 871, 866, 1304, 1301, 650 };
static const uint8_t ST_SIG_HEAL[MC_BIOME_COUNT] = { 6, 0, 0, 4, 4, 4, 4, 0, 0, 0, 4, 2, 4 };
static const char *const ST_DIR[8] = { "South", "South-west", "West", "North-west", "North", "North-east", "East", "South-east" };
static const char *const ST_STROKE[7] = {
    "One. Every sound stops.", "Two. The sun runs down.", "Three. Petals fall upward.",
    "Four. The Voices catch fire. Something climbs over the coast.",
    "Five. ...no, it's hot, what are you doing, I'll drop them...",
    "Six. A heartbeat. Once more, and it can't be unrung.", "Seven. Everything turns to face the bell."
};
static const char *const ST_TRIAL[3] = {
    "\u00a76Steam: step out of each hissing line for 75 s.",
    "\u00a76Pressure: red rings burn, white rings lift you. Strike the ceiling while up there, five times.",
    "\u00a76Draw: when it breathes in, hide behind a column or strike the boiler at the very end. Swing early and you lose it. Twice."
};

static int st_abs(int v) { return v < 0 ? -v : v; }
static int st_bits(unsigned v) { int n = 0; for (; v; v &= v - 1) ++n; return n; }
static uint32_t st_random(void) { st_rng ^= st_rng << 13; st_rng ^= st_rng >> 17; return st_rng ^= st_rng << 5; }
static int st_land(int i) { return g_world.islands[i].top + ISLAND_LANDING_RISE; }
static bool st_alive(int c) { return s_conn[c].in_world && s_conn[c].life.health; }

static void st_send(int c) { if (c < 0) pk_broadcast(-1); else pk_send(c); }
// Positions in quarter blocks.
static void st_sound(int c, int id, int x, int y, int z, float volume) {
    wbuf_t *w = pk(0x6E);
    wb_varint(w, id + 1);
    wb_varint(w, 0);
    wb_i32(w, x * 2); wb_i32(w, y * 2); wb_i32(w, z * 2);
    wb_f32(w, volume); wb_f32(w, 1);
    wb_i64(w, 0);
    st_send(c);
}
static void st_sound_at(int c, int id, float volume) { st_sound(c, id, st_pq[c][0], st_pq[c][1], st_pq[c][2], volume); }
static void st_sound_all(int id) { for (int c = 0; c < MAX_CONNS; ++c) if (s_conn[c].in_world) st_sound_at(c, id, 1); }
static void st_fx(int id, int x, int y, int z, float dx, float dy, float dz, int n) {
    wbuf_t *w = pk(0x29);
    wb_u8(w, 1); wb_u8(w, 1);
    wb_f64(w, x * 0.25); wb_f64(w, y * 0.25); wb_f64(w, z * 0.25);
    wb_f32(w, dx); wb_f32(w, dy); wb_f32(w, dz);
    wb_f32(w, 0.02f); wb_i32(w, n); wb_varint(w, id);
    pk_broadcast(-1);
}
static void st_event(int c, int event, float value) {
    wbuf_t *w = pk(S_GAME_EVENT);
    wb_u8(w, event); wb_f32(w, value);
    st_send(c);
}
static int st_day(void) { return (int)((s_world_age + s_time_offset) % 24000); }
static void st_time(int want) {
    if (want >= 0) s_time_offset += (want - st_day() + 24000) % 24000;
    wbuf_t *w = pk(S_SET_TIME);
    wb_i64(w, s_world_age); wb_i64(w, s_world_age + s_time_offset); wb_bool(w, true);
    pk_broadcast(-1);
}
static void st_say(int c, const char *fmt, const char *a, const char *b) {
    snprintf(st_buf, sizeof st_buf, fmt, a, b);
    system_chat(c, st_buf);
}
static void st_wick(const char *line) { st_say(-1, "\u00a77\u00a7o...%s...", line, ""); }

// Squared distance in quarter blocks from a player to the centre of a block.
static int st_d2(int c, int x, int y, int z) {
    int dx = st_pq[c][0] - x * 4 - 2, dy = st_pq[c][1] - y * 4, dz = st_pq[c][2] - z * 4 - 2;
    return dx * dx + dy * dy + dz * dz;
}
static int st_island_at(int x, int z) {
    int best = -1, bd = 1 << 30;
    for (int i = 0; i < g_world.island_count; ++i) {
        const island_t *a = &g_world.islands[i];
        int dx = st_abs(x - a->x), dz = st_abs(z - a->z), d = dx > dz ? dx : dz;
        if (d <= a->reach && d < bd) { bd = d; best = i; }
    }
    return best;
}
// Minecraft yaw (0 south, 90 west) toward a horizontal offset, within a few degrees.
static int st_yaw_to(int dx, int dz) {
    int ax = st_abs(dx), az = st_abs(dz);
    int t = ax <= az ? (az ? 45 * ax / az : 0) : 90 - 45 * az / ax;
    if (dz < 0) t = 180 - t;
    return dx > 0 ? (360 - t) % 360 : t;
}
static int st_flag_of(int biome) {
    for (int k = 0; k < 6; ++k) if (ST_FLAG_BIOME[k] == biome) return k;
    return -1;
}
static unsigned st_flags(void) { return (watch->voices & 15) | (watch->metal & 3) << 4; }
static unsigned st_need(void) {
    unsigned n = watch->metal ? 0 : 0x30;
    if (st_bits(watch->voices & 15) < 3) n |= ~watch->voices & 15;
    return n;
}

static int st_count(const inventory_t *inv, int item) {
    int n = 0;
    for (int i = INV_GRID; i <= INV_CURSOR; ++i) if (inv->s[i].item == item) n += inv->s[i].count;
    return n;
}
static void st_give(int c, int item, int count) {
    if (inventory_add(&s_conn[c].inv, (stack_t){item, count}))
        system_chat(c, "\u00a77No room. Sneak-use the Log later to collect it.");
}

// ---------------- rooms ----------------
static void st_axes(int dir, int *ux, int *uz) { *ux = (dir == 0) - (dir == 2); *uz = (dir == 1) - (dir == 3); }
static void st_uv(const st_room_t *r, int dx, int dz, int *u, int *v) {
    int ux, uz;
    st_axes(r->dir, &ux, &uz);
    *u = dx * ux + dz * uz;
    *v = dx * uz - dz * ux;
}
static void st_world(const st_room_t *r, int u, int v, int *x, int *z) {
    int ux, uz;
    st_axes(r->dir, &ux, &uz);
    *x = r->x + u * ux + v * uz;
    *z = r->z + u * uz - v * ux;
}
static bool st_lit(int k) { return watch->boilers >> k & 1; }

// One room in local coordinates: u outward along the tunnel, h above the
// floor. An 11x6x11 interior in a 2-block shell, a 3x3 tunnel to open air
// ending in a 3x5 plank gangway, and a hatch column left as natural ground.
static int st_room_block(int k, int x, int y, int z) {
    const st_room_t *r = &st_rooms[k];
    int u, v, h = y - r->y;
    st_uv(r, x - r->x, z - r->z, &u, &v);
    int av = st_abs(v);
    if (h < -2 || h > 7 || av > 7 || u < -7 || u > r->exit + 4) return -1;
    if (u > 7 || (u >= 6 && av <= 1 && h >= 0 && h <= 2)) {
        if (av > 1) return -1;
        if (h >= 0 && h <= 2 && u < r->exit) return B_AIR;
        return h == -1 && u >= r->exit ? ST_PLANKS : -1;
    }
    if (st_abs(u) <= 5 && av <= 5 && h >= 0 && h <= 5) {
        if (u == -5 && !v && !h) return ST_BLAST + "\6\2\4\0"[r->dir] + !st_lit(k); // faces into the room
        if (u == -3 && av >= 1 && av <= 2) return ST_SHELL;                        // cover columns
        if (!u && !v && !h && st_t.room == k && st_t.kind == 1 && st_t.misses >= 2) return ST_LEVER;
        return B_AIR;
    }
    return !u && !v && h >= 6 ? -1 : ST_SHELL; // the hatch is plain, breakable ground
}

static bool st_seep_at(int i, int x, int y, int z) {
    const island_t *a = &g_world.islands[i];
    return z == a->z + 2 && y == st_land(i) && st_abs(x - a->x) <= 1;
}

static int st_block(int x, int y, int z) {
    for (int k = 0; k <= (watch->ritual != 0); ++k) {
        int i = k ? watch->sanctuary : 0;
        if (st_seep_at(i, x, y, z))
            return x < g_world.islands[i].x ? B_RAW_IRON_BLOCK : x > g_world.islands[i].x ? B_COAL_BLOCK : B_RAW_COPPER_BLOCK;
    }
    if (st_bell.on && x == st_bell.x && y == st_bell.y && z == st_bell.z) return B_BELL;
    for (int k = 0; k < 3; ++k) {
        if (!st_rooms[k].exit) continue;
        int b = st_room_block(k, x, y, z);
        if (b >= 0) return b;
    }
    return -1;
}

// Bounding box of feature k: two seeps, the ritual bell, three rooms.
static bool st_box(int k, int *b) {
    if (k < 2) {
        int i = k ? watch->sanctuary : 0;
        const island_t *a = &g_world.islands[i];
        b[0] = a->x - 1; b[3] = a->x + 1; b[1] = b[4] = st_land(i); b[2] = b[5] = a->z + 2;
        return !k || watch->ritual;
    }
    if (k == 2) {
        b[0] = b[3] = st_bell.x; b[1] = b[4] = st_bell.y; b[2] = b[5] = st_bell.z;
        return st_bell.on;
    }
    const st_room_t *r = &st_rooms[k - 3];
    st_world(r, -7, -7, &b[0], &b[2]);
    st_world(r, r->exit + 4, 7, &b[3], &b[5]);
    for (int a = 0; a < 6; a += 2)
        if (b[a] > b[a + 3]) { int t = b[a]; b[a] = b[a + 3]; b[a + 3] = t; }
    b[1] = r->y - 2; b[4] = r->y + 7;
    return r->exit != 0;
}

static bool st_section(int cx, int sy, int cz, uint16_t *out) {
    int o[3] = {cx * 16, WORLD_MIN_Y + sy * 16, cz * 16}, b[6], lo[3], hi[3];
    bool any = false;
    for (int k = 0; k < 6; ++k) {
        if (!st_box(k, b)) continue;
        bool hit = true;
        for (int a = 0; a < 3; ++a) {
            lo[a] = b[a] > o[a] ? b[a] : o[a];
            hi[a] = b[a + 3] < o[a] + 15 ? b[a + 3] : o[a] + 15;
            hit &= lo[a] <= hi[a];
        }
        if (!hit) continue;
        if (!out) return true;
        any = true;
        for (int y = lo[1]; y <= hi[1]; ++y)
            for (int z = lo[2]; z <= hi[2]; ++z)
                for (int x = lo[0]; x <= hi[0]; ++x) {
                    int s = st_block(x, y, z);
                    if (s >= 0) out[((y - o[1]) * 16 + z - o[2]) * 16 + x - o[0]] = (uint16_t)s;
                }
    }
    return any;
}

static bool story_protected(int x, int y, int z) { return st_block(x, y, z) >= 0; }

static int st_edits_near(int i, int dir) {
    const island_t *a = &g_world.islands[i];
    int ux, uz, n = 0;
    st_axes(dir, &ux, &uz);
    int sx = a->x + 10 * ux, sz = a->z + 10 * uz, fy = a->top - 16;
    for (int cz = (sz - 7) >> 4; cz <= (sz + 7) >> 4; ++cz)
        for (int cx = (sx - 7) >> 4; cx <= (sx + 7) >> 4; ++cx) {
            const uint32_t *r;
            for (int e = edits_chunk(cx, cz, &r); e-- > 0; ) {
                int y = EDIT_REC_Y(r[e]) - fy;
                n += st_abs(cx * 16 + EDIT_REC_LX(r[e]) - sx) <= 7 && st_abs(cz * 16 + EDIT_REC_LZ(r[e]) - sz) <= 7 &&
                     y >= -2 && y <= 7;
            }
        }
    return n;
}

// Ember, Badlands, Crystal, World Tree and Sky Ruins rotated by the seed: the
// first three that aren't the sanctuary, each at its site with fewest edits.
static void st_pick_rooms(void) {
    static const uint8_t cand[5] = { BIOME_EMBER_ISLE, BIOME_BADLANDS, BIOME_CRYSTAL_GROVE, BIOME_WORLD_TREE, BIOME_SKY_RUINS };
    int n = 0;
    for (int k = 0; k < 5 && n < 3; ++k) {
        int b = cand[(k + g_world.seed % 5) % 5], i = 0, best = 0, fewest = 1 << 30;
        while (i < g_world.island_count && g_world.islands[i].biome != b) ++i;
        if (i == g_world.island_count || i == watch->sanctuary) continue;
        for (int d = 0; d < 4; ++d) {
            int e = st_edits_near(i, d);
            if (e < fewest) { fewest = e; best = d; }
        }
        watch->rooms[n++] = (uint8_t)((i + 1) | best << 4);
    }
}

// Rebuild the RAM geometry from the saved story. Tunnels run out to open air.
static void st_setup(void) {
    st_room_t rooms[3] = {{0}};
    memset(st_rooms, 0, sizeof st_rooms);
    if (!watch->ritual || watch->sanctuary >= g_world.island_count) return;
    g_world.spawn_x = g_world.islands[watch->sanctuary].x;
    g_world.spawn_z = g_world.islands[watch->sanctuary].z;
    g_world.spawn_y = st_land(watch->sanctuary) + 1;
    for (int k = 0; k < 3 && !watch->ended; ++k) {
        int i = (watch->rooms[k] & 15) - 1, ux, uz;
        if (i < 0 || i >= g_world.island_count) continue;
        const island_t *a = &g_world.islands[i];
        st_room_t *r = &rooms[k];
        *r = (st_room_t){ 0, 0, (uint8_t)(a->top - 16), (uint8_t)(watch->rooms[k] >> 4 & 3), 40, (uint8_t)i };
        st_axes(r->dir, &ux, &uz);
        r->x = (int16_t)(a->x + 10 * ux);
        r->z = (int16_t)(a->z + 10 * uz);
        for (int u = 8; u < 40; ++u)
            if (world_get_block(r->x + u * ux, r->y + 1, r->z + u * uz) == B_AIR &&
                world_get_block(r->x + u * ux, r->y, r->z + u * uz) == B_AIR) { r->exit = (uint8_t)u; break; }
    }
    memcpy(st_rooms, rooms, sizeof rooms);
}

static void st_update(int x, int y, int z) { block_update_all(x, y, z, (uint16_t)world_get_block(x, y, z)); }
static void st_room_update(int k) {
    int x, z;
    for (int u = -5; u <= 0; u += 5) { st_world(&st_rooms[k], u, 0, &x, &z); st_update(x, st_rooms[k].y, z); }
}

// Resend the chunks around one island (and its room) to everyone who has them.
static void st_refresh(int i) {
    const island_t *a = &g_world.islands[i];
    int r = a->reach + 48;
    for (int c = 0; c < MAX_CONNS; ++c) {
        conn_t *p = &s_conn[c];
        if (!p->in_world) continue;
        for (int dz = -VIEW_RADIUS; dz <= VIEW_RADIUS; ++dz)
            for (int dx = -VIEW_RADIUS; dx <= VIEW_RADIUS; ++dx) {
                int x = (p->ccx + dx) * 16, z = (p->ccz + dz) * 16, j = win_idx(dx, dz);
                if (x + 15 >= a->x - r && x <= a->x + r && z + 15 >= a->z - r && z <= a->z + r)
                    p->sent[j >> 3] &= (uint8_t)~(1 << (j & 7));
            }
    }
}

// ---------------- guidance ----------------
// Nearest island holding the next thing to do, and what that thing is.
static int st_next(int c, const char **what) {
    unsigned need = st_need();
    int best = -1, bd = 0;
    for (int i = 0; i < g_world.island_count; ++i) {
        const char *w = NULL;
        if (watch->ritual) {
            for (int k = 0; k < 3; ++k)
                if (st_rooms[k].exit && st_rooms[k].island == i && !st_lit(k)) w = "A boiler";
        } else {
            int k = st_flag_of(g_world.islands[i].biome);
            if (k >= 0 && need >> k & 1) w = k < 4 ? ST_FLAG_NAME[k] + 13 : "Bell metal";
        }
        int dx = (g_world.islands[i].x * 4 - st_pq[c][0]) >> 2, dz = (g_world.islands[i].z * 4 - st_pq[c][2]) >> 2;
        if (w && (best < 0 || dx * dx + dz * dz < bd)) { best = i; bd = dx * dx + dz * dz; *what = w; }
    }
    return best;
}

static void st_lead(int c) {
    const char *what = NULL;
    int i = st_next(c, &what);
    if (i < 0) return;
    const char *d = ST_DESC[g_world.islands[i].biome];
    int dir = (st_yaw_to(g_world.islands[i].x * 4 - st_pq[c][0], g_world.islands[i].z * 4 - st_pq[c][2]) + 22) / 45 % 8;
    snprintf(st_buf, sizeof st_buf, "\u00a77\u00a7o%s, maybe. %c%s. %s of here.", what, d[0] - 32, d + 1, ST_DIR[dir]);
    system_chat(c, st_buf);
}

static void st_log(int c) {
    st_sound_at(c, SND_PAGE, 1);
    if (watch->ended) {
        system_chat(c, "\u00a77\u00a7oSomeone should still bring them soup.");
        if (st_d2(c, g_world.islands[0].x, st_land(0), g_world.islands[0].z) < 1024) {
            st_wick("thank you");
            st_sound_at(c, SND_BREATH, 1);
        }
    } else if (watch->boilers == 7) {
        system_chat(c, "\u00a77\u00a7oWhen they finally go, they'll go all at once. Somebody be close. They never learned how to fall.");
        system_chat(c, "\u00a7eSneak-use the Log on the island you kept, and climb.");
    } else if (watch->ritual) {
        system_chat(c, "\u00a7eLight three boilers: walk the tunnel or break the roof hatch, then use the boiler.");
        st_lead(c);
    } else if (!(watch->gear & G_HOOK)) {
        if (!(watch->gear & G_PICK))
            system_chat(c, "\u00a77\u00a7oDon't dig straight down, it isn't very far. Listen: it never breathes out. When it breathes in, you can jump. I know how that sounds.");
        system_chat(c, "\u00a77\u00a7oA hook: two iron, one copper, a stick. Iron weeps out from under the front step. Copper too.");
    } else if (st_need()) {
        system_chat(c, "\u00a77\u00a7oTook Wick soup tonight. Year forty. They said thank you without letting the breath out.");
        st_lead(c);
    } else {
        system_chat(c, "\u00a77\u00a7oThree Voices and the metal. Make the bell, and ring it where you would like to wake up.");
    }
}

// Story tools the world has earned and this player lacks, plus wool to bridge with.
static void st_reissue(int c) {
    static const struct { uint8_t flag, unless; uint16_t item; } kit[] = {
        {G_PICK, 0, I_IRON_PICKAXE}, {G_SWORD, G_BLADE, I_IRON_SWORD}, {G_BLADE, 0, I_BLADE},
        {G_HOOK, G_LONG, I_HOOK}, {G_LONG, 0, I_LONG_HOOK}, {G_GUST, 0, I_GUST}, {G_ANCHOR, 0, I_ANCHOR},
        {G_BELL, 0, I_BELL},
    };
    inventory_t *inv = &s_conn[c].inv;
    for (unsigned k = 0; k < sizeof kit / sizeof *kit; ++k)
        if ((watch->gear & kit[k].flag) && !(watch->gear & kit[k].unless) && !st_count(inv, kit[k].item))
            st_give(c, kit[k].item, 1);
    bool blocks = false;
    for (int i = INV_HOTBAR; i <= INV_OFFHAND; ++i) blocks |= inv->s[i].count && item_to_block(inv->s[i].item);
    if (!blocks) st_give(c, I_WHITE_WOOL, 32);
    send_inventory(c);
}

// ---------------- the Seven Strokes ----------------
static void st_bell_place(int c, int x, int y, int z) {
    ++y;
    if (watch->ritual || st_bell.on) return;
    if (st_need()) { system_chat(c, "\u00a77The bell is silent. It wants three Voices and bell metal."); return; }
    int i = st_island_at(x, z), natural = 0;
    for (int k = 1; k <= 3; ++k) natural |= world_get_block(x, y - k, z) != B_AIR && edits_get(x, y - k, z) < 0;
    if (i < 0 || !natural || world_get_block(x, y, z) != B_AIR) {
        system_chat(c, "\u00a77Set it on an island, within two blocks of natural ground.");
        return;
    }
    memset(&st_bell, 0, sizeof st_bell);
    st_bell.x = (int16_t)x; st_bell.y = (uint8_t)y; st_bell.z = (int16_t)z; st_bell.island = (uint8_t)i; st_bell.on = 1;
    block_update_all(x, y, z, B_BELL);
    const char *d = ST_DESC[g_world.islands[i].biome];
    int n = 0;
    while (d[n] != ',') ++n;
    snprintf(st_buf, sizeof st_buf, "\u00a7eRing it here and %.*s stays as it is. Every other island burns until morning. "
             "Your builds stay, though boiler rooms may hide a few. Morning undoes this.", n, d);
    system_chat(-1, st_buf);
    system_chat(-1, "\u00a77Gather within 8 blocks and ring it seven times.");
}

static void st_bell_reset(const char *why) {
    st_bell.on = 0;
    st_update(st_bell.x, st_bell.y, st_bell.z);
    if (why) system_chat(-1, why);
}

static void st_ring(int c) {
    if (st_bell.strokes >= 7 || s_tick - st_bell.last < 20) return;
    bool all = true;
    for (int o = 0; o < MAX_CONNS; ++o) all &= !st_alive(o) || st_d2(o, st_bell.x, st_bell.y, st_bell.z) <= 1024;
    if (!all && (st_sneak[c] < 400 || st_d2(c, st_bell.x, st_bell.y, st_bell.z) > 1024)) {
        system_chat(c, "\u00a77Everyone must stand within 8 blocks (or sneak by the bell for 20 s).");
        return;
    }
    int n = ++st_bell.strokes, i = st_bell.island, x = st_bell.x * 4 + 2, y = st_bell.y * 4 + 2, z = st_bell.z * 4 + 2;
    st_bell.last = s_tick;
    st_say(-1, "\u00a77\u00a7oStroke %s", ST_STROKE[n - 1], "");
    if (n == 1) { wb_u8(pk(0x70), 0); pk_broadcast(-1); }
    st_sound(-1, SND_BELL, x, y, z, 4);
    if (n == 2) st_dusk = 60;
    if (n == 3) st_fx(PT_PETAL, x, y, z, 3, 2, 3, 80);
    if (n == 4) st_fx(PT_FLAME, x, y + 4, z, 2, 1, 2, 60);
    if (n >= 4 && n <= 6) mob_wave(ENT_DECKHAND, i, -1);
    if (n == 6) st_sound_all(SND_HEART);
    if (n == 7) st_bell.wait = 50;
}

// One save holds the phases, sanctuary and rooms; nothing shows before it lands.
static void st_commit(void) {
    uint8_t phase[ISLAND_COUNT];
    story_t keep = *watch;
    int s = st_bell.island;
    memcpy(phase, g_world.phase, sizeof phase);
    watch->sanctuary = (uint8_t)s;
    watch->ritual = 1;
    st_pick_rooms();
    for (int i = 0; i < g_world.island_count; ++i) g_world.phase[i] = i != s;
    if (!persist_save()) {
        memcpy(g_world.phase, phase, sizeof phase);
        *watch = keep;
        st_bell_reset("\u00a7cThe bell cracks: the world could not be written. Set it down and ring again.");
        return;
    }
    st_bell_reset(NULL);
    st_setup();
    for (int k = 1; k <= 8; ++k) if (entities[k].kind) entity_remove(k);
    for (int c = 0; c < MAX_CONNS; ++c)
        if (st_alive(c)) teleport(c, g_world.spawn_x + 0.5, g_world.spawn_y, g_world.spawn_z + 0.5, s_conn[c].yaw, 0);
    st_burned = (uint16_t)(1u << s);
    st_firing = 1;
    st_wick("no. no, I can't, if I stop they fall");
}

// The fire walks in from the farthest island, one boom every two seconds.
static void st_fire_tick(void) {
    if (!st_firing || ++st_fire_t < 40) return;
    st_fire_t = 0;
    const island_t *s = &g_world.islands[watch->sanctuary];
    int far = -1, fd = -1;
    for (int i = 0; i < g_world.island_count; ++i) {
        int dx = g_world.islands[i].x - s->x, dz = g_world.islands[i].z - s->z;
        if (!(st_burned >> i & 1) && dx * dx + dz * dz > fd) { fd = dx * dx + dz * dz; far = i; }
    }
    if (far < 0) { st_firing = 0; return; }
    st_burned |= (uint16_t)(1u << far);
    const island_t *a = &g_world.islands[far];
    st_fx(PT_FLAME, a->x * 4 + 2, (a->top + 14) * 4, a->z * 4 + 2, 2, 12, 2, 400);
    st_sound(-1, SND_BOOM, a->x * 4, (a->top + 8) * 4, a->z * 4, 24);
    st_refresh(far);
}

// ---------------- trials ----------------
// Local quarter-block position of a live player inside the room interior.
static bool st_inside(int c, const st_room_t *r, int *u, int *v) {
    int y = st_pq[c][1] - r->y * 4;
    if (!st_alive(c) || y < 0 || y >= 24) return false;
    st_uv(r, st_pq[c][0] - r->x * 4 - 2, st_pq[c][2] - r->z * 4 - 2, u, v);
    return st_abs(*u) <= 22 && st_abs(*v) <= 22;
}

static void st_trial_stop(const char *why) {
    int k = st_t.room;
    st_t.room = -1;
    st_room_update(k);
    system_chat(-1, why);
}

// The Stoked Blade replaces the best sword in place.
static void st_blade(int c) {
    inventory_t *inv = &s_conn[c].inv;
    stack_t *best = NULL;
    for (int i = INV_GRID; i <= INV_CURSOR; ++i) {
        int it = inv->s[i].item;
        if (!inv->s[i].count) continue;
        if (it == I_BLADE) return;
        if (it >= I_WOODEN_SWORD && it <= I_DIAMOND_SWORD && !((it - I_WOODEN_SWORD) % 5) && (!best || it > best->item))
            best = &inv->s[i];
    }
    if (best) best->item = I_BLADE; else st_give(c, I_BLADE, 1);
    send_inventory(c);
}

static void st_trial_win(void) {
    int kind = st_t.kind;
    watch->boilers |= (uint8_t)(1 << st_t.room);
    if (!kind) watch->gear |= G_BLADE;
    if (kind == 1) { watch->long_one = 1; st_long = ST_LONG_ONE; }
    persist_save();
    st_trial_stop("\u00a76The boiler catches. The island shudders and holds.");
    st_sound_all(SND_BOOM);
    if (!kind) {
        st_wick("that's a boiler. I know that sound");
        for (int c = 0; c < MAX_CONNS; ++c) if (s_conn[c].in_world) st_blade(c);
    } else if (kind == 1) {
        st_wick("oh. that's lighter");
        system_chat(-1, "\u00a7eWick breathes deep. For a while nothing holds you down and nothing hunts you.");
    } else {
        system_chat(-1, "\u00a7eCloud steps climb above the island you kept. Sneak-use the Log there.");
    }
}

static void st_hazard(int c) {
    if (!combat_damage(c, (damage_t){-1, 4, 0, 0, 0, true}) && ++st_hits[c] >= 3)
        st_trial_stop("\u00a7cThree burns. The boiler gutters out. Try again.");
}

static void st_valve(void) {
    st_sound_all(SND_CHIME);
    if (++st_t.count >= 5) st_trial_win();
}

static int st_window(void) { return st_t.n >= 6 ? 90 : 104; }

static void st_trial_start(int c, int k) {
    int u, v;
    if (st_lit(k)) return;
    if (st_t.room >= 0 || !st_inside(c, &st_rooms[k], &u, &v)) return;
    memset(&st_t, 0, sizeof st_t);
    memset(st_hits, 0, sizeof st_hits);
    st_t.room = (int8_t)k;
    st_t.kind = (uint8_t)st_bits(watch->boilers);
    system_chat(-1, ST_TRIAL[st_t.kind]);
}

static bool st_near(int u, int v, const int8_t *g) {
    int du = u - g[0] * 4, dv = v - g[1] * 4;
    return du * du + dv * dv <= 36;
}
// Particles over one cell; wide spreads the cloud along world x or z.
static void st_cell_fx(const st_room_t *r, int id, int u, int v, int wide) {
    int x, z;
    st_world(r, u, v, &x, &z);
    st_fx(id, x * 4 + 2, r->y * 4 + 1, z * 4 + 2, wide == 1 ? 2.5f : 0.5f, 0.2f, wide == 2 ? 2.5f : 0.5f, 30);
}

// Steam (50 t lines), Pressure (60 t rings) or Draw (120 t breaths). The clock
// runs only while someone is inside; 60 empty ticks call it off.
static void st_trial_tick(void) {
    if (st_t.room < 0) return;
    static const uint8_t period[3] = {50, 60, 120};
    const st_room_t *r = &st_rooms[st_t.room];
    int kind = st_t.kind, t = st_t.cycle, ux, uz, u, v, pu = 0, pv = 0, any = 0;
    int8_t *g = st_t.g;
    st_axes(r->dir, &ux, &uz);
    for (int c = 0; c < MAX_CONNS; ++c)
        if (st_inside(c, r, &u, &v) && (!any++ || (st_t.n + c) & 1)) { pu = (u + 2) >> 2; pv = (v + 2) >> 2; }
    if (!any) {
        if (++st_t.empty >= 60) st_trial_stop("\u00a77The boiler goes cold. Come back in to try again.");
        return;
    }
    st_t.empty = 0;
    ++st_t.clock;
    if (++st_t.cycle >= period[kind]) { st_t.cycle = 0; ++st_t.n; }
    if (!t) {
        uint32_t h = st_random();
        st_t.flag = st_t.hitmask = 0;
        if (!kind) {          // a line through someone, both axes late on
            g[2] = (int8_t)(h & 1);
            g[0] = (int8_t)(g[2] ? pv : pu);
            g[1] = (int8_t)(st_t.clock > 800 ? (g[2] ? pu : pv) : ST_NO_LINE);
        } else if (kind == 1) { // white ring anywhere, red rings on someone and anywhere
            g[0] = (int8_t)(h % 9 - 4); g[1] = (int8_t)((h >> 4) % 9 - 4);
            g[2] = (int8_t)pu; g[3] = (int8_t)pv;
            g[4] = (int8_t)((h >> 8) % 9 - 4); g[5] = (int8_t)((h >> 12) % 9 - 4);
        } else if (st_t.n == 6) {
            system_chat(-1, "\u00a77The boiler breathes slower now. Your window is wider.");
        }
    }
    if (!(t % 10)) {
        if (!kind && t < 40)
            for (int j = 0; j < 2; ++j)
                if (g[j] != ST_NO_LINE) {
                    int along_v = g[2] ^ j;
                    st_cell_fx(r, PT_STEAM, along_v ? 0 : g[j], along_v ? g[j] : 0, 1 + ((r->dir & 1) != along_v));
                }
        if (kind == 1 && t < 30)
            for (int j = 0; j < 6; j += 2) st_cell_fx(r, j ? PT_FLAME : PT_CLOUD, g[j], g[j + 1], 0);
        if (kind == 2 && t >= 70) st_cell_fx(r, PT_CLOUD, -4, 0, 0);
    }
    bool lifted = false;
    for (int c = 0; c < MAX_CONNS && st_t.room >= 0; ++c) {
        if (!st_inside(c, r, &u, &v)) continue;
        if (!kind && t >= 40 && t < 46 && !(st_t.hitmask >> c & 1)) {
            bool hit = false;
            for (int j = 0; j < 2; ++j)
                hit |= g[j] != ST_NO_LINE && st_abs(((g[2] ^ j) ? v : u) - g[j] * 4) <= 3;
            if (hit) { st_t.hitmask |= (uint8_t)(1 << c); st_hazard(c); }
        } else if (kind == 1) {
            if (t == 30 && (st_near(u, v, g + 2) || st_near(u, v, g + 4))) st_hazard(c);
            if (t == 30 && st_near(u, v, g)) {
                player_velocity(c, 0, 240, 0);
                st_lifted[c] = s_tick + 40;
                lifted = true;
            }
            if (st_t.misses >= 2 && st_sneak[c] >= 40 && u * u + v * v <= 16) { st_sneak[c] = 0; st_valve(); }
        } else if (kind == 2 && t >= 70) {
            int fx, fz;
            player_velocity(c, -ux * 20, 0, -uz * 20);
            st_world(r, -4, 0, &fx, &fz);
            if (t == 119 && !st_t.flag &&
                combat_los(fx * FP + FP / 2, r->y * FP + FP / 2, fz * FP + FP / 2,
                           st_pq[c][0] * 64, st_pq[c][1] * 64 + 415, st_pq[c][2] * 64))
                st_hazard(c);
        }
    }
    if (lifted && ++st_t.misses == 2) {
        st_room_update(st_t.room);
        system_chat(-1, "\u00a77A lever lights in the floor. Sneak on it to work a valve by hand.");
    }
    if (st_t.room >= 0 && ((!kind && st_t.clock >= 1500) || (kind == 2 && st_t.n >= 13))) st_trial_win();
}

static void st_trial_strike(int c, int x, int y, int z) {
    if (st_t.room < 0) return;
    const st_room_t *r = &st_rooms[st_t.room];
    int u, v, h = y - r->y, ws = st_window();
    st_uv(r, x - r->x, z - r->z, &u, &v);
    if (st_t.kind == 1 && h == 6 && st_abs(u) <= 5 && st_abs(v) <= 5 && st_lifted[c] > s_tick) {
        st_lifted[c] = 0;
        st_t.misses = 0;
        st_valve();
    } else if (st_t.kind == 2 && u == -5 && !v && !h && !st_t.flag && st_t.cycle >= ws) {
        // A swing earlier in this breath forfeits the parry. Strikes arrive before their swing.
        int swing = (int)st_t.cycle - (int)(s_tick - s_conn[c].swung_at);
        if (swing >= 70 && swing < ws) return;
        st_t.flag = 1;
        st_sound_all(SND_CHIME);
        if (++st_t.count >= 2) st_trial_win();
    }
}

// Within 32 of an unlit room's door: a heartbeat, and its posted guards once.
static void st_approach(int c, int k) {
    const st_room_t *r = &st_rooms[k];
    int x, z, n = st_bits(watch->boilers);
    st_world(r, r->exit, 0, &x, &z);
    if (st_d2(c, x, r->y, z) > 16384) return;
    st_sound_at(c, SND_HEART, 1);
    if (st_posted >> k & 1) return;
    st_posted |= (uint8_t)(1 << k);
    for (int s = 1, left = n == 1 ? 0 : n ? 1 : 2; s <= 8 && left; ++s) {
        if (entities[s].kind) continue;
        int u = n ? r->exit + 2 : r->exit - 3 * left;
        st_world(r, u < 6 ? 6 : u, 0, &x, &z);
        entity_spawn(s, n ? ENT_BOLTER : ENT_STOKER, x * FP + FP / 2, r->y * FP, z * FP + FP / 2, n ? 30 : 20);
        --left;
    }
}

// After one boiler: tunnel vents throw everyone in a tunnel toward the room.
static void st_vents(void) {
    for (int k = 0; k < 3; ++k) {
        const st_room_t *r = &st_rooms[k];
        int ux, uz, u, v;
        if (!r->exit || st_lit(k)) continue;
        st_axes(r->dir, &ux, &uz);
        for (int c = 0; c < MAX_CONNS; ++c) {
            int y = st_pq[c][1] - r->y * 4;
            if (!st_alive(c) || y < 0 || y > 8) continue;
            st_uv(r, st_pq[c][0] - r->x * 4 - 2, st_pq[c][2] - r->z * 4 - 2, &u, &v);
            if (u < 28 || u > r->exit * 4 || st_abs(v) > 6) continue;
            player_velocity(c, -ux * 300, 110, -uz * 300);
            st_fx(PT_CLOUD, st_pq[c][0], st_pq[c][1], st_pq[c][2], 0.4f, 0.1f, 0.4f, 20);
        }
    }
}

// ---------------- First Watch and morning ----------------
static void st_dawn(void) {
    st_watch = 0;
    watch->ended = 1;
    memset(g_world.phase, 0, sizeof g_world.phase);
    memset(st_rooms, 0, sizeof st_rooms);
    persist_save();
    game_refresh();
    st_event(-1, 2, 0);
    st_time(18000);
    st_sound_all(SND_BREATH);
    system_chat(-1, "\u00a7fThe exhale blows the haze off the sky. A moon. Then stars, all of them.");
    st_wick("is it morning? is someone here to take over");
    for (int c = 0; c < MAX_CONNS; ++c)
        if (s_conn[c].in_world) { st_give(c, I_FEATHER, 1); send_inventory(c); }
    system_chat(-1, "\u00a7eThe Relief Watch is over. Keep Wick's Feather, and the Breath. Thank you for taking the watch.");
    const island_t *h = &g_world.islands[0];
    entity_spawn(0, ENT_ALLAY, h->x * FP + FP / 2, (st_land(0) + 1) * FP, (h->z + 1) * FP + FP / 2, 20);
}

// Hold sneak through the heartbeat and three boiler thumps, then let go.
static void st_watch_player(int c, int held) {
    int n = st_sneak[c];
    if (n && !(n % 20)) st_sound_at(c, SND_HEART, 1);
    if (n == 100 || n == 150 || n == 200) st_sound_at(c, SND_BOOM, 0.4f);
    if (n == ST_FIRST_WATCH) system_chat(c, "\u00a77you can let go.");
    if (held && !n) {
        if (held >= ST_FIRST_WATCH) st_dawn();
        else if (held >= 10) ++st_early;
    }
}

// ---------------- hooks ----------------
static void story_init(void) {
    world_layers[LAYER_STORY] = (world_layer_t){ st_block, st_section };
    memset(&st_bell, 0, sizeof st_bell);
    memset(&st_t, 0, sizeof st_t);
    st_t.room = -1;
    st_burned = st_dusk = st_long = st_watch = 0;
    st_firing = st_early = st_posted = 0;
    st_last_flag = s_tick;
    st_setup();
}

static void story_join(int c) {
    st_setup();
    st_sneak[c] = 0;
    st_isl[c] = -1;
    stack_t *last = &s_conn[c].inv.s[INV_HOTBAR + 8]; // the Log lives late, leaving slot 36 free
    if (!st_count(&s_conn[c].inv, I_LOG)) {
        if (!last->count) *last = (stack_t){I_LOG, 1}; else st_give(c, I_LOG, 1);
        send_inventory(c);
    }
    if (!watch->ended) { st_event(c, 1, 0); st_event(c, 7, 1); } // the haze: rain, no stars
}

static uint16_t story_drop(uint16_t state, uint16_t drop) {
    for (int b = 0; b < MC_BIOME_COUNT; ++b)
        if (state == ISLAND_SIGNATURE[b] || (b == BIOME_CRYSTAL_GROVE && state == B_AMETHYST))
            return drop || b == BIOME_WORLD_TREE || b == BIOME_ICE_SPIKES || b == BIOME_LUSH_CAVES ? ST_SIG_ITEM[b] : 0;
    return drop;
}

// One strike on natural signature ground earns its Voice or bell metal for the world.
static void story_strike(int c, int x, int y, int z) {
    st_trial_strike(c, x, y, z);
    if (watch->ritual || edits_get(x, y, z) >= 0) return;
    uint16_t b = world_get_block(x, y, z);
    for (int k = 0; k < 6; ++k) {
        if (b != ST_FLAG_BLOCK[k] && !(k == 5 && b == B_AMETHYST)) continue;
        uint8_t *f = k < 4 ? &watch->voices : &watch->metal, bit = (uint8_t)(1 << (k & 3));
        if (*f & bit) return;
        *f |= bit;
        persist_mark_dirty();
        st_last_flag = s_tick;
        st_say(-1, "\u00a7b%s found %s.", s_conn[c].name, ST_FLAG_NAME[k]);
        st_sound(-1, SND_CHIME, x * 4 + 2, y * 4 + 2, z * 4 + 2, 3);
        int n = st_bits(watch->voices & 15);
        if (k < 4 && (n == 2 || n == 3)) mob_wave(ENT_CAULKER, st_island_at(x, z), n == 3 ? c : -1);
        return;
    }
}

static bool story_use(int c, int item, int x, int y, int z) {
    conn_t *p = &s_conn[c];
    if (y >= 0) {
        for (int k = 0; k <= (watch->ritual != 0); ++k) {
            int i = k ? watch->sanctuary : 0, cx = g_world.islands[i].x;
            if (!st_seep_at(i, x, y, z)) continue;
            int ore = x < cx ? I_RAW_IRON : x > cx ? I_COAL : I_RAW_COPPER;
            if ((uint16_t)(s_tick - st_seep[c]) >= 10 && st_count(&p->inv, ore) < 8) {
                st_seep[c] = (uint16_t)s_tick;
                st_give(c, ore, 1);
                send_inventory(c);
            }
            return true;
        }
        if (st_bell.on && x == st_bell.x && y == st_bell.y && z == st_bell.z) { st_ring(c); return true; }
        for (int k = 0; k < 3; ++k) {
            int fx, fz;
            st_world(&st_rooms[k], -5, 0, &fx, &fz);
            if (st_rooms[k].exit && x == fx && z == fz && y == st_rooms[k].y) { st_trial_start(c, k); return true; }
        }
        if (item == I_BELL) { st_bell_place(c, x, y, z); return true; }
        if (world_get_block(x, y, z) == B_CRAFTING_TABLE) return false;
    }
    int b = 0;
    while (b < MC_BIOME_COUNT && (y >= 0 || item != ST_SIG_ITEM[b])) ++b;
    if (item != I_LOG && b == MC_BIOME_COUNT) return false;
    // A use on a block is often followed by a use in air in the same tick.
    if (st_used[c] != s_tick) {
        if (item == I_LOG) p->sneaking ? st_reissue(c) : st_log(c);
        else if (!ST_SIG_HEAL[b]) st_lead(c);
        else if (!wick_active(c) && !story_trial(c) && p->life.health < 20) {
            p->life.health = (uint8_t)(p->life.health + ST_SIG_HEAL[b] > 20 ? 20 : p->life.health + ST_SIG_HEAL[b]);
            stack_take(inventory_hand(&p->inv, inventory_hand(&p->inv, false)->item != item), 1);
            send_health(c);
            send_inventory(c);
        }
    }
    st_used[c] = s_tick;
    return true;
}

static bool story_trial(int c) {
    int u, v;
    return st_t.room >= 0 && st_inside(c, &st_rooms[st_t.room], &u, &v);
}
static bool story_peace(void) { return st_long != 0; }
static void story_finish(void) { if (!watch->ended && !st_watch) st_watch = 1; }

static void st_player_tick(int c, bool hint) {
    conn_t *p = &s_conn[c];
    int px = st_pq[c][0] >> 2, pz = st_pq[c][2] >> 2, i = st_island_at(px, pz);
    if (i != st_isl[c]) {
        st_isl[c] = (int8_t)i;
        st_arrive[c] = s_tick;
        if (i >= 0) watch->visited |= (uint16_t)(1u << i);
    }
    if (hint) {
        const char *what;
        int j = st_next(c, &what);
        if (j >= 0) st_say(-1, "\u00a77\u00a7o...something's missing... %s...", ST_DESC[g_world.islands[j].biome], "");
    }
    // After five minutes on an island, its unstruck outcrop hums within 12 blocks.
    if (i >= 0 && !watch->ritual) {
        const island_t *a = &g_world.islands[i];
        int k = st_flag_of(a->biome), ox = a->x + a->crop_x, oz = a->z + a->crop_z;
        if (k >= 0 && (a->crop_x | a->crop_z) && !(st_flags() >> k & 1) && s_tick - st_arrive[c] >= 6000 &&
            (px - ox) * (px - ox) + (pz - oz) * (pz - oz) <= 144)
            st_sound(c, SND_CHIME, ox * 4, st_pq[c][1], oz * 4, 1);
    }
    // Sneak and look at an island for two seconds to hear its name.
    if (st_sneak[c] >= 40 && st_sneak[c] < 60) {
        int yaw = ((int)p->yaw % 360 + 360) % 360, best = -1, be = 9;
        for (int j = 0; j < g_world.island_count; ++j) {
            int dx = g_world.islands[j].x - px, dz = g_world.islands[j].z - pz, e;
            if (j == i || dx * dx + dz * dz > 90000) continue;
            e = st_abs(st_yaw_to(dx, dz) - yaw);
            if (e > 180) e = 360 - e;
            if (e < be) { be = e; best = j; }
        }
        if (best >= 0) {
            const char *d = ST_DESC[g_world.islands[best].biome];
            snprintf(st_buf, sizeof st_buf, "\u00a7f%c%s.", d[0] - 32, d + 1);
            system_chat(c, st_buf);
        }
    }
    for (int k = 0; k < 3; ++k) if (st_rooms[k].exit && !st_lit(k)) st_approach(c, k);
}

static void story_tick(void) {
    for (int c = 0; c < MAX_CONNS; ++c) {
        const conn_t *p = &s_conn[c];
        double q[3] = {p->x, p->y, p->z}; // on_move bounds these, so quarters fit an int
        for (int a = 0; a < 3; ++a) {
            int v = (int)(q[a] * 4);
            st_pq[c][a] = v < -8000 ? -8000 : v > 8000 ? 8000 : v;
        }
    }
    if (st_dusk) {
        --st_dusk;
        s_time_offset += (12500 - st_day() + 24000) % 24000 / (st_dusk + 1);
        if (!(st_dusk & 1)) st_time(-1);
    }
    if (st_bell.on) {
        bool near = false;
        for (int c = 0; c < MAX_CONNS; ++c) near |= st_alive(c) && st_d2(c, st_bell.x, st_bell.y, st_bell.z) <= 6400;
        if (st_bell.wait) { if (!--st_bell.wait) st_commit(); }
        else if (near) st_bell.away = 0;
        else if (++st_bell.away >= 300) st_bell_reset("\u00a77The bell's count fades. Set it down again when you're ready.");
    }
    st_fire_tick();
    st_trial_tick();
    if (st_long && !--st_long) st_wick("okay. holding again");
    if (watch->asleep && !watch->ended && !st_watch && players_online()) st_watch = 1;
    if (st_watch == 1) {
        system_chat(-1, "\u00a77they're asleep. it's yours.");
        system_chat(-1, "\u00a77hold your breath. \u00a78(hold sneak)");
    }
    if (st_watch && (++st_watch > 600 || st_early >= 3)) st_dawn();
    bool rooms = watch->ritual && !watch->ended;
    if (rooms && st_bits(watch->boilers) == 1 && !(s_tick % 40)) st_vents();
    for (int k = 0; rooms && k < 3; ++k)          // smoke over each unlit boiler
        if (st_rooms[k].exit && !st_lit(k) && !((s_tick + k * 20) % 80))
            st_fx(PT_SMOKE, st_rooms[k].x * 4 + 2, (g_world.islands[st_rooms[k].island].top + 12) * 4,
                  st_rooms[k].z * 4 + 2, 0.3f, 6, 0.3f, 15);
    bool hint = !watch->ritual && s_tick - st_last_flag >= 18000;
    for (int c = 0; c < MAX_CONNS; ++c) {
        int held = st_sneak[c];
        st_sneak[c] = st_alive(c) && s_conn[c].sneaking ? (uint16_t)(held + (held < 65535)) : 0;
        if (!s_conn[c].in_world) continue;
        if (st_watch) st_watch_player(c, held);
        if ((s_tick + c) % 20) continue;
        st_player_tick(c, hint);
        if (hint) st_last_flag = s_tick;
        hint = false;
    }
}

#pragma GCC pop_options
