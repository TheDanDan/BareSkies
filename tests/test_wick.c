// White-box server harness and optional local Mineflayer fixture. Never linked
// into the server. Mock persistence lets us interrupt a phase commit.
#include <stdlib.h>
#include "persist.h"
#include "net.h"
static bool sockets;
static bool wk_write(int c,const void *data,int size) { return !sockets || net_send(c,data,size); }
#define net_send wk_write
static bool wk_save(void);
#define persist_save wk_save
#include "../src/server.c"
#undef persist_save
#undef net_send
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d, tick %u, phase %d, state %d: %s\n", \
    __LINE__,(unsigned)s_tick,wk.phase,wk.state,#x); exit(1); } } while (0)
static bool disk_ok=true;
static bool wk_save(void) { return disk_ok; }

static void advance(int ticks) {
    while (ticks-->0) {
        for (int i=0;i<MAX_CONNS;i++) s_conn[i].awaiting_tp=false;
        s_tick++;
        wick_tick();
    }
}
static void player(int c,int x,int z) {
    conn_t *p=&s_conn[c];
    snprintf(p->name,17,"Wick%d",c);
    p->used=p->in_world=p->compress=true;
    p->eid=100+c;
    p->x=wk.cx+x; p->z=wk.cz+z; p->y=224;
    life_spawn(&p->life,224);
}
static void setup(int n,int phase) {
    memset(s_conn,0,sizeof s_conn);
    memset(entities,0,sizeof entities);
    combat_init();
    g_game.story=(story_t){.boilers=7,.ritual=1,.boss_phase=phase};
    wick_init();
    for (int i=0;i<n;i++) player(i,i,0);
    advance(60+WK_TRANSITION);
    CHECK(wk.n==n && wk.phase==(phase?phase:1));
    CHECK(entities[0].max_hp==WK_HP_BASE+(n-1)*WK_HP_PER);
    CHECK(wk.state==(phase==4?W_SONG:W_IDLE));
}
static void geometry(void) {
    for (int layout=0;layout<2;layout++) {
        if (layout) world_init_fallback(123); else world_init(123);
        for (int i=0;i<g_world.island_count;i++) {
            g_game.story=(story_t){.boilers=7,.sanctuary=i};
            wick_init();
            for (int z=16;z<=57;z++) {
                int y=wk_min(223,241-z);
                CHECK(wk_local(0,y,z)==B_WHITE_WOOL);
                CHECK(wk_local(0,y+1,z)==0 && wk_local(0,y+2,z)==0);
            }
            for (int sy=11;sy<=14;sy++)
            for (int cx=(wk.cx-20)>>4;cx<=(wk.cx+20)>>4;cx++)
            for (int cz=(wk.cz-20)>>4;cz<=(wk.cz+59)>>4;cz++) {
                static uint16_t out[4096];
                memset(out,255,sizeof out);
                if (wk_section(cx,sy,cz,NULL)) CHECK(wk_section(cx,sy,cz,out));
                for (int j=0;j<4096;j++) {
                    int x=cx*16+(j&15),y=sy*16+(j>>8),z=cz*16+((j>>4)&15);
                    if ((uint16_t)wk_block(x,y,z)!=out[j]) fprintf(stderr,"mismatch %d/%d/%d (%d %d)\n",x-wk.cx,y,z-wk.cz,cx,cz);
                    CHECK((uint16_t)wk_block(x,y,z)==out[j]);
                    CHECK(wick_protected(x,y,z)==(out[j]!=65535));
                }
            }
            CHECK(column_ground(wk.cx,wk.cz)<184);
            for (int j=0;j<4;j++) CHECK(wk_local(wk_bx(j),226,wk_bz(j))>=B_BELL);
        }
    }
    CHECK(!wk_clear(0,0,10*FP,10*FP));
    CHECK(wk_clear(0,0,10*FP,4*FP));
}
static void exploits(void) {
    setup(2,1);
    CHECK(!wick_hook(0,wk.cx+6,227,wk.cz+6));
    CHECK(!wick_hook(0,wk.cx,222,wk.cz));
    CHECK(wick_hook(0,wk.cx+6,226,wk.cz+6));
    CHECK(!wick_hook(0,wk.cx,223,wk.cz));
    CHECK(wick_consume_soup(0) && !wick_consume_soup(0));
    for (int i=1;i<WK_SOUP_CREDITS;i++) { s_tick+=WK_SOUP_CD; CHECK(wick_consume_soup(0)); }
    s_tick+=WK_SOUP_CD; CHECK(!wick_consume_soup(0));
    int hp=entities[0].hp;
    player(2,0,2);
    advance(1);
    CHECK(!wick_active(2) && s_conn[2].z>wk.cz+17 && !wick_hit(2,100));
    wick_leave(1); player(1,1,1); strcpy(s_conn[1].name,"Impostor");
    advance(1);
    CHECK(!wick_active(1) && entities[0].hp==hp);
    wk_start(W_LINE,0,false);
    disk_ok=false;
    CHECK(wick_hit(0,10000) && !wick_hit(0,10000));
    advance(100);
    CHECK(g_game.story.boss_phase==1 && wk.state==W_CHANGE && !wick_hit(0,1));
    disk_ok=true;
    advance(WK_TRANSITION);
    CHECK(wk.phase==2 && !wick_active(1) && entities[0].hp==wk_hp(2));
    CHECK(!wick_consume_soup(0));
    CHECK(wick_hit(0,11));
    wick_leave(0); s_conn[0].in_world=false;
    advance(1);
    CHECK(!entities[0].kind && g_game.story.boss_phase==2);
    player(0,0,0); advance(300+WK_TRANSITION);
    CHECK(wk.n==1 && entities[0].hp==wk_hp(2));
    for (int a=0;a<8;a++) {
        setup(1,2);
        wk_start(a,0,false);
        CHECK(wick_hit(0,1)==(a!=W_RAM && a!=W_SKY));
        int before=s_conn[0].life.health;
        s_conn[0].y=221;
        advance(1);
        CHECK(s_conn[0].life.health<before-VOID_DAMAGE);
        CHECK(s_conn[0].y==224 && wk.p[0].shield && !wick_hit(0,1));
    }
    setup(1,1);
    for (int i=0;i<3;i++) {
        wk.state=W_IDLE; wk.time=10;
        CHECK(wick_void(0));
        CHECK(s_conn[0].life.health==(i==0?17:i==1?11:20) || (i==2 && !s_conn[0].life.health));
    }
    CHECK(!wick_active(0));
    setup(1,1);
    s_conn[0].awaiting_tp=true;
    for (int i=0;i<200;i++) { s_tick++; wick_tick(); }
    CHECK(!wick_active(0) && !entities[0].kind);
}
static void moves(void) {
    setup(1,2);
    wk_start(W_GUST,0,false);
    advance(WK_GUST_TELL+WK_GUST_GAP*4+1);
    CHECK(wk.state==W_REST && sizeof wk.shots/sizeof wk.shots[0]==5);
    advance(6);
    CHECK(s_conn[0].life.health<20);
    setup(1,2);
    s_conn[0].x=wk.cx+2; s_conn[0].z=wk.cz;
    wk_start(W_PULL,0,false);
    advance(WK_UND_TELL+WK_UND_T);
    CHECK(wk.act==W_SHOVE && wk.time==WK_SHOVE_CHAIN);
    advance(WK_SHOVE_CHAIN);
    CHECK(s_conn[0].life.health==20-WK_SHOVE_DMG);
    for (int jump=0;jump<2;jump++) {
        setup(1,3);
        s_conn[0].x=wk.cx+4; s_conn[0].z=wk.cz; s_conn[0].y+=jump;
        wk_start(W_SKY,0,false);
        CHECK(wk.time<WK_SKY_TELL);
        advance(wk.time);
        CHECK(wk_bonus() && wick_hit(0,10) && entities[0].hp==wk_hp(3)-15);
        advance(10);
        CHECK(s_conn[0].life.health==20-(jump?0:WK_SKY_DMG));
    }
    setup(1,2);
    s_conn[0].x=wk.cx+10; s_conn[0].z=wk.cz+10;
    for (int k=0;k<2;k++) {
        wk.x=wk.z=0;
        wk_start(W_RAM,0,false);
        advance(WK_RAM_TELL);
        CHECK(!wick_hit(0,1));
        for (int i=0;i<20 && wk.state==W_CAST;i++) advance(1);
        CHECK(wk.time==(k?WK_RAM_STUN:WK_RAM_BELL));
    }
    setup(1,1);
    wk.p[0].hug=WK_HUG_T; s_conn[0].x=wk.cx; s_conn[0].z=wk.cz;
    wk.time=5;
    advance(1);
    CHECK(wk.act==W_SHOVE);
    setup(1,2);
    s_conn[0].y=230; wk.p[0].perch=WK_PERCH_T-1; wk.time=5;
    advance(1);
    CHECK(wk.act==W_RAM);
    advance(21);
    CHECK(s_conn[0].y==224 && s_conn[0].life.health<=17);
    for (int jump=0;jump<2;jump++) {
        setup(1,2);
        wk_start(W_PIN,0,false);
        s_conn[0].x=wk.cx+2; s_conn[0].z=wk.cz+2; s_conn[0].y+=jump;
        advance(WK_PIN_TELL+WK_PIN_BEAT);
        CHECK(s_conn[0].life.health==20-(jump?0:WK_PIN_DMG));
    }
}
// Exercise normal action selection and all projectiles with four recipients.
// Refresh HP only in this timed stress fixture. No flash commits or chunk work.
static void soak(void) {
    unsigned seen=0;
    setup(4,3);
    uint32_t start=net_micros();
    for (int t=0;t<20000;t++) {
        for (int i=0;i<4;i++) {
            conn_t *p=&s_conn[i];
            int r=1+((t/150+i*3)%12);
            p->x=wk.cx+wk_pad[i][0]*r/12;
            p->z=wk.cz+wk_pad[i][1]*r/12;
            p->life.health=20;
            p->active_at=s_tick;
        }
        advance(1);
        CHECK(wk.live==15 && wk_sq(wk.x,wk.z)<=196*FP*FP);
        if (wk.state==W_TELL) seen|=1u<<wk.act;
    }
    printf("Four players, 20000 host ticks in %u us\n",(unsigned)(net_micros()-start));
    CHECK(seen==255);
}
static void bells(void) {
    CHECK(wk.state==W_SONG && !wick_hit(0,1));
    for (int i=0;i<6;i++) {
        int b=wk.lit,x=wk.cx+wk_bx(b),z=wk.cz+wk_bz(b);
        s_conn[0].x=wk.cx; s_conn[0].z=wk.cz;
        advance(1);
        wick_use(0,0,x,226,z);
        CHECK(wk.rings==i);
        s_conn[0].x=x+(b&1?-1:2); s_conn[0].z=z+.5;
        advance(1);
        CHECK(wick_use(0,0,x,226,z));
        CHECK(wk.rings==i+1 && (i==5 || wk.lit!=b));
    }
    CHECK(wk.state==W_ROLL);
    advance(170);
    CHECK(wk.state==W_FALL);
}
static void solo(void) {
    setup(1,0);
    // The combat stream owns reach and the counted-hit gate. Exercise the
    // contract at twelve ticks per counted Blade strike across three phases.
    for (int phase=1;phase<=3;phase++) {
        CHECK(wk.phase==phase);
        int hits=0;
        while (wk.phase==phase) {
            CHECK(++hits<300);
            CHECK(wick_hit(0,9));
            s_tick+=12;
        }
        advance(WK_TRANSITION);
    }
    bells();
    advance(720);
    CHECK(wk.state==W_WAIT && !g_game.story.asleep);
    CHECK(wick_use(0,0,0,-1,0));
    CHECK(g_game.story.asleep && entities[0].kind==ENT_ALLAY && !wick_active(0));
    setup(1,4);
    bells();
    s_conn[0].x=wk.cx; s_conn[0].z=wk.cz-12;
    advance(1);
    s_conn[0].yaw=0;
    CHECK(!wk_catch(0));
    s_conn[0].yaw=180;
    CHECK(wick_use(0,I_HOOK,0,-1,0) && g_game.story.asleep);
}
static void fixture(int port) {
    sockets=true;
    CHECK(net_init(port,false)==0);
    server_init();
    g_game.story=(story_t){.boilers=7,.ritual=1};
    wick_init();
    bool entered=false;
    for (;;) {
        uint32_t start=net_millis();
        do { net_poll(); net_sleep_ms(1); } while (net_millis()-start<50);
        server_tick();
        if (!entered && s_conn[0].in_world && !s_conn[0].awaiting_tp) {
            wk_port(0,0,224,12);
            entered=true;
        }
        if (entered && !s_conn[0].in_world) return;
    }
}
int main(int argc,char **argv) {
    if (argc==2) { fixture(atoi(argv[1])); return 0; }
    geometry(); exploits(); moves(); solo(); soak();
    printf("Wick arena, exploits, moves and solo passed. %zu B\n",sizeof wk);
    return 0;
}
