// The Hook uses the short-teleport fallback. The client supplies a direction,
// never a destination. All stored points are blocks of *support*, not feet.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif

typedef struct { int16_t x, y, z; } ledge_t;
typedef struct {
    ledge_t back, goal;
    uint8_t gasp, ride, cue, regen;
    uint8_t airborne:1, measured:1, gust:6;
} flight_t;
static flight_t travel[MAX_CONNS];

// Slot reuse, dying and swapping hands must not reset cooldowns. Keep these
// running even while disconnected. Don't evict a live timer under name churn.
typedef struct {
    char name[17];
    uint8_t hook, gust;
    uint16_t soup;
} travel_cd_t;
static travel_cd_t travel_cd[SAVE_PLAYERS];
_Static_assert(sizeof travel + sizeof travel_cd <= 512, "travel RAM budget");

static travel_cd_t *travel_clock(const char *name) {
    travel_cd_t *free_slot = NULL;
    for (travel_cd_t *t = travel_cd; t < travel_cd + SAVE_PLAYERS; ++t) {
        if (!strcmp(t->name, name)) return t;
        if (!(t->hook | t->gust | t->soup)) free_slot = t;
    }
    if (free_slot) strcpy(free_slot->name, name);
    return free_slot;
}

static void travel_leave(int c) { travel[c] = (flight_t){0}; }

static bool travel_solid(int x, int y, int z) {
    int b = world_get_block(x,y,z);
    return !replaceable(b) && !cushions_fall(b) && !(b >= B_DANDELION && b <= B_RED_MUSHROOM)
        && b != B_PINK_PETALS && b != B_GLOW_LICHEN && b != B_HANGING_ROOTS
        && b != B_CRIMSON_ROOTS && b != B_WARPED_ROOTS;
}

static bool travel_clear(ledge_t a) {
    return a.y > 0 && a.y < WORLD_HEIGHT-2 && !travel_solid(a.x,a.y+1,a.z)
        && !travel_solid(a.x,a.y+2,a.z);
}

static bool travel_safe(ledge_t a) {
    return travel_clear(a) && travel_solid(a.x,a.y,a.z)
        && !wick_protected(a.x,a.y,a.z) && !story_protected(a.x,a.y,a.z);
}

static void travel_to(int c, ledge_t a) {
    conn_t *p = &s_conn[c];
    teleport(c, a.x + 0.5, a.y + 1, a.z + 0.5, p->yaw, p->pitch);
    p->life.safe_fall = false; // an actual landing consumes the free fall
}

static bool travel_locked(int c) {
    conn_t *p = &s_conn[c];
    return !p->in_world || !p->life.health || p->awaiting_tp || p->closing ||
        wick_active(c) || story_trial(c) ||
        !(fabs(p->x) < WORLD_LIMIT && fabs(p->z) < WORLD_LIMIT && p->y >= VOID_Y && p->y < WORLD_HEIGHT) ||
        wick_protected(floor(p->x),floor(p->y)-1,floor(p->z));
}

// Quarter wave in half steps, indexed by the protocol's byte angles.
static int travel_sin(int angle) {
    static const uint8_t wave[] = {
        0,3,6,9,13,16,19,22,25,28,31,34,37,40,43,46,
        49,52,55,58,60,63,66,68,71,74,76,79,81,84,86,88,
        91,93,95,97,99,101,103,105,106,108,110,111,113,114,116,117,
        118,119,121,122,122,123,124,125,126,126,127,127,127,128,128,128,
        128
    };
    int i = angle & 63;
    int s = 2*wave[angle & 64 ? 64-i : i];
    return angle & 128 ? -s : s;
}

static void travel_sound(int c, float pitch) {
    conn_t *p = &s_conn[c];
    wbuf_t *w = pk(0x6e);
    wb_varint(w,190); // minecraft:entity.breeze.inhale, registry id + 1
    wb_varint(w,0);
    wb_i32(w,p->x*8); wb_i32(w,p->y*8); wb_i32(w,p->z*8);
    wb_f32(w,1); wb_f32(w,pitch); wb_i64(w,0);
    pk_send(c);
}

// Never start the drop over an island, in a tunnel, or into an edited shaft.
static bool travel_hitch(int c, ledge_t from, ledge_t to) {
    story_t *s = &g_game.story;
    if (s->hitch || !(s->voices & (s->voices-1)) || s->ritual || !from.y) return false;
    ledge_t mid = {(from.x+to.x)>>1, from.y, (from.z+to.z)>>1};
    if (mid.y < 32 || (from.x-to.x)*(from.x-to.x)+(from.z-to.z)*(from.z-to.z) < 25 ||
        world_surface_y(mid.x,mid.z) >= 0 || !travel_safe(to)) return false;
    for (int i = 0; i <= 24; ++i)
        if (travel_solid(mid.x,mid.y+2-i,mid.z)) return false;
    s->hitch = 1;
    persist_mark_dirty();
    wb_text(pk(0x6b),"the islands dropped");
    pk_send(c);
    travel_to(c,mid);
    travel[c].back = from;
    travel[c].goal = to;
    travel[c].gasp = 24;
    s_conn[c].life.safe_fall = true;
    player_velocity(c,0,-46,0);
    return true;
}

static bool travel_near(ledge_t a, int x, int y, int z) {
    return (unsigned)(a.x-x+1) <= 2 && (unsigned)(a.z-z+1) <= 2 &&
           (unsigned)(a.y-y+1) <= 2;
}

static void travel_pot_home(void) {
    entity_remove(9);
    entity_spawn(9,ENT_POT,(g_world.spawn_x+1)*FP+128,g_world.spawn_y*FP,
                 g_world.spawn_z*FP+128,1);
}

static bool travel_rescue(int c, ledge_t at) {
    entity_t *pot = &entities[9];
    if (pot->kind == ENT_POT && travel_near(at,pot->x>>8,pot->y>>8,pot->z>>8)) {
        if (!g_game.story.pot) {
            g_game.story.pot = 1;
            persist_mark_dirty();
            travel_pot_home();
            system_chat(-1,"The cook's pot is safe.");
        } else if (g_game.story.ended) system_chat(c,"...thank you...");
        return true;
    }
    for (int j = 0; j < MAX_CONNS; ++j) {
        conn_t *q = &s_conn[j];
        if (j == c || !q->sneaking || travel[j].gasp || travel_locked(j)) continue;
        ledge_t back = travel[c].back;
        if (travel_near(at,floor(q->x),floor(q->y),floor(q->z)) &&
            s_conn[c].life.grounded && travel_safe(back) && travel_near(back,
                floor(s_conn[c].x),floor(s_conn[c].y)-1,floor(s_conn[c].z)) &&
            combat_los(back.x*FP+128,back.y*FP+640,back.z*FP+128,
                       q->x*FP,q->y*FP+FP,q->z*FP)) {
            travel_to(j,back);
            return true;
        }
    }
    return false;
}

static void travel_hook(int c, int range, bool sky) {
    conn_t *p = &s_conn[c];
    flight_t *f = &travel[c];
    bool arena = wick_active(c);
    if (arena) range = 6; // supported short pull, Wick owns the encounter cooldown
    int yaw = angle_byte(p->yaw + 0.703125f), pitch = angle_byte(p->pitch + 0.703125f);
    int flat = travel_sin(pitch+64);
    int dx = -travel_sin(yaw)*flat/FP, dz = travel_sin(yaw+64)*flat/FP;
    int dy = -travel_sin(pitch);
    int x = p->x*FP, y = p->y*FP + (p->sneaking ? 325 : 415), z = p->z*FP;
    ledge_t prev = {x>>8,y>>8,z>>8};
    for (int i = 1; i <= 2*range; ++i) {
        ledge_t a = {(x*2+i*dx)>>9,(y*2+i*dy)>>9,(z*2+i*dz)>>9};
        if (a.x == prev.x && a.y == prev.y && a.z == prev.z) continue;
        if (!arena && (wick_protected(a.x,a.y,a.z) || story_protected(a.x,a.y,a.z))) return;
        if (travel_solid(a.x,a.y,a.z)) {
            ledge_t dest = a;
            if (arena) {
                // Snap to the floor immediately before a pillar, never its top.
                dest.y = 223;
                if (a.y > 223) { dest.x = prev.x; dest.z = prev.z; }
                if (!travel_clear(dest) || !travel_solid(dest.x,223,dest.z) ||
                    !wick_hook(c,a.x,a.y,a.z)) return;
            } else {
                if (prev.y < a.y || !travel_safe(a)) {
                    dest = prev;
                    dest.y -= 2; // cling to the near face, just below eye level
                    if (!travel_clear(dest) || wick_protected(dest.x,dest.y,dest.z) ||
                        story_protected(dest.x,dest.y,dest.z)) return;
                    ledge_t back = f->back;
                    travel_to(c,dest);
                    f->back = back;
                    p->life.safe_fall = true;
                    return;
                }
                if (travel_hitch(c,f->back,a)) return;
            }
            travel_to(c,dest);
            return;
        }
        if (!arena && travel_rescue(c,a)) return;
        prev = a;
    }
    if (!arena && sky && !p->life.grounded && travel_safe(f->back)) travel_to(c,f->back);
}

static bool travel_use(int c, int hand, int item, int x, int y, int z) {
    conn_t *p = &s_conn[c];
    if (item != I_SOUP && item != I_GUST && item != I_ANCHOR &&
        item != I_HOOK && item != I_LONG_HOOK) return false;
    stack_t *held = inventory_hand(&p->inv,hand);
    if (!held->count || held->item != item || !p->life.health || p->awaiting_tp ||
        travel[c].gasp || p->closing) return true;
    travel_cd_t *cd = travel_clock(p->name);
    if (!cd) return true;
    if (item == I_SOUP) {
        if (!cd->soup && (p->life.health < 20 || p->food < 20) && wick_consume_soup(c)) {
            cd->soup = 400;
            stack_take(held,1);
            p->life.health = p->life.health > 12 ? 20 : p->life.health + 8;
            p->food = 20;
            send_health(c);
        }
        send_inventory(c);
    } else if (item == I_ANCHOR || item == I_GUST) {
        // Both vanilla models predict consumption or placement.
        send_inventory(c);
        if (item == I_GUST && hand == 1 && !cd->gust && !travel_locked(c)) {
            cd->gust = 80;
            // Use normal gravity for the entire arc, even if an inhale
            // starts or ends at the apex. Otherwise Gust can launch 50 up.
            travel[c].gust = 36;
            travel[c].ride = 0;
            if (p->light) { p->light = false; send_attributes(c); }
            p->life.safe_fall = true;
            player_velocity(c,0,325,0);
        }
    } else if (!cd->hook && !story_trial(c) &&
               (!travel_locked(c) || (wick_active(c) && p->y >= 224 && p->y <= 232 &&
                fabs(p->x) < WORLD_LIMIT && fabs(p->z) < WORLD_LIMIT))) {
        cd->hook = item == I_LONG_HOOK ? 10 : 20;
        travel_hook(c,item == I_LONG_HOOK ? 28 : 20,y == -1);
    }
    return true;
}

// Measure along the player's heading only near an edge. A Ride needs an
// actual void crossing, a reachable lip and two clear blocks over it.
static void travel_coast(int c, bool launch, bool grace) {
    conn_t *p = &s_conn[c];
    flight_t *f = &travel[c];
    story_t *s = &g_game.story;
    ledge_t a = f->back;
    f->measured = false;
    int yaw = angle_byte(p->yaw), dx = -travel_sin(yaw), dz = travel_sin(yaw+64);
    for (int i = 3; i <= 25; ++i) {
        a.x = f->back.x + ((dx*i+128)>>8);
        a.z = f->back.z + ((dz*i+128)>>8);
        a.y = world_surface_y(a.x,a.z);
        if (i == 3 && a.y >= 0) return;
        if (!launch && i == 6 && a.y < 0 && !s->pot && !entities[9].kind &&
            !s->ritual && (s->gear & (G_HOOK | G_LONG))) {
            entity_spawn(9,ENT_POT,a.x*FP+128,(f->back.y+4)*FP,a.z*FP+128,1);
            system_chat(c,"The pot! Hook it!");
        }
        if (a.y < 0 && i < 25) continue;
        bool ok = i >= 8 && a.y <= f->back.y && travel_safe(a);
        f->measured = ok;
        if (launch && ok && (p->light || grace)) {
            f->goal = a;
            f->ride = 160;
            // A sprint alone covers ~17 blocks at 0.012 gravity. Give the
            // takeoff a horizontal impulse for the longer measured gaps.
            if (i > 16 || !p->light) player_velocity(c, dx*i/22, 108, dz*i/22);
        } else if (!launch && !s->jump && !f->cue) {
            system_chat(c,!ok ? "Hook it." : p->light || grace ? "Jump!" : "Wait for the breath.");
            f->cue = 80;
        }
        return;
    }
}

static void travel_flight(int c, bool grace) {
    conn_t *p = &s_conn[c];
    flight_t *f = &travel[c];
    story_t *s = &g_game.story;
    if (f->cue) --f->cue;
    if (p->life.grounded) {
        ledge_t a = {floor(p->x),floor(p->y)-1,floor(p->z)};
        if (f->airborne || a.x != f->back.x || a.z != f->back.z || a.y != f->back.y) {
            if (!travel_safe(a)) return;
            if (f->ride && !s->jump && (a.x-f->back.x)*(a.x-f->back.x) +
                (a.z-f->back.z)*(a.z-f->back.z) >= 49 && world_surface_y(a.x,a.z) >= 0) {
                s->jump = 1;
                persist_mark_dirty();
                system_chat(-1,"...who is walking on me...");
            }
            f->back = a;
            f->ride = f->airborne = 0;
        }
        if ((!s->jump || !s->pot) && (s_tick+c)%10 == 0) travel_coast(c,false,grace);
    } else if (!f->airborne) {
        f->airborne = true;
        if (f->back.y && !f->gust && p->y > f->back.y+1 && (p->light || grace)) {
            travel_coast(c,true,grace);
            // Even a flat jump reaches 5.31 blocks during the Breath,
            // just above SAFE_FALL_DISTANCE. Cover its first landing.
            if (p->light || f->ride) p->life.safe_fall = true;
        }
    } else if (f->ride) {
        --f->ride;
        if (!s->hitch && (s->voices & (s->voices-1)) && world_surface_y(floor(p->x),floor(p->z)) < 0 &&
            travel_hitch(c,f->back,f->goal)) return;
        if (!s->jump && p->y < f->goal.y-6 && travel_safe(f->back))
            travel_to(c,f->back);
    }
}

static void travel_tick(void) {
    for (travel_cd_t *t = travel_cd; t < travel_cd + SAVE_PLAYERS; ++t) {
        if (t->soup) --t->soup;
        if (t->hook) --t->hook;
        if (t->gust) --t->gust;
    }
    story_t *s = &g_game.story;
    entity_t *pot = &entities[9];
    if (s->pot || s->ended) {
        if (!pot->kind) travel_pot_home();
    } else if (pot->kind == ENT_POT) {
        pot->y -= 13;
        if (s->ritual || pot->y < (g_world.spawn_y-24)*FP) entity_remove(9);
    }
    int t = s_tick % 900;
    bool hitch = s->ritual && s_tick % 2700 >= 1800;
    bool always = story_peace() || s->ended;
    bool breath = always || (t >= 80 && t < (hitch ? 230 : 380));
    for (int c = 0; c < MAX_CONNS; ++c) {
        conn_t *p = &s_conn[c];
        if (!p->in_world || p->closing || !p->life.health) continue;
        flight_t *f = &travel[c];
        bool locked = travel_locked(c);
        if (locked || p->life.health >= 20)
            f->regen = 0;
        else if (s_tick-p->damaged_at <= 1 || s_tick-p->swung_at <= 1)
            f->regen = 1;
        else if (++f->regen >= 80) {
            f->regen = 0;
            ++p->life.health;
            send_health(c);
        }
        bool grace = !s->jump && t >= 20 && t < 440 && !s->ritual;
        if (hitch && t == 230 && !always) f->ride = 0;
        if (f->gust) --f->gust;
        bool light = !locked && !f->gasp && !f->gust && (breath || f->ride || (grace && f->measured));
        if (p->light != light) {
            p->light = light;
            send_attributes(c);
        }
        if (locked) {
            if (!p->awaiting_tp) travel_leave(c);
            continue;
        }
        if (f->gasp) {
            if (!--f->gasp) {
                travel_sound(c,1.5f);
                system_chat(-1,"...sorry. sorry. I've got you.");
                if (travel_safe(f->goal)) travel_to(c,f->goal);
                else if (travel_safe(f->back)) travel_to(c,f->back);
            }
            continue;
        }
        if (!always) {
            if (t < 80 && t%20 == 1) travel_sound(c,0.5f+t/80.0f);
            if (hitch && t == 210) travel_sound(c,0.5f);
        }
        travel_flight(c,grace);
    }
}

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
