// The Relief Watch. Coordinates local to the deck are signed Q8. The only
// floating point boundaries are player positions and packet serialization.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
#if __has_include("mob_tune.h")
#include "mob_tune.h"
#endif
#ifndef WK_GUST_TELL
#include "wick_defaults.h"
#endif
#if __has_include("ai_weights.h")
#include "ai_weights.h"
_Static_assert(sizeof wick_w == 8*8, "Wick needs the v3 eight-action export");
#define WK_WEIGHTS wick_w
#define WK_GLIDE_W wick_glide_w
#else
static const int8_t WK_WEIGHTS[8][8] = {
    {6,2,0,-8,2,0,-4,0}, {-6,2,3,0,2,0,0,4}, {4,0,0,-8,2,0,-8,0}, {-2,3,2,0,2,0,0,3},
    {3,4,0,-4,2,2,0,2}, {0,0,2,-8,2,0,0,3}, {-4,2,3,0,2,0,0,4}, {-4,0,3,0,2,0,0,3}
};
static const int8_t WK_GLIDE_W[8] = {0,0,0,0,0,-1,0,0};
#endif

enum { W_FLOOR=224, W_HOVER=(int)(WK_HOVER*FP), W_SHOTS=5 };
enum { W_GUST, W_SHOVE, W_LINE, W_RING, W_RAM, W_PULL, W_SKY, W_PIN };
enum { W_EMPTY, W_JOIN, W_CHANGE, W_IDLE, W_TELL, W_CAST, W_REST, W_SONG, W_ROLL, W_FALL, W_LIFT, W_WAIT };
typedef struct {
    int16_t x,y,z,vx,vz, lx,lz, ux,uz;
    uint8_t hug, perch, shield, retreat, hook;
} wick_player_t;
typedef struct {
    int16_t x,y,z,vx,vy,vz;
    uint8_t life, target;
} wick_charge_t;
static struct {
    wick_player_t p[MAX_CONNS];
    wick_charge_t shots[W_SHOTS];
    struct { char name[17]; uint8_t soups; uint32_t ate; } crew[MAX_PLAYERS];
    uint32_t rng, used[8], last_ring;
    uint8_t dmg[100], bag[8], state, act, target, repeats, live, stairs, struck, bells;
    uint8_t rings, lit, falls, forced, lines, phase, n, steps;
    uint16_t time, join, wave;
    int x,z, gx,gz, dx,dz, cx,cz;
} wk;
_Static_assert(sizeof wk <= 2048, "Wick RAM budget");
static const int8_t wk_pad[4][2]={{0,-12},{12,0},{0,12},{-12,0}};
static int wk_abs(int x) { return x<0 ? -x : x; }
static int wk_sq(int x,int z) { return x*x+z*z; }
static int wk_min(int x,int y) { return x<y ? x : y; }
static int wk_len(int x,int z) {
    unsigned n=wk_sq(x,z), root=0;
    for (unsigned i=1u<<28; i; i>>=2) {
        unsigned t=root+i;
        root>>=1;
        if (n>=t) { n-=t; root+=i; }
    }
    return root;
}
static uint32_t wk_rand(void) {
    uint32_t x=wk.rng;
    x^=x<<13; x^=x>>17; x^=x<<5;
    return wk.rng=x;
}
static int wk_bx(int b) { return b&1 ? 5 : -6; }
static int wk_bz(int b) { return b&2 ? 6 : -7; }
static int wk_local(int x,int y,int z) {
    // 40 cloud steps south of the deck. A masked halo also clears old edits
    // in the approach and headroom, without touching the edit store.
    int step=57-z, h=y-184-step;
    if (wk_abs(x)<=3 && step>=-2 && step<=42 && h>=-2 && h<=5) {
        if (wk_abs(x)<=1 && step>=0 && step<wk.steps && !h) return B_WHITE_WOOL;
        if (wk.steps==40 && z==17 && y==223 && wk_abs(x)<=1) return B_WHITE_WOOL;
        if (z>=17) return B_AIR;
    }
    if (y<220 || y>234 || wk_abs(x)>20 || wk_abs(z)>20) return -1;
    int d=wk_sq(2*x+1,2*z+1);
    if (d>39*39) return -1;
    if (d<=32*32) {
        if (y==222 || y==223) {
            if (wk_sq(x,z+12)<=1) return B_AMETHYST;
            return d>30*30 || !x || !z ? B_SEA_LANTERN : B_QUARTZ_BLOCK;
        }
        if (y==224 && d>30*30 && wk_abs(x)>1 && wk_abs(z)>1) return B_CALCITE;
        if (y>=224 && y<230) {
            int b=(x>=0)+2*(z>=0);
            if (y==226 && x==wk_bx(b) && z==wk_bz(b)) return B_BELL+((b&1)?22:20);
            if ((unsigned)(x+(x<0?8:-6))<2 && (unsigned)(z+(z<0?8:-6))<2)
                return y==229 ? B_SEA_LANTERN : B_CALCITE;
        }
    }
    return B_AIR;
}
static int wk_block(int x,int y,int z) { return wk_local(x-wk.cx,y,z-wk.cz); }
static bool wick_protected(int x,int y,int z) {
    return wk.steps && wk_block(x,y,z)>=0;
}
static bool wk_section(int cx,int sy,int cz,uint16_t *out) {
    int dx=cx*16-wk.cx, dz=cz*16-wk.cz;
    if (sy<11 || sy>14 || dx>20 || dx<-35 || dz<-35 || dz>59) return false;
    if (dz>16 || sy<13) {
        if (dx>3 || dx<-18 || dz<0 || dz+15<236-16*sy || dz>246-16*sy) return false;
    }
    if (out) for (int z=0;z<16;z++) for (int x=0;x<16;x++) {
        int a=dx+x,b=dz+z;
        bool stair=wk_abs(a)<=3 && b>=15 && b<=59;
        if (!stair && (sy<13 || wk_sq(2*a+1,2*b+1)>39*39)) continue;
        for (int y=0;y<16;y++) {
            int v=wk_local(a,sy*16+y,b);
            if (v>=0) out[y*256+z*16+x]=v;
        }
    }
    return true;
}
static void wk_open(void) {
    const island_t *i=&g_world.islands[g_game.story.sanctuary];
    wk.cx=i->x; wk.cz=i->z;
    world_layers[LAYER_WICK]=(world_layer_t){wk_block,wk_section};
}
static void wick_init(void) {
    memset(&wk,0,sizeof wk);
    wk.rng=g_world.seed|1;
    if (g_game.story.boilers==7 && !g_game.story.ended) { wk.steps=40; wk_open(); }
}
static bool wick_active(int c) { return (wk.live>>c)&1; }
static bool wk_ready(int c) {
    return wick_active(c) && !wk.p[c].shield && !s_conn[c].awaiting_tp;
}
static void wk_send(void) {
    for (int c=0;c<MAX_CONNS;c++) if (wick_active(c)) pk_send(c);
}
static void wk_cue(const char *s) {
    wb_text(pk(0x50),s);
    wk_send();
}
static void wk_bar(int cmd) {
    wbuf_t *w=pk(9);
    wb_i64(w,0); wb_i64(w,0x5749434b); wb_varint(w,cmd);
    if (!cmd) wb_text(w,wk.phase==4 ? "Wick is so tired" : "Wick - the Relief Watch");
    if (cmd!=1) wb_f32(w,wk.phase==4 ? wk.rings/6.f : (float)entities[0].hp/entities[0].max_hp);
    if (!cmd) { wb_u8(w,wk.phase==4?5:1); wb_u16(w,0); }
    if (cmd!=1) wk_send();
}
static void wk_sound(int x,int y,int z,int id,int pitch) {
    wbuf_t *w=pk(0x6e);
    wb_varint(w,id+1); wb_u8(w,4);
    wb_i32(w,x*8+4); wb_i32(w,y*8+4); wb_i32(w,z*8+4);
    wb_f32(w,2); wb_f32(w,pitch/32.f); wb_i64(w,s_tick);
    pk_broadcast(-1);
}
static void wk_spark(int x,int y,int z,int id) {
    wbuf_t *w=pk(0x29);
    wb_u16(w,257);
    wb_f64(w,wk.cx+x/256.); wb_f64(w,W_FLOOR+y/256.); wb_f64(w,wk.cz+z/256.);
    wb_i64(w,0); wb_i64(w,0); wb_i32(w,1); wb_u8(w,id);
    wk_send();
}
static void wk_port(int c,int x,int y,int z) {
    teleport(c,wk.cx+x+.5,y,wk.cz+z+.5,0,0);
}
static void wk_land(int c,int pad) {
    wk_port(c,wk_pad[pad][0],224,wk_pad[pad][1]);
    wk.p[c].shield=WK_RETURN_SHIELD;
}
static void wick_leave(int c) {
    wk.stairs &= ~(1<<c);
    if (!wick_active(c)) return;
    if (wk.state>W_JOIN) { wk_bar(1); pk_send(c); }
    wk.live &= ~(1<<c);
    wk.p[c]=(wick_player_t){0};
}
static bool wk_pending(void) { return wk.state==W_TELL || wk.state==W_CAST; }
static bool wick_void(int c) {
    if (!wick_active(c)) return false;
    static const uint8_t loss[]={2,WK_SHOVE_DMG,WK_LINE_DMG,WK_RING_DMG,WK_RAM_DMG,WK_SHOVE_DMG,WK_SKY_DMG,WK_PIN_DMG};
    if (wk.phase!=4) {
        if (wk_pending() && !(wk.struck>>c&1)) {
            wk.struck|=1<<c;
            if (combat_damage(c,(damage_t){0,loss[wk.act],0,0,0,true})) return true;
        }
        if (hurt(c,life_void(&s_conn[c].life,net_millis()),HURT_VOID)) return true;
    }
    int pad=0, best=-1;
    for (int i=0;i<4;i++) {
        int d=wk_sq(wk.x-wk_pad[i][0]*FP,wk.z-wk_pad[i][1]*FP);
        if (d>best) { best=d; pad=i; }
    }
    wk_land(c,pad);
    return true;
}
static bool wick_hook(int c,int x,int y,int z) {
    if (!wk_ready(c) || wk.p[c].hook || y<223 || y>226) return false;
    int v=wk_block(x,y,z);
    if (v<=0 || v==B_WHITE_WOOL || (y>223 && (v!=B_CALCITE || wk_sq(x-wk.cx,z-wk.cz)>13*13))) return false;
    wk.p[c].hook=240;
    return true;
}
static int wk_member(int c) {
    for (int i=0;i<wk.n;i++) if (!strcmp(s_conn[c].name,wk.crew[i].name)) return i;
    return -1;
}
static bool wick_consume_soup(int c) {
    if (!wick_active(c)) return true;
    int i=wk_member(c);
    if (!wk_ready(c) || i<0 || !wk.crew[i].soups || s_tick-wk.crew[i].ate<WK_SOUP_CD) return false;
    wk.crew[i].soups--; wk.crew[i].ate=s_tick;
    return true;
}
