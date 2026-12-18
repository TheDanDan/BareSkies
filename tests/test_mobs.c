// Exercise the firmware engine against real columns and controlled terrain.
// Only collaborators from other streams and the packet sink are faked here.
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include "game.h"
#include "world.h"
#include "edits.h"
#include "mcbuf.h"
#define CHECK(v) do { if (!(v)) { fprintf(stderr,"line %d: %s\n",__LINE__,#v); exit(1); } } while(0)
typedef struct {
    bool used,closing,in_world,gamemode,awaiting_tp;
    int tp_id,eid;
    uint32_t swung_at,damaged_at;
    float yaw,pitch;
    double x,y,z;
    life_t life;
    inventory_t inv;
} conn_t;
static conn_t s_conn[MAX_CONNS];
static uint32_t s_tick;
static int64_t s_world_age,s_time_offset;
static entity_t entities[ENTITY_CAP];
static bool peace,blocked;
static int cliff,wall,step,height,hits,drops,flames,sounds,serial;
static damage_t last;
static int flat(int x,int y,int z) {
    return x<cliff && (y<128+(x>=step ? height : 0) || x==wall) ? B_STONE : B_AIR;
}
static bool cushions_fall(int b) { return b==B_WATER; }
static uint8_t angle_byte(float deg) { return (uint8_t)(int)floorf(deg*256/360); }
static bool story_peace(void) { return peace; }
static bool story_trial(int c) { return false; }
static bool wick_active(int c) { return false; }
static bool story_protected(int x,int y,int z) { return false; }
static bool wick_protected(int x,int y,int z) { return false; }
static void persist_mark_dirty(void) {}
static void entity_spawn(int s,int k,int x,int y,int z,int hp) {
    entities[s]=(entity_t){x,y,z,++serial,hp,hp,k};
}
static void entity_remove(int s) { entities[s]=(entity_t){0}; }
static bool combat_damage(int c,damage_t hit) {
    CHECK(!hit.boss && hit.source>0 && hit.source<=8 && s_conn[c].in_world);
    ++hits; last=hit; return false;
}
static bool combat_los(int x,int y,int z,int tx,int ty,int tz) { return !blocked; }
static void send_inventory(int c) { ++drops; }
int inventory_add(inventory_t *inv,stack_t item) {
    CHECK(item.count==1 && (item.item==I_STICK || item.item==I_COAL)); return 0;
}
static wbuf_t buf;
static uint8_t mem[96];
static wbuf_t *pk(int id) {
    CHECK(id==0x29 || id==0x6e);
    if (id==0x29) ++flames; else ++sounds;
    wb_init(&buf,mem,sizeof mem);
    return &buf;
}
static void pk_send(int c) { CHECK(!buf.overflow); }
#include "../src/mobs.inc"

static void player(int c,int x) {
    s_conn[c]=(conn_t){.used=true,.in_world=true,.eid=10+c,.x=x+0.5,.y=128,.z=0.5,
                       .life={.health=20,.grounded=true}};
    mob_players[c].eid=10+c;
}
static void reset(void) {
    memset(s_conn,0,sizeof s_conn);
    memset(entities,0,sizeof entities);
    memset(&g_game,0,sizeof g_game);
    g_world.phase[0]=0;
    world_layers[0].block=flat;
    cliff=wall=step=200; height=0;
    s_tick=100; hits=drops=flames=sounds=0;
    blocked=peace=false; s_time_offset=1000;
    mobs_init(); player(0,0); mob_snapshot(true);
    CHECK(mob_players[0].eligible && mob_players[0].island==0);
}
static void spawn(int kind,int x) {
    mob_spawn(1,kind,0,x,128,0,-1);
    mob_slots[1].target=0;
}
static void advance(int n) {
    while (n-- > 0) { ++s_tick; mob_update(1); mob_projectiles(); }
}
static void terrain(void) {
    world_layers[0].block=NULL;
    for (int phase=0;phase<2;phase++) {
        g_world.phase[0]=phase;
        for (int x=-30;x<30;x++) for (int z=-24;z<=24;z+=3) {
            for (int y=17;y<=190;y+=11) {
                uint16_t cell[8]; int top;
                world_probe_column(x,y,z,cell,&top);
                for (int j=0;j<8;j++) CHECK(cell[j]==world_get_block(x,y+j,z));
            }
        }
    }
    g_world.phase[0]=0;
    mobs_init();
    CHECK(!mob_solid(0,180,0));
    CHECK(world_set_block(0,180,0,B_STONE) && mob_solid(0,180,0));
    CHECK(world_set_block(0,180,0,B_AIR) && !mob_solid(0,180,0));
    reset(); spawn(ENT_DECKHAND,0);
    step=1; height=1;
    for (int i=0;i<6;i++) CHECK(mob_step(1,64,0,false)>0);
    CHECK(entities[1].y==129*FP);
    for (int i=0;i<6;i++) CHECK(mob_step(1,-64,0,false)>0);
    CHECK(entities[1].y==128*FP);
    height=6;
    CHECK(!mob_step(1,64,0,false));
    spawn(ENT_CAULKER,0);
    for (int i=0;i<10;i++) CHECK(mob_step(1,64,0,false)>0);
    CHECK(entities[1].y==134*FP);
}
static void targeting(void) {
    reset(); player(1,6); spawn(ENT_DECKHAND,2);
    mob_snapshot(true); CHECK(mob_target(1) && mob_slots[1].target==0);
    s_conn[1].inv.s[INV_OFFHAND]=(stack_t){I_ANCHOR,1};
    for (int i=0;i<39;i++) CHECK(mob_target(1) && mob_slots[1].target==0);
    CHECK(mob_target(1) && mob_slots[1].target==1);
    ++s_conn[1].tp_id; mob_snapshot(true);
    CHECK(mob_target(1) && mob_slots[1].target==0);
    for (int n=0;n<59;n++) mob_snapshot(true);
    CHECK(!mob_players[1].eligible);
    mob_snapshot(true); CHECK(mob_players[1].eligible);
    reset();
    for (int s=1;s<=4;s++) {
        mob_spawn(s,ENT_DECKHAND,0,2,128,0,-1);
        CHECK(mob_target(s));
        if (s<=3) mob_begin(s,M_SHOVE);
    }
    CHECK(mob_hunters(0)==3 && mob_slots[4].target==-1);
    advance(14); CHECK(hits==1 && last.hp==4 && last.vx<0);
    reset(); spawn(ENT_CAULKER,3); mob_slots[1].script=0;
    s_conn[0].in_world=false; advance(1); CHECK(!entities[1].kind);
}
static void deckhand(void) {
    reset(); spawn(ENT_DECKHAND,2);
    CHECK(entities[1].hp==32 && g_game.story.first_mob);
    mob_begin(1,M_SHOVE); advance(13); CHECK(!hits && sounds);
    blocked=true; advance(1); CHECK(!hits);
    blocked=false; mob_begin(1,M_SHOVE);
    CHECK(mob_hit(1,0,4) && mob_slots[1].left==30);
    advance(30); CHECK(mob_slots[1].immune==60);
    mob_begin(1,M_SHOVE); CHECK(mob_hit(1,0,3) && mob_slots[1].state==M_TELL);
    advance(14); CHECK(hits==1);
    CHECK(mob_hit(1,0,99) && !mob_hit(1,0,99) && drops==1);
    reset(); spawn(ENT_DECKHAND,3); s_conn[0].y=132; mob_snapshot(true);
    advance(30); CHECK(mob_slots[1].state==M_TELL && mob_slots[1].attack==M_GAFF);
    advance(24); CHECK(hits==1 && last.hp==2 && last.vx>0);
    reset(); spawn(ENT_DECKHAND,2); blocked=true;
    advance(60); CHECK(mob_slots[1].state==M_HOME && !mob_hit(1,0,99));
    advance(140); CHECK(!entities[1].kind && !drops);
}
static void caulker(void) {
    reset(); player(1,0); s_conn[1].yaw=-90; mob_snapshot(true);
    spawn(ENT_CAULKER,2); s_tick=102;
    advance(1); CHECK(mob_slots[1].state==M_FROZEN && !mob_hit(1,0,9));
    s_conn[1].pitch=85; mob_snapshot(true); advance(4);
    CHECK(mob_slots[1].state==M_GRACE);
    s_conn[1].pitch=0; mob_snapshot(true); advance(164);
    CHECK(mob_slots[1].state==M_PRESSURE);
    advance(25); CHECK(mob_slots[1].state==M_TELL && mob_slots[1].ck.pressure);
    CHECK(mob_hit(1,0,4) && mob_slots[1].state==M_TELL);
    advance(16); CHECK(hits && last.hp==10);
    reset(); spawn(ENT_CAULKER,2); mob_begin(1,M_LUNGE);
    s_conn[0].inv.s[INV_HOTBAR]=(stack_t){I_BLADE,1};
    CHECK(mob_hit(1,0,9) && mob_slots[1].left==80);
    advance(80); CHECK(mob_slots[1].state==M_DORMANT && mob_slots[1].left==160);
}
static void bolter(void) {
    reset(); player(0,6); mob_snapshot(true); spawn(ENT_BOLTER,0);
    mob_begin(1,M_RUSH); advance(14);
    player(0,0); mob_snapshot(true); advance(6);
    CHECK(mob_slots[1].dx==256);
    cliff=1; advance(1); CHECK(!entities[1].kind && !drops);
    reset(); player(0,6); mob_snapshot(true); spawn(ENT_BOLTER,0);
    wall=2; mob_begin(1,M_RUSH); advance(22);
    CHECK(mob_slots[1].state==M_STUN && !hits);
    reset(); spawn(ENT_BOLTER,2); mob_begin(1,M_GORE); advance(16);
    CHECK(hits==1 && last.hp==8);
    reset(); spawn(ENT_BOLTER,2); cliff=2;
    CHECK(mob_hit(1,0,60) && !drops);
}
static void stoker(void) {
    reset(); spawn(ENT_STOKER,2);
    for (int i=0;i<50;i++) {
        s_conn[0].x=(double)entities[1].x/FP-2;
        s_conn[0].z=(double)entities[1].z/FP;
        mob_snapshot(true); advance(1);
    }
    CHECK(mob_slots[1].state==M_TELL && mob_slots[1].attack==M_PUFF);
    CHECK(mob_hit(1,0,3) && !mob_slots[1].st.count);
    reset(); spawn(ENT_STOKER,10); mob_begin(1,M_VOLLEY);
    CHECK(mob_hit(1,0,3) && mob_slots[1].state==M_TELL);
    advance(20); CHECK(flames==1);
    advance(40); CHECK(hits==3 && last.hp==8);
    for (int n=0;n<8;n++) mob_fire(1,0);
    for (int i=0;i<5;i++) CHECK(mob_bolts[i].life);
    blocked=true; mob_projectiles();
    for (int i=0;i<5;i++) CHECK(!mob_bolts[i].life);
    reset(); spawn(ENT_STOKER,2); mob_fire(1,0); advance(28); CHECK(!hits);
}
static void waves(void) {
    reset();
    for (int i=0;i<100;i++) CHECK(!mob_roll(0,0));
    s_time_offset=14000;
    for (int i=0;i<100;i++) mob_attempt(0,0,0);
    CHECK(entities[1].kind==ENT_DECKHAND && !entities[5].kind);
    for (int i=1;i<=4 && entities[i].kind;i++)
        CHECK(mob_len(mob_slots[i].hx,mob_slots[i].hz)>=14);
    reset(); peace=true; mob_wave(ENT_DECKHAND,0,0); CHECK(!entities[1].kind);
    peace=false; entities[0].kind=ENT_WICK;
    mob_wave(ENT_DECKHAND,0,0); CHECK(!entities[1].kind);
    entities[0].kind=0;
    for (int n=0;n<16;n++) mob_wave(ENT_DECKHAND,0,0);
    CHECK(!mob_slot(false) && !entities[9].kind);
    s_tick=UINT32_MAX-5;
    for (int n=0;n<10;n++) { ++s_tick; mobs_tick(); }
    CHECK(mob_hunters(0)==3);
    g_world.phase[0]=1; mobs_tick(); CHECK(!entities[1].kind && !drops);
    reset(); spawn(ENT_DECKHAND,3);
    s_conn[0].in_world=false;
    advance(100); CHECK(!entities[1].kind);
    reset(); s_time_offset=14000; world_layers[0].block=NULL;
    player(0,0); s_conn[0].y=g_world.spawn_y; mob_snapshot(true);
    for (int n=0;n<32;n++) mob_wave(ENT_DECKHAND,0,0);
    CHECK(!mob_slot(false));
}
static void posted(void) {
    reset(); spawn(ENT_DECKHAND,3);
    mob_begin(1,M_SHOVE);
    entity_remove(1);
    entity_spawn(1,ENT_STOKER,6*FP,128*FP,0,20);
    advance(1);
    CHECK(entities[1].hp==40 && mob_slots[1].posted && mob_slots[1].target==0);
    g_game.story.boilers=2;
    advance(1); CHECK(!entities[1].kind && !drops);
    entity_spawn(1,ENT_BOLTER,6*FP,128*FP,0,30);
    advance(1);
    CHECK(entities[1].hp==60 && mob_slots[1].eid==entities[1].eid);
}

static void load_test(void) {
    reset(); world_layers[0].block=NULL;
    for (int c=0;c<4;c++) { player(c,c%3-1); s_conn[c].y=g_world.spawn_y; }
    mob_snapshot(true);
    int ticks=0;
    clock_t elapsed=0;
    for (int batch=0;batch<250;batch++) {
        for (int s=1;s<=8;s++) {
            if (entities[s].kind) mob_remove(s);
            mob_spawn(s,ENT_DECKHAND+(batch+s)%4,0,(s%3)-1,g_world.spawn_y,(s/3)-1,-1);
        }
        clock_t start=clock();
        for (int i=0;i<80;i++) {
            ++s_tick; mobs_tick(); ++ticks;
            for (int c=0;c<4;c++) CHECK(mob_hunters(c)<=3);
        }
        elapsed+=clock()-start;
    }
    printf("host: %d ticks, eight mixed mobs, four players, %.2f us/tick (mock combat)\n",
           ticks,1e6*elapsed/CLOCKS_PER_SEC/ticks);
}
int main(void) {
    world_init(WORLD_SEED);
    terrain(); targeting(); deckhand(); caulker(); bolter(); stoker(); waves(); posted(); load_test();
    printf("mobs: slots=%zu, bolts=%zu, terrain cache=%zu\n",sizeof mob_slots,sizeof mob_bolts,sizeof mob_cache);
    return 0;
}
