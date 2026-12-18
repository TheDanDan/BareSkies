// Synthetic coasts and encounter boundaries. No production debug commands.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "mcbuf.h"
#include "world.h"

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"%d: %s\n",__LINE__,#x); exit(1); } } while (0)
typedef struct {
    double x,y,z;
    float yaw,pitch;
    life_t life;
    inventory_t inv;
    char name[17];
    uint32_t damaged_at, swung_at;
    bool in_world, closing, awaiting_tp, light, sneaking;
    int food;
} conn_t;
static conn_t s_conn[MAX_CONNS], *p = s_conn;
static entity_t entities[ENTITY_CAP];
game_t g_game;
world_t g_world;
static uint32_t s_tick;
static int trial, arena, protected_z, hook_allowed, anchored, soup_allowed, peace, impulse, floor_y;
static int coast, height, wall, ceiling, pot_count, occluded;
static bool combat_los(int x,int y,int z,int u,int v,int w) { return !occluded; }
static bool wick_active(int c) { return arena & (1<<c); }
static bool story_trial(int c) { return trial & (1<<c); }
static bool wick_protected(int x,int y,int z) { return z == protected_z; }
static bool story_protected(int x,int y,int z) { return false; }
static bool wick_consume_soup(int c) { return soup_allowed; }
static bool story_peace(void) { return peace; }
static bool wick_hook(int c,int x,int y,int z) {
    ++anchored;
    return hook_allowed && y >= 223 && y <= 226;
}
static bool replaceable(int b) { return !b; }
static bool cushions_fall(int b) { return false; }
static int angle_byte(float a) { return (uint8_t)(int)floorf(a*256/360); }
static void player_velocity(int c,int x,int y,int z) { impulse = y; }
static void entity_remove(int i) { entities[i] = (entity_t){0}; }
static void entity_spawn(int i,int k,int x,int y,int z,int hp) {
    CHECK(i == 9 && k == ENT_POT);
    entities[i] = (entity_t){x,y,z,++pot_count,hp,hp,k};
}
static void travel_leave(int c);
static void teleport(int c,double x,double y,double z,float yaw,float pitch) {
    travel_leave(c);
    conn_t *q = &s_conn[c];
    q->x=x; q->y=y; q->z=z; q->awaiting_tp=true;
    q->life.grounded=true;
    q->life.peak=y;
}
int world_surface_y(int x,int z) { return z <= 0 ? floor_y : z >= coast ? height : -1; }
uint16_t world_get_block(int x,int y,int z) {
    return y == world_surface_y(x,z) || (z == wall && y == floor_y+2) ||
        (z == 0 && y == ceiling) || (arena && y == 223) ? B_STONE : B_AIR;
}
static void send_health(int c) {}
static void send_attributes(int c) {}
static void send_inventory(int c) {}
static void persist_mark_dirty(void) {}
static void system_chat(int c,const char *s) {}
static wbuf_t pkt;
static uint8_t buf[96];
static wbuf_t *pk(int id) { wb_init(&pkt,buf,sizeof buf); return &pkt; }
static void pk_send(int c) { CHECK(!pkt.overflow); }
void stack_take(stack_t *s,int n) { CHECK(n == 1 && s->count); if (!--s->count) s->item=0; }
#include "../src/travel.inc"

static void step(int count) {
    while (count--) { ++s_tick; travel_tick(); }
}

static void reset(void) {
    memset(s_conn,0,sizeof s_conn);
    memset(entities,0,sizeof entities);
    memset(travel,0,sizeof travel);
    memset(travel_cd,0,sizeof travel_cd);
    g_game = (game_t){0};
    height = floor_y = 120;
    g_world.spawn_y = 121;
    trial = arena = peace = impulse = anchored = pot_count = 0;
    coast = 20; protected_z = wall = ceiling = 999;
    soup_allowed = hook_allowed = 1;
    p->in_world = true; p->food = 20;
    p->x = p->z = 0.5; p->y = 121;
    strcpy(p->name,"Alex");
    life_spawn(&p->life,p->y);
    s_tick = 99;
    step(1);
    CHECK(travel[0].back.y == 120 && p->light);
}

static void fire(int item,int off) {
    *inventory_hand(&p->inv,off) = (stack_t){item,4};
    CHECK(travel_use(0,off,item,0,-1,0));
}

static void medicine(void) {
    reset();
    p->life.health = 4; p->food = 7;
    soup_allowed = 0; fire(I_SOUP,0);
    CHECK(p->life.health == 4 && inventory_hand(&p->inv,0)->count == 4);
    soup_allowed = 1; fire(I_SOUP,0);
    CHECK(p->life.health == 12 && p->food == 20 && inventory_hand(&p->inv,0)->count == 3);
    travel_leave(0);
    s_conn[1] = *p; p->in_world = false; // reconnect in a different slot
    arena = 2;
    step(399);
    CHECK(travel_use(1,0,I_SOUP,0,-1,0) && s_conn[1].life.health == 12);
    step(1);
    CHECK(travel_use(1,0,I_SOUP,0,-1,0) && s_conn[1].life.health == 20);
    reset();
    p->life.health = 10; p->damaged_at = s_tick;
    step(79); CHECK(p->life.health == 10);
    step(1); CHECK(p->life.health == 11);
    trial = 1; step(240); CHECK(p->life.health == 11);
    trial = 0; arena = 1; step(240); CHECK(p->life.health == 11);
}

static void hooks(void) {
    reset(); wall = 21;
    fire(I_HOOK,0); CHECK(!p->awaiting_tp);
    fire(I_LONG_HOOK,1); CHECK(!p->awaiting_tp);
    step(20); fire(I_LONG_HOOK,1);
    CHECK(p->awaiting_tp && p->z == 21.5 && p->y == 123);
    CHECK(travel_clock("Alex")->hook == 10);
    reset(); wall = 20;
    fire(I_HOOK,0); CHECK(p->z == 20.5);
    reset(); wall = 29;
    fire(I_LONG_HOOK,1); CHECK(p->z == 0.5);
    reset(); wall = 10; protected_z = 5;
    fire(I_HOOK,0); CHECK(p->z == 0.5);
    reset(); ceiling = 125; p->pitch = -90;
    fire(I_HOOK,0); CHECK(p->y < ceiling);
    reset(); p->life.grounded = false; p->z = 6; p->y = 100;
    fire(I_HOOK,0); CHECK(p->awaiting_tp && p->z == 0.5 && p->y == 121);
    p->awaiting_tp = p->life.grounded = false;
    step(20); fire(I_HOOK,0); CHECK(!p->awaiting_tp);
    reset(); p->life.grounded = false; p->z = 6; floor_y = 119;
    fire(I_HOOK,0); CHECK(!p->awaiting_tp); // old landing was mined
    reset(); s_conn[1] = *p;
    s_conn[1].z=8; s_conn[1].sneaking=true;
    trial = 2; fire(I_HOOK,0); CHECK(s_conn[1].z == 8);
    trial = 0; arena = 2; step(20); fire(I_HOOK,0); CHECK(s_conn[1].z == 8);
    arena = 0; occluded = 1; step(20); fire(I_HOOK,0); CHECK(s_conn[1].z == 8);
    occluded = 0; step(20); fire(I_HOOK,0); CHECK(s_conn[1].z == 0.5);
}

static void restrictions(void) {
    reset(); p->life.health=1;
    fire(I_ANCHOR,1);
    CHECK(!impulse && inventory_hand(&p->inv,1)->count == 4);
    fire(I_GUST,0); CHECK(!impulse);
    fire(I_GUST,1); CHECK(impulse == 325 && !p->light && p->life.safe_fall);
    CHECK(!life_move(&p->life,131,false,false) && !life_move(&p->life,121,true,false));
    CHECK(!p->life.safe_fall);
    impulse = 0; step(79); fire(I_GUST,1); CHECK(!impulse);
    step(1); fire(I_GUST,1); CHECK(impulse);
    reset(); trial = 1; wall = 10; step(1);
    fire(I_GUST,1); fire(I_HOOK,0);
    CHECK(!p->light && !p->awaiting_tp && !impulse);
    reset(); arena = 1; floor_y=223; p->y=224; p->life.grounded=false;
    step(1); fire(I_GUST,1); fire(I_HOOK,0);
    CHECK(!p->light && !impulse && !p->awaiting_tp && !anchored);
    wall = 8; hook_allowed = 0;
    step(20); fire(I_HOOK,0); CHECK(!p->awaiting_tp && !anchored);
    wall = 6;
    step(20); fire(I_HOOK,0); CHECK(!p->awaiting_tp && anchored == 1);
    hook_allowed = 1;
    step(20); fire(I_HOOK,0);
    CHECK(p->awaiting_tp && p->z == 5.5 && p->y == 224);
    reset(); p->awaiting_tp = true; wall = 4;
    fire(I_HOOK,0); CHECK(p->z == 0.5);
}

static void crossing(void) {
    // A plain low-gravity jump exceeds the normal free-fall threshold.
    reset(); p->life.health = 1; p->yaw = 180;
    double vy = .42, peak = p->y;
    do {
        p->y += vy;
        if (p->y > peak) peak = p->y;
        vy = (vy-.012)*.98;
        if (p->y < 121) p->y = 121;
        CHECK(!life_move(&p->life,p->y,p->y == 121,false));
        step(1);
    } while (p->y > 121);
    CHECK(peak > 126 && !p->life.safe_fall && !g_game.story.jump);
    reset(); g_game.story.gear = G_HOOK; step(10);
    CHECK(entities[9].kind == ENT_POT); int y = entities[9].y;
    step(40); CHECK(entities[9].y < y);
    fire(I_HOOK,0); CHECK(g_game.story.pot && entities[9].z == 128);
    reset(); step(280); CHECK(p->light && travel[0].measured);
    step(60); CHECK(!p->light);
    s_tick = 899; step(20); CHECK(!p->light);
    step(2); CHECK(p->light);
    p->life.grounded = false; p->y += 0.42; step(1);
    CHECK(travel[0].ride && p->life.safe_fall && impulse == 108);
    p->z = 12; p->y = 99; step(1);
    CHECK(p->awaiting_tp && p->z == 0.5 && !g_game.story.jump);
    reset(); height = 121;
    p->life.grounded = false; p->y += 0.42; step(1);
    CHECK(!travel[0].ride);
    reset(); p->life.grounded = false; p->y += 0.42; step(1);
    p->z = 20.5; p->y = 121; p->life.grounded = true; step(1);
    CHECK(g_game.story.jump);
    reset(); g_game.story.voices = 5; wall = 14;
    fire(I_HOOK,0);
    CHECK(g_game.story.hitch && travel[0].gasp && p->life.safe_fall);
    p->awaiting_tp = false; step(24);
    CHECK(p->z == 14.5 && p->y == 123 && !travel[0].gasp);
    reset(); g_game.story.voices = 3;
    p->life.grounded = false; p->y += 0.42; step(1);
    CHECK(!g_game.story.hitch);
    p->z = 6; step(1); CHECK(g_game.story.hitch);
    teleport(0,0.5,121,0.5,0,0); p->awaiting_tp=false;
    step(24); CHECK(p->z == 0.5); // a respawn cancels a pending arrival
    reset(); g_game.story.ritual = 1;
    s_tick = 2028; step(1); CHECK(p->light);
    step(1); CHECK(!p->light);
    peace=1; step(1); CHECK(p->light);
    peace=0; g_game.story.ended=1; step(1); CHECK(p->light);
    // A post-ritual hitch cuts an active Ride. A solo player can still
    // recover to the last verified support with empty sky.
    reset(); g_game.story.ritual = g_game.story.jump = 1;
    s_tick = 2027; p->life.grounded = false; p->y += 0.42; step(1);
    CHECK(travel[0].ride && p->light);
    p->z = 6; step(2); CHECK(!p->light && !travel[0].ride);
    p->pitch = -90; fire(I_HOOK,0); CHECK(p->z == 0.5 && p->y == 121);
}

int main(void) {
    medicine();
    hooks();
    restrictions();
    crossing();
    puts("travel, encounters, reconnects and rescues passed");
    return 0;
}
