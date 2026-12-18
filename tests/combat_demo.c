#define COMBAT_FIXTURE
// PC-only server for tools/test_combat.js: the real server with a training
// encounter standing in for the mob and Wick streams. Never in the firmware.
// Above spawn at y 230: a Deckhand dummy that shoves, a Wick, a Stoker that
// paces back and forth, and a pot. The first player gets an iron sword.
#include <stdbool.h>
static bool demo_hit(int slot, int c, int damage);
static bool demo_wick_hit(int c, int damage);
#define COMBAT_MOB_HIT demo_hit
#define COMBAT_WICK_HIT demo_wick_hit
#define server_tick server_tick_inner
#include "../src/server.c"
#undef server_tick

enum { DEMO_Y = 230 };
static uint32_t s_demo_respawn, s_demo_armed;

static bool demo_hit(int slot, int c, int damage) {
    entity_t *e = &entities[slot];
    if (damage >= e->hp) {
        e->hp = 0;
        entity_remove(slot);
        s_demo_respawn = s_tick + 60;
    } else e->hp -= damage;
    return true;
}
static bool demo_wick_hit(int c, int damage) {
    if (entities[0].hp > damage) entities[0].hp -= damage;
    return true;
}

static int32_t demo_fp(double v) { return (int32_t)floor(v * FP); }

static void demo_tick(void) {
    int c = -1;
    for (int i = 0; i < MAX_CONNS && c < 0; ++i) if (cb_player(i)) c = i;
    if (c < 0) return;
    conn_t *p = &s_conn[c];
    double x = g_world.spawn_x, z = g_world.spawn_z;
    if (s_demo_armed != (uint32_t)p->eid) {
        s_demo_armed = (uint32_t)p->eid;
        p->inv.s[INV_HOTBAR] = (stack_t){I_IRON_SWORD, 1};
        send_inventory(c);
    }
    if (!entities[1].kind && cb_after(s_tick, s_demo_respawn))
        entity_spawn(1, ENT_DECKHAND, demo_fp(x + 2.5), DEMO_Y * FP, demo_fp(z + 0.5), 16);
    if (!entities[0].kind) {
        entity_spawn(0, ENT_WICK, demo_fp(x - 5.5), DEMO_Y * FP, demo_fp(z + 0.5), 720);
        entities[0].flags = POSE_INHALE << 4;
    }
    if (!entities[2].kind) entity_spawn(2, ENT_STOKER, demo_fp(x + 0.5), (DEMO_Y + 2) * FP, demo_fp(z + 6.5), 20);
    if (!entities[9].kind) entity_spawn(9, ENT_POT, demo_fp(x - 2), DEMO_Y * FP, demo_fp(z - 4), 1);
    entity_t *s = &entities[2];
    s->x = demo_fp(x + 0.5) + (int32_t)((s_tick % 80 < 40 ? s_tick % 40 : 40 - s_tick % 40) * 24) - 480;
    s->yaw += 4;
    s->flags = s_tick % 100 < 50 ? EF_FIRE : 0;
    // The Deckhand raises its arms, then shoves anyone close every 3 s.
    entity_t *d = &entities[1];
    if (d->kind) {
        d->flags = s_tick % 60 >= 46 ? EF_AGGRO : 0;
        double dx = d->x / (double)FP - p->x, dz = d->z / (double)FP - p->z;
        if (s_tick % 60 == 0 && dx * dx + dz * dz < 9 && fabs(d->y / (double)FP - p->y) < 2)
            combat_damage(c, (damage_t){1, 2, dx > 0 ? -96 : 96, 100, 0, false});
    }
}

void server_tick(void) {
    demo_tick();
    server_tick_inner();
}
