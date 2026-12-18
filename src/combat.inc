// Combat: player melee, damage to players and the network side of the shared
// entity table. mobs.inc and wick.inc own all AI, drops, projectiles, hit
// response and encounter rules. They write entities[] (position, yaw, pitch,
// flags, hp) and call the API in game_api.h; entity_sync mirrors the table to
// the clients that can see each entity, at most 10 times a second.
//
// Contract details:
// - entities[].flags uses EF_* (game.h). EF_ALT is read at spawn only.
// - Set hp to 0 before entity_remove to play the death animation. An entity
//   removed while a player's hit is being applied always plays it.
// - Positions are feet, 1/256 block. Hurtboxes are per kind (s_cb_kinds).
// - combat_damage: armor, 16 t ordinary i-frames (boss hits skip them and
//   don't start them), knockback at most once per 30 t, Anchor offhand zero
//   (half while wick_active). Returns true if the player died.
// - player_velocity is never gated: it is the scripted movement path.

// Test seams: tests and the demo build replace the encounter hooks.
#ifndef COMBAT_MOB_HIT
#define COMBAT_MOB_HIT mob_hit
#endif
#ifndef COMBAT_WICK_HIT
#define COMBAT_WICK_HIT wick_hit
#endif
#ifndef COMBAT_WICK_ACTIVE
#define COMBAT_WICK_ACTIVE wick_active
#endif

// Keep each path's frame small: firmware caps stack frames at 256 B.
#define S_ENTITY_EVENT       0x1E
#define S_MOVE_ENTITY_POS    0x2E
#define S_MOVE_ENTITY_ROT    0x31
#define S_SET_ENTITY_DATA    0x5C
#define S_SET_ENTITY_MOTION  0x5E
#define S_SET_EQUIPMENT      0x5F
// damage_type registry indices (sorted names; tests/test_combat.c checks them).
#define DAMAGE_MOB_ATTACK    28
#define DAMAGE_PLAYER_ATTACK 34

enum {
    CB_HIT_GAP = 12,        // ticks between a player's counted hits
    CB_IFRAMES = 16,        // ordinary damage immunity
    CB_KB_GAP = 30,         // ticks between knockbacks on one player
    CB_REACH = 896,         // 3.5 blocks, 1/256
    CB_SEE = 48 * FP,       // horizontal range to show an entity
    CB_KEEP = 56 * FP,      // hysteresis before hiding it again
    CB_DEATH_TICKS = 20,
    // Entity traffic per player: refill + burst + one packet of overshoot
    // stays under 4096 B in any second (worst case measured in tests).
    CB_RATE = 150,          // bytes per tick: 3000 B/s sustained
    CB_BURST = 900,
    CB_LOS_CELLS = 64
};

typedef struct {
    uint8_t type, alt;      // vanilla entity type ids
    uint8_t w, h;           // hurtbox, 1/16 block
    uint8_t flier;          // reported off ground
    const char *name;
} cb_kind_t;

static const cb_kind_t s_cb_kinds[] = {
    [ENT_NONE]     = {0},
    [ENT_WICK]     = {17, 17, 24, 48, 1, "Wick"},         // breeze, scale 2.5
    [ENT_DECKHAND] = {65, 148, 10, 31, 0, "a Deckhand"},  // husk, zombified piglin
    [ENT_CAULKER]  = {29, 29, 14, 43, 0, "a Caulker"},    // creaking
    [ENT_BOLTER]   = {62, 62, 22, 22, 0, "a Bolter"},     // hoglin
    [ENT_STOKER]   = {14, 14, 10, 29, 1, "a Stoker"},     // blaze
    [ENT_ALLAY]    = {2, 2, 16, 16, 1, "Wick"},           // allay, generous click box
    [ENT_POT]      = {15, 15, 16, 16, 1, "a pot"},        // block display
};
enum { CB_KINDS = sizeof s_cb_kinds / sizeof *s_cb_kinds };

typedef struct {
    int32_t eid;            // client identity of this slot, 0 if none
    int32_t x, y, z;        // last broadcast position
    uint8_t yaw, pitch, flags;
    uint8_t viewers;        // connections that have the entity
    uint8_t stale;          // viewers that missed a move and need a full sync
} cb_shadow_t;

typedef struct {
    int32_t eid;
    uint8_t viewers, ticks;  // ticks until removal
    bool death, announced;
} cb_dying_t;

typedef struct {
    int32_t eid;            // player identity this state belongs to
    uint32_t hit_ready, iframe_until, kb_ready, attack_tick;
    int32_t tokens;         // byte budget for entity traffic
    uint32_t bytes;         // total entity bytes sent (tests, /perf)
    uint32_t gear;          // hash of broadcast equipment
    int32_t tp;             // teleport id at the last equipment check
    uint8_t rem;            // armor-reduced damage carried, 1/256 HP
} cb_conn_t;

static cb_shadow_t s_cb_sent[ENTITY_CAP];
static cb_dying_t s_cb_dying[ENTITY_CAP + 2];
static cb_conn_t s_cb[MAX_CONNS];
static int s_cb_hitting = -1;   // slot whose hit is being applied
static int32_t s_cb_attacker;   // eid named by entity_hurt, 0 for none
static uint8_t s_cb_players;    // connections whose player entity is shown
_Static_assert(MAX_CONNS <= 8, "viewer masks are bytes");

static inline bool cb_after(uint32_t now, uint32_t t) { return (int32_t)(now - t) >= 0; }
static inline int32_t cb_fp(double v) { return (int32_t)floor(v * FP); }
static inline const cb_kind_t *cb_kind(int kind) {
    return &s_cb_kinds[(unsigned)kind < CB_KINDS ? kind : 0];
}

static bool cb_player(int c) {
    conn_t *p = &s_conn[c];
    return p->used && !p->closing && p->in_world && p->life.health;
}

static cb_conn_t *cb_conn(int c) {
    cb_conn_t *s = &s_cb[c];
    if (s->eid != s_conn[c].eid) *s = (cb_conn_t){ .eid = s_conn[c].eid, .tokens = CB_BURST };
    return s;
}

// Frame the packet in progress once and send it to every connection in mask.
static void cb_send(uint8_t mask) {
    const uint8_t *data; int n;
    if (!mask || !pk_frame(true, &data, &n)) return;
    for (int c = 0; c < MAX_CONNS; ++c) {
        conn_t *o = &s_conn[c];
        if (!(mask >> c & 1) || !o->used || o->closing || !o->in_world) continue;
#ifdef BARESKIES_TEST_COMMANDS
        if (perf.measuring) perf.bytes[c] += n;
#endif
        if (!net_send(c, data, n)) o->closing = true;
        cb_conn_t *s = cb_conn(c);
        s->tokens = s->tokens - n < -32768 ? -32768 : s->tokens - n;
        s->bytes += (uint32_t)n;
    }
}

// ---------------- geometry ----------------
static bool cb_clear(uint16_t s) {
    return replaceable(s) || (s >= FIRST_WATER_STATE && s <= LAST_WATER_STATE) ||
           (s >= FIRST_LADDER_STATE && s <= LAST_LADDER_STATE) ||
           (s >= FIRST_VINE_STATE && s <= LAST_VINE_STATE) || mining_time(s, 0) == 0;
}

// Voxel walk (Amanatides-Woo) in 1/256 units. Both end cells count, ties
// step x, then y, then z, and rays longer than 64 cells are blocked.
__attribute__((noinline)) static bool combat_los(int x, int y, int z, int tx, int ty, int tz) {
    int p[3] = {x, y, z}, d[3] = {tx - x, ty - y, tz - z};
    int cell[3], end[3] = {tx >> 8, ty >> 8, tz >> 8}, step[3];
    int64_t next[3], len[3];
    for (int i = 0; i < 3; ++i) {
        cell[i] = p[i] >> 8;
        step[i] = d[i] > 0 ? 1 : d[i] < 0 ? -1 : 0;
        len[i] = d[i] < 0 ? -(int64_t)d[i] : d[i];
        int64_t b = step[i] > 0 ? ((int64_t)(cell[i] + 1) << 8) - p[i] : p[i] - ((int64_t)cell[i] << 8);
        // Time to a boundary is next/len; an idle axis never steps.
        if (!step[i]) { next[i] = (int64_t)1 << 40; len[i] = 1; } else next[i] = b;
    }
    for (int n = 0; n < CB_LOS_CELLS; ++n) {
        if (cell[1] >= WORLD_MIN_Y && cell[1] < WORLD_MIN_Y + WORLD_HEIGHT &&
            !cb_clear(world_get_block(cell[0], cell[1], cell[2]))) return false;
        if (cell[0] == end[0] && cell[1] == end[1] && cell[2] == end[2]) return true;
        int a = 0;
        if (next[1] * len[a] < next[a] * len[1]) a = 1;
        if (next[2] * len[a] < next[a] * len[2]) a = 2;
        cell[a] += step[a];
        next[a] += 256;
    }
    return false;
}

static int32_t cb_clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }

// Nearest point of slot's hurtbox to (x, y, z), nudged inside so a box face
// on a block boundary doesn't test the neighbouring cell. Returns distance^2.
static int64_t cb_nearest(int slot, int32_t x, int32_t y, int32_t z, int32_t out[3]) {
    const entity_t *e = &entities[slot];
    const cb_kind_t *k = cb_kind(e->kind);
    int32_t hw = k->w * 8, h = k->h * 16, lo[3] = {e->x - hw, e->y, e->z - hw};
    int32_t hi[3] = {e->x + hw, e->y + h, e->z + hw}, at[3] = {x, y, z};
    int64_t d2 = 0;
    for (int i = 0; i < 3; ++i) {
        out[i] = cb_clamp(at[i], lo[i] + 2, hi[i] - 2);
        int64_t d = (int64_t)cb_clamp(at[i], lo[i], hi[i]) - at[i];
        d2 += d * d;
    }
    return d2;
}

// Degrees of atan2(y, x), within about 0.3 degrees.
static float cb_atan2(float y, float x) {
    float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
    if (ax == 0 && ay == 0) return 0;
    float t = ax > ay ? ay / ax : ax / ay;
    float a = 45.0f * t - t * (t - 1.0f) * (14.02f + 3.79f * t);
    if (ay > ax) a = 90.0f - a;
    if (x < 0) a = 180.0f - a;
    return y < 0 ? -a : a;
}

// ---------------- equipment, weapons and armor ----------------
static int cb_weapon(int item) {
    if (item == I_BLADE) return 9;
    static const uint8_t tier_damage[] = {1, 3, 4, 6, 7};
    for (unsigned i = 0; i < sizeof TOOL_INFO / sizeof *TOOL_INFO; ++i) {
        if (TOOL_INFO[i].item != item) continue;
        int d = tier_damage[TOOL_INFO[i].tier < 5 ? TOOL_INFO[i].tier : 0];
        switch (TOOL_INFO[i].kind) {
        case 5: return d;                     // sword
        case 2: return d - 1;                 // axe
        case 4: return 1;                     // hoe
        default: return d > 3 ? d - 2 : 2;    // pickaxe, shovel
        }
    }
    return 1;
}

// Vanilla armor points of an item worn in armor cell (0 head .. 3 feet).
static int cb_armor_points(int item, int cell, int *toughness, int *netherite) {
    if (item == 851) return cell == 0 ? 2 : 0;           // turtle helmet
    if (item < 913 || item > 936) return 0;              // leather .. netherite
    int m = (item - 913) / 4, piece = (item - 913) % 4;
    if (piece != cell) return 0;
    static const uint8_t points[6][4] = {
        {1, 3, 2, 1}, {2, 5, 4, 1}, {2, 6, 5, 2}, {3, 8, 6, 3}, {2, 5, 3, 1}, {3, 8, 6, 3}
    };
    *toughness += m == 3 ? 2 : m == 5 ? 3 : 0;
    *netherite += m == 5;
    return points[m][piece];
}

static int cb_armor(int c, int *toughness, int *netherite) {
    int armor = 0;
    *toughness = *netherite = 0;
    for (int i = 0; i < 4; ++i) {
        stack_t s = s_conn[c].inv.s[INV_ARMOR + i];
        if (s.count) armor += cb_armor_points(s.item, i, toughness, netherite);
    }
    return armor;
}

// CombatRules.getDamageAfterAbsorb in 1/256 HP, carrying fractions per player.
static int cb_absorb(int c, int hp) {
    int toughness, netherite, armor = cb_armor(c, &toughness, &netherite);
    if (!armor || hp <= 0) return hp;
    int32_t eff = armor * 256 - 4 * hp * 256 / (8 + toughness);
    eff = cb_clamp(eff, armor * 256 / 5, 20 * 256);
    int32_t total = hp * (25 * 256 - eff) / 25 + s_cb[c].rem;
    s_cb[c].rem = (uint8_t)(total & 255);
    return total >> 8;
}

static void cb_write_stack(wbuf_t *w, const stack_t *s) {
    write_stack(w, s->count ? *s : (stack_t){0});
}

// Held items and armor of every shown player, to everyone else, on change.
static void cb_sync_gear(void) {
    uint8_t shown = 0;
    for (int c = 0; c < MAX_CONNS; ++c) if (cb_player(c)) shown |= (uint8_t)(1 << c);
    // A new viewer or a respawned (re-added) player entity: resend everything.
    bool fresh = (shown & ~s_cb_players) != 0;
    s_cb_players = shown;
    for (int c = 0; c < MAX_CONNS; ++c) {
        if (!(shown >> c & 1)) continue;
        cb_conn_t *s = cb_conn(c);
        if (s->tp != s_conn[c].tp_id) { s->tp = s_conn[c].tp_id; fresh = true; }
    }
    for (int c = 0; c < MAX_CONNS; ++c) {
        if (!(shown >> c & 1)) continue;
        inventory_t *inv = &s_conn[c].inv;
        const stack_t *gear[6] = {
            inventory_hand(inv, false), inventory_hand(inv, true), &inv->s[INV_ARMOR + 3],
            &inv->s[INV_ARMOR + 2], &inv->s[INV_ARMOR + 1], &inv->s[INV_ARMOR]
        };
        uint32_t h = 2166136261u;
        for (int i = 0; i < 6; ++i) h = (h ^ (gear[i]->count ? gear[i]->item : 0)) * 16777619u;
        cb_conn_t *s = cb_conn(c);
        if (!fresh && h == s->gear) continue;
        s->gear = h;
        wbuf_t *w = pk(S_SET_EQUIPMENT);
        wb_varint(w, s_conn[c].eid);
        for (int i = 0; i < 6; ++i) {
            wb_u8(w, (uint8_t)(i | (i < 5 ? 0x80 : 0)));
            cb_write_stack(w, gear[i]);
        }
        cb_send(shown & (uint8_t)~(1 << c));
    }
}

// ---------------- entity packets ----------------
static void cb_meta_byte(wbuf_t *w, int index, int v) { wb_u8(w, index); wb_varint(w, 0); wb_u8(w, v); }
static void cb_meta_bool(wbuf_t *w, int index, bool v) { wb_u8(w, index); wb_varint(w, 8); wb_bool(w, v); }

// Metadata derived from flags. At spawn only non-default values are written.
// Returns false if there is nothing to send.
static bool cb_write_meta(int slot, bool spawn) {
    static const uint8_t poses[8] = {0, 15, 16, 17, 6, 13, 14, 2};
    const entity_t *e = &entities[slot];
    int f = e->flags;
    wbuf_t *w = pk(S_SET_ENTITY_DATA);
    wb_varint(w, e->eid);
    int start = w->len;
    int shared = (f & EF_FIRE ? 0x01 : 0) | (f & EF_INVISIBLE ? 0x20 : 0) | (f & EF_GLOW ? 0x40 : 0);
    if (shared || !spawn) cb_meta_byte(w, 0, shared);
    if ((f & EF_POSE) || !spawn) {
        wb_u8(w, 6); wb_varint(w, 21); wb_varint(w, poses[(f & EF_POSE) >> 4]);
    }
    bool aggro = f & EF_AGGRO;
    switch (e->kind) {
    case ENT_POT:
        if (spawn) {
            wb_u8(w, 10); wb_varint(w, 1); wb_varint(w, 2);           // interpolate moves over 2 t
            wb_u8(w, 11); wb_varint(w, 33);                          // translation: centre the block
            wb_f32(w, -0.5f); wb_f32(w, 0); wb_f32(w, -0.5f);
            wb_u8(w, 23); wb_varint(w, 14); wb_varint(w, 8182);      // cauldron
        }
        break;
    case ENT_CAULKER: if (aggro || !spawn) cb_meta_bool(w, 17, aggro); break;   // is_active
    case ENT_ALLAY: if (aggro || !spawn) cb_meta_bool(w, 16, aggro); break;     // dancing
    case ENT_BOLTER:
        if (spawn) cb_meta_bool(w, 17, true);                        // no zombification shake
        if (aggro || !spawn) cb_meta_byte(w, 15, aggro ? 4 : 0);
        break;
    case ENT_STOKER:
        if ((f & EF_FIRE) || !spawn) cb_meta_byte(w, 16, f & EF_FIRE ? 1 : 0);   // charged
        if (aggro || !spawn) cb_meta_byte(w, 15, aggro ? 4 : 0);
        break;
    default: if (aggro || !spawn) cb_meta_byte(w, 15, aggro ? 4 : 0); break;   // arms up
    }
    wb_u8(w, 0xFF);
    return w->len > start + 1;
}

static void cb_spawn(int slot, uint8_t mask) {
    const entity_t *e = &entities[slot];
    const cb_kind_t *k = cb_kind(e->kind);
    wbuf_t *w = pk(S_ADD_ENTITY);
    wb_varint(w, e->eid);
    uint8_t uuid[16] = {0xB5, 0xA1, 0x1E, 0x5C, 0, 0, 0x40, 0, 0x80};
    uuid[12] = (uint8_t)(e->eid >> 24); uuid[13] = (uint8_t)(e->eid >> 16);
    uuid[14] = (uint8_t)(e->eid >> 8); uuid[15] = (uint8_t)e->eid;
    wb_bytes(w, uuid, 16);
    wb_varint(w, e->kind == ENT_DECKHAND && (e->flags & EF_ALT) ? k->alt : k->type);
    wb_f64(w, e->x / (double)FP); wb_f64(w, e->y / (double)FP); wb_f64(w, e->z / (double)FP);
    wb_u8(w, e->pitch); wb_u8(w, e->yaw); wb_u8(w, e->yaw);
    wb_varint(w, 0);
    wb_u16(w, 0); wb_u16(w, 0); wb_u16(w, 0);
    cb_send(mask);
    if (cb_write_meta(slot, true)) cb_send(mask);
    if (e->kind == ENT_WICK) {
        w = pk(S_UPDATE_ATTRIBUTES);
        wb_varint(w, e->eid);
        wb_varint(w, 1);
        wb_varint(w, 25);              // minecraft:scale
        wb_f64(w, 2.5);
        wb_varint(w, 0);
        cb_send(mask);
    }
}

static void cb_remove_now(int32_t eid, uint8_t mask) {
    wbuf_t *w = pk(S_REMOVE_ENTITIES);
    wb_varint(w, 1);
    wb_varint(w, eid);
    cb_send(mask);
}

static void cb_event(int32_t eid, int status, uint8_t mask) {
    wbuf_t *w = pk(S_ENTITY_EVENT);
    wb_i32(w, eid);
    wb_u8(w, (uint8_t)status);
    cb_send(mask);
}

static void cb_queue_remove(int32_t eid, uint8_t viewers, bool death) {
    if (!eid || !viewers) return;
    for (int i = 0; i < ENTITY_CAP + 2; ++i) {
        cb_dying_t *d = &s_cb_dying[i];
        if (d->eid) continue;
        *d = (cb_dying_t){eid, viewers, death ? CB_DEATH_TICKS : 0, death, false};
        return;
    }
    cb_remove_now(eid, viewers);   // queue full: skip the animation
}

static void cb_flush_dying(void) {
    for (int i = 0; i < ENTITY_CAP + 2; ++i) {
        cb_dying_t *d = &s_cb_dying[i];
        if (!d->eid) continue;
        if (d->death && !d->announced) { cb_event(d->eid, 3, d->viewers); d->announced = true; }
        if (d->ticks) { --d->ticks; continue; }
        if (d->death) cb_event(d->eid, 60, d->viewers);   // poof
        cb_remove_now(d->eid, d->viewers);
        d->eid = 0;
    }
}

static void cb_move(int slot, uint8_t mask, bool moved, bool turned) {
    const entity_t *e = &entities[slot];
    const cb_shadow_t *s = &s_cb_sent[slot];
    bool ground = !cb_kind(e->kind)->flier;
    int32_t dx = e->x - s->x, dy = e->y - s->y, dz = e->z - s->z;
    wbuf_t *w;
    if (moved) {
        w = pk(turned ? S_MOVE_ENTITY_POSROT : S_MOVE_ENTITY_POS);
        wb_varint(w, e->eid);
        wb_u16(w, (uint16_t)(int16_t)(dx * 16));
        wb_u16(w, (uint16_t)(int16_t)(dy * 16));
        wb_u16(w, (uint16_t)(int16_t)(dz * 16));
    } else {
        w = pk(S_MOVE_ENTITY_ROT);
        wb_varint(w, e->eid);
    }
    if (turned || !moved) { wb_u8(w, e->yaw); wb_u8(w, e->pitch); }
    wb_bool(w, ground);
    cb_send(mask);
    if (turned && e->yaw != s->yaw && e->kind != ENT_POT) {
        w = pk(S_ROTATE_HEAD);
        wb_varint(w, e->eid);
        wb_u8(w, e->yaw);
        cb_send(mask);
    }
}

static void cb_teleport(int slot, uint8_t mask) {
    const entity_t *e = &entities[slot];
    wbuf_t *w = pk(S_ENTITY_POS_SYNC);
    wb_varint(w, e->eid);
    wb_f64(w, e->x / (double)FP); wb_f64(w, e->y / (double)FP); wb_f64(w, e->z / (double)FP);
    wb_f64(w, 0); wb_f64(w, 0); wb_f64(w, 0);
    wb_f32(w, e->yaw * (360.0f / 256)); wb_f32(w, e->pitch * (360.0f / 256));
    wb_bool(w, !cb_kind(e->kind)->flier);
    cb_send(mask);
    if (e->kind != ENT_POT) {
        w = pk(S_ROTATE_HEAD);
        wb_varint(w, e->eid);
        wb_u8(w, e->yaw);
        cb_send(mask);
    }
}

// Should connection c show entity e? Showing needs the entity's chunk on the
// client; hiding happens only beyond CB_KEEP so refreshes and edges don't flicker.
static bool cb_visible(int c, const entity_t *e, bool shown) {
    if (!cb_player(c)) return false;
    conn_t *p = &s_conn[c];
    int64_t dx = (int64_t)e->x - cb_fp(p->x), dz = (int64_t)e->z - cb_fp(p->z);
    int64_t r = shown ? CB_KEEP : CB_SEE;
    if (dx * dx + dz * dz > r * r) return false;
    int cx = (e->x >> 12) - p->ccx, cz = (e->z >> 12) - p->ccz;
    if (cx < -VIEW_RADIUS || cx > VIEW_RADIUS || cz < -VIEW_RADIUS || cz > VIEW_RADIUS) return false;
    return shown || win_get(p, win_idx(cx, cz));
}

__attribute__((noinline)) static void cb_sync_slot(int slot) {
    entity_t *e = &entities[slot];
    cb_shadow_t *s = &s_cb_sent[slot];
    if (s->eid && (s->eid != e->eid || !e->kind)) {   // replaced without entity_remove
        cb_remove_now(s->eid, s->viewers);
        *s = (cb_shadow_t){0};
    }
    if (!e->kind || !e->eid) return;
    if (!s->eid) *s = (cb_shadow_t){e->eid, e->x, e->y, e->z, e->yaw, e->pitch, e->flags, 0, 0};
    uint8_t add = 0, drop = 0;
    for (int c = 0; c < MAX_CONNS; ++c) {
        bool shown = s->viewers >> c & 1, vis = cb_visible(c, e, shown);
        if (vis && !shown) add |= (uint8_t)(1 << c);
        if (!vis && shown) drop |= (uint8_t)(1 << c);
    }
    if (drop) {
        // Only connections still in the world need the packet.
        uint8_t live = 0;
        for (int c = 0; c < MAX_CONNS; ++c) if ((drop >> c & 1) && s_conn[c].in_world) live |= (uint8_t)(1 << c);
        cb_remove_now(e->eid, live);
        s->viewers &= (uint8_t)~drop;
        s->stale &= (uint8_t)~drop;
    }
    if (e->flags != s->flags) {
        if (cb_write_meta(slot, false)) cb_send(s->viewers);
        s->flags = e->flags;
    }
    bool moved = e->x != s->x || e->y != s->y || e->z != s->z;
    bool turned = e->yaw != s->yaw || e->pitch != s->pitch;
    bool near = (uint32_t)(e->x - s->x + 2047) < 4095 && (uint32_t)(e->y - s->y + 2047) < 4095 &&
                (uint32_t)(e->z - s->z + 2047) < 4095;
    uint8_t rel = 0, full = 0;
    for (int c = 0; c < MAX_CONNS; ++c) {
        if (!(s->viewers >> c & 1)) continue;
        uint8_t bit = (uint8_t)(1 << c);
        bool ready = cb_conn(c)->tokens > 0;
        if (!ready) { if (moved || turned) s->stale |= bit; continue; }
        if (s->stale & bit) full |= bit;
        else if (moved || turned) (near ? &rel : &full)[0] |= bit;
    }
    if (rel) cb_move(slot, rel, moved, turned);
    if (full) cb_teleport(slot, full);
    s->stale &= (uint8_t)~full;
    s->x = e->x; s->y = e->y; s->z = e->z; s->yaw = e->yaw; s->pitch = e->pitch;
    if (add) {
        cb_spawn(slot, add);
        s->viewers |= add;
        s->stale &= (uint8_t)~add;
    }
}

// ---------------- API ----------------
static void combat_init(void) {
    memset(entities, 0, sizeof entities);
    memset(s_cb_sent, 0, sizeof s_cb_sent);
    memset(s_cb_dying, 0, sizeof s_cb_dying);
    memset(s_cb, 0, sizeof s_cb);
    s_cb_hitting = -1;
    s_cb_attacker = 0;
    s_cb_players = 0;
}

static void combat_leave(int c) {
    uint8_t keep = (uint8_t)~(1 << c);
    for (int i = 0; i < ENTITY_CAP; ++i) { s_cb_sent[i].viewers &= keep; s_cb_sent[i].stale &= keep; }
    for (int i = 0; i < ENTITY_CAP + 2; ++i) s_cb_dying[i].viewers &= keep;
    s_cb_players &= keep;
    s_cb[c] = (cb_conn_t){0};
}

static void combat_tick(void) {
    for (int c = 0; c < MAX_CONNS; ++c) {
        if (!s_conn[c].in_world) continue;
        cb_conn_t *s = cb_conn(c);
        s->tokens = s->tokens + CB_RATE > CB_BURST ? CB_BURST : s->tokens + CB_RATE;
    }
}

static void entity_sync(void) {
    cb_flush_dying();
    if (s_tick & 1) return;           // 10 Hz
    for (int slot = 0; slot < ENTITY_CAP; ++slot) cb_sync_slot(slot);
    cb_sync_gear();
}

static void entity_remove(int slot) {
    if ((unsigned)slot >= ENTITY_CAP) return;
    cb_shadow_t *s = &s_cb_sent[slot];
    entity_t *e = &entities[slot];
    if (s->eid && s->eid == e->eid)
        cb_queue_remove(s->eid, s->viewers, slot == s_cb_hitting || (e->kind && !e->hp));
    if (s->eid == e->eid) *s = (cb_shadow_t){0};
    *e = (entity_t){0};
}

static void entity_spawn(int slot, int kind, int x, int y, int z, int hp) {
    if ((unsigned)slot >= ENTITY_CAP || (unsigned)kind >= CB_KINDS || !kind) return;
    entities[slot] = (entity_t){x, y, z, s_next_eid++, (uint16_t)hp, (uint16_t)hp, (uint8_t)kind, 0, 0, 0};
}

// Hurt flash and sound for viewers, attributed to the player hitting it.
static void entity_hurt(int slot) {
    if ((unsigned)slot >= ENTITY_CAP || !entities[slot].kind) return;
    wbuf_t *w = pk(S_DAMAGE_EVENT);
    wb_varint(w, entities[slot].eid);
    wb_varint(w, s_cb_attacker ? DAMAGE_PLAYER_ATTACK : DAMAGE_GENERIC);
    wb_varint(w, s_cb_attacker ? s_cb_attacker + 1 : 0);
    wb_varint(w, s_cb_attacker ? s_cb_attacker + 1 : 0);
    wb_bool(w, false);
    cb_send(s_cb_sent[slot].eid == entities[slot].eid ? s_cb_sent[slot].viewers : 0);
}

static void player_velocity(int c, int vx, int vy, int vz) {
    if ((unsigned)c >= MAX_CONNS || !cb_player(c)) return;
    wbuf_t *w = pk(S_SET_ENTITY_MOTION);
    wb_varint(w, s_conn[c].eid);
    int v[3] = {vx, vy, vz};
    for (int i = 0; i < 3; ++i)            // 1/256 to 1/8000 block per tick
        wb_u16(w, (uint16_t)(int16_t)cb_clamp((int32_t)((int64_t)v[i] * 125 / 4), -32767, 32767));
    cb_send((uint8_t)(1 << c));
}

__attribute__((noinline)) static bool combat_damage(int c, damage_t hit) {
    if ((unsigned)c >= MAX_CONNS || !cb_player(c) || s_conn[c].gamemode || hit.hp <= 0) return false;
    conn_t *p = &s_conn[c];
    cb_conn_t *s = cb_conn(c);
    if (!hit.boss) {
        if (!cb_after(s_tick, s->iframe_until)) return false;
        s->iframe_until = s_tick + CB_IFRAMES;
    }
    const entity_t *src = (unsigned)hit.source < ENTITY_CAP && entities[hit.source].kind ? &entities[hit.source] : NULL;
    int amount = cb_absorb(c, hit.hp);
    s_hurt_by = src ? src->eid : 0;
    s_hurt_killer = src ? cb_kind(src->kind)->name : NULL;
    s_hurt_yaw = src ? cb_atan2((float)(src->z - cb_fp(p->z)), (float)(src->x - cb_fp(p->x))) - p->yaw : 0;
    bool died = false;
    if (amount > 0) died = hurt(c, amount, (damage_source_t)(src ? DAMAGE_MOB_ATTACK : DAMAGE_GENERIC));
    else {
        // Armor took it all: still flash and play the hurt sound.
        wbuf_t *w = pk(S_DAMAGE_EVENT);
        wb_varint(w, p->eid);
        wb_varint(w, src ? DAMAGE_MOB_ATTACK : DAMAGE_GENERIC);
        wb_varint(w, s_hurt_by ? s_hurt_by + 1 : 0);
        wb_varint(w, s_hurt_by ? s_hurt_by + 1 : 0);
        wb_bool(w, false);
        pk_broadcast(-1);
    }
    s_hurt_by = 0; s_hurt_killer = NULL; s_hurt_yaw = 0;
    if (died || !(hit.vx | hit.vy | hit.vz) || !cb_after(s_tick, s->kb_ready)) return died;
    int toughness, netherite, scale = 10;
    cb_armor(c, &toughness, &netherite);
    scale -= netherite;
    if (inventory_hand(&p->inv, true)->item == I_ANCHOR && inventory_hand(&p->inv, true)->count)
        scale = COMBAT_WICK_ACTIVE(c) ? scale / 2 : 0;
    if (!scale) return false;
    s->kb_ready = s_tick + CB_KB_GAP;
    player_velocity(c, hit.vx * scale / 10, hit.vy * scale / 10, hit.vz * scale / 10);
    return false;
}

__attribute__((noinline)) static void combat_interact(int c, rbuf_t *r) {
    int32_t target = rb_varint(r);
    int type = rb_varint(r), hand = 0;
    if (type == 2) { rb_f32(r); rb_f32(r); rb_f32(r); }
    if (type == 0 || type == 2) hand = rb_varint(r);
    rb_bool(r);                              // sneaking: the input packet owns it
    conn_t *p = &s_conn[c];
    if (r->err || r->pos != r->len || (unsigned)type > 2 || (unsigned)hand > 1 || !cb_player(c)) return;
    int slot = -1;
    for (int i = 0; i < ENTITY_CAP && slot < 0; ++i)
        if (entities[i].kind && entities[i].eid == target) slot = i;
    // Only entities this client was shown. Players can't be attacked.
    if (slot < 0 || s_cb_sent[slot].eid != target || !(s_cb_sent[slot].viewers >> c & 1) || p->awaiting_tp) return;
    cb_conn_t *s = cb_conn(c);
    if (type == 1) p->swung_at = s_tick;     // a main-hand attack is a swing too
    p->active_at = s_tick;
    if (s->attack_tick == s_tick + 1) return; // one entity request per tick
    s->attack_tick = s_tick + 1;
    int32_t eye[3] = {cb_fp(p->x), cb_fp(p->y + (p->sneaking ? 1.27 : 1.62)), cb_fp(p->z)}, at[3];
    if (cb_nearest(slot, eye[0], eye[1], eye[2], at) > (int64_t)CB_REACH * CB_REACH ||
        !combat_los(eye[0], eye[1], eye[2], at[0], at[1], at[2])) return;
    if (type != 1) {
        // A click on the Allay with an item in hand is all the client sends.
        if (type == 0 && entities[slot].kind == ENT_ALLAY && inventory_hand(&p->inv, hand)->count)
            game_use(c, hand, 0, -1, 0);
        return;
    }
    if (!cb_after(s_tick, s->hit_ready)) return;
    int damage = cb_weapon(inventory_hand(&p->inv, false)->count ? inventory_hand(&p->inv, false)->item : 0);
    bool crit = !p->life.grounded && p->y < p->life.peak && slot;   // falling; Wick has its own rule
    if (crit) damage = damage * 3 / 2;
    int32_t eid = entities[slot].eid;
    uint8_t viewers = s_cb_sent[slot].viewers;
    s_cb_hitting = slot;
    bool counted = slot ? COMBAT_MOB_HIT(slot, c, damage) : COMBAT_WICK_HIT(c, damage);
    s_cb_hitting = -1;
    if (!counted) return;
    s->hit_ready = s_tick + CB_HIT_GAP;
    if (crit) {
        wbuf_t *w = pk(S_ANIMATE);
        wb_varint(w, eid);
        wb_u8(w, 4);                         // critical hit particles
        cb_send(viewers);
    }
    if (entities[slot].kind && entities[slot].eid == eid) {
        s_cb_attacker = p->eid;
        entity_hurt(slot);
        s_cb_attacker = 0;
    }
}
