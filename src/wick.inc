// The Relief Watch. Coordinates local to the deck are signed Q8. The only
// floating point boundaries are player positions and packet serialization.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
#if __has_include("wick_trained.h")
#include "wick_trained.h"
#else
#include "wick_defaults.h"
static const int8_t WK_WEIGHTS[8][8] = {
    {6,2,0,-8,2,0,-4,0}, {-6,2,3,0,2,0,0,4}, {4,0,0,-8,2,0,-8,0}, {-2,3,2,0,2,0,0,3},
    {3,4,0,-4,2,2,0,2}, {0,0,2,-8,2,0,0,3}, {-4,2,3,0,2,0,0,4}, {-4,0,3,0,2,0,0,3}
};
static const int8_t WK_GLIDE_W[8] = {0,0,0,0,0,-1,0,0};
#endif
#ifndef WK_GUST_BAG
#define WK_GUST_BAG 2
#endif

enum { W_FLOOR=224, W_HOVER=(int)(WK_HOVER*FP), W_SHOTS=5 };
enum { W_GUST, W_SHOVE, W_LINE, W_RING, W_RAM, W_PULL, W_SKY, W_PIN };
enum { W_EMPTY, W_JOIN, W_CHANGE, W_IDLE, W_TELL, W_CAST, W_REST, W_SONG, W_ROLL, W_FALL, W_LIFT, W_WAIT };
typedef struct {
    int16_t x,y,z,vx,vz, lx,lz, ux,uz;
    uint8_t hug, perch, shield, retreat, hook, wind, waiting;
} wick_player_t;
typedef struct {
    int16_t x,y,z,vx,vy,vz;
    uint8_t life, target;
} wick_charge_t;
static struct {
    uint8_t state, act, target, repeats, live, stairs, struck, bells;
    uint8_t rings, lit, falls, forced, lines, phase, n, steps;
    uint16_t time, join, wave;
    int x,z, gx,gz, dx,dz, cx,cz;
    uint32_t rng, last_ring, used[8];
    uint8_t bag[8], dmg[100], next_shot;
    wick_player_t p[MAX_CONNS];
    wick_charge_t shots[W_SHOTS];
    struct { char name[17]; uint8_t soups; uint32_t ate; } crew[MAX_PLAYERS];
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
        if (wk.steps==40 && z<=17 && z>=16 && y==223 && wk_abs(x)<=1) return B_WHITE_WOOL;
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
    if (dz>19 || sy<13) {
        if (dx>3 || dx<-18 || dz<0 || dz+15<224-16*sy || dz>246-16*sy) return false;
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
    teleport(c,wk.cx+x+.5,y,wk.cz+z+.5,180,0);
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
        if ((wk_pending() || wk.wave) && !(wk.struck>>c&1)) {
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

// Fast cover test in the masked arena. Only the four posts intersect
// horizontal attack rays. Test each box against the segment's normal.
static bool wk_clear(int x,int z,int u,int v) {
    int dx=u-x,dz=v-z;
    for (int i=0;i<4;i++) {
        int a=(i&1?7:-7)*FP, b=(i&2?7:-7)*FP;
        if (wk_abs(x+u-2*a)>wk_abs(dx)+2*FP || wk_abs(z+v-2*b)>wk_abs(dz)+2*FP) continue;
        if (wk_abs((x-a)*dz-(z-b)*dx)<=FP*(wk_abs(dx)+wk_abs(dz))) return false;
    }
    return true;
}
static bool wk_post(int x,int z,int r) {
    return wk_abs(wk_abs(x)-7*FP)<FP+r && wk_abs(wk_abs(z)-7*FP)<FP+r;
}
static void wk_aim(wick_player_t *p) {
    int x=p->x-wk.x,z=p->z-wk.z,d=wk_len(x,z);
    wk.dx=d ? x*FP/d : FP; wk.dz=d ? z*FP/d : 0;
}
// ---------------- tells ----------------
// Everything a player reads a move by: pose, body motion, one sound per move
// and glowing floor markers, kept to the arena's white, blue and cyan. White
// marks where it will hurt, for exactly as long as the tell lasts; deep blue
// is armor, sky blue the pull, cyan wind, and pale ice an opening.
enum { WK_HURT=0xffffff, WK_ARMOR=0x2f5bff, WK_WIND=0x5ff6ff, WK_PULL=0x4aa8ff, WK_OPEN=0xb8e6ff };
enum { WK_LOW=30 };
// count glowing motes gliding from (x,y,z) to (u,v,w), gone after ticks.
static void wk_trail(int x,int y,int z,int u,int v,int w_,float spread,int count,int color,int ticks) {
    wbuf_t *w=pk(0x29);
    wb_u16(w,257);
    wb_f64(w,wk.cx+x/256.f); wb_f64(w,W_FLOOR+y/256.f); wb_f64(w,wk.cz+z/256.f);
    wb_f32(w,spread); wb_f32(w,spread); wb_f32(w,spread); wb_f32(w,0);
    wb_i32(w,count); wb_u8(w,48);
    wb_f64(w,wk.cx+u/256.f); wb_f64(w,W_FLOOR+v/256.f); wb_f64(w,wk.cz+w_/256.f);
    wb_i32(w,color); wb_varint(w,ticks>0?ticks:1);
    wk_send();
}
// n motes on a circle around Wick, sliding from radius r to radius q.
static void wk_circle(int r,int q,int n,int color,int ticks) {
    for (int i=0;i<n;i++) {
        int a=i*256/n, s=mob_sin(a), c=mob_sin(a+64);
        wk_trail(wk.x+r*s/FP,WK_LOW,wk.z+r*c/FP,wk.x+q*s/FP,WK_LOW,wk.z+q*c/FP,0,1,color,ticks);
    }
}
// Both long edges of a lane from (x,z) along the unit vector (u,v).
static void wk_lane(int x,int z,int u,int v,int from,int to,int gap,int half,int ticks) {
    for (int k=from;k<=to;k+=gap) for (int s=-1;s<=1;s+=2) {
        int a=x+k*u/FP-s*half*v/FP, b=z+k*v/FP+s*half*u/FP;
        wk_trail(a,WK_LOW,b,a,WK_LOW,b,0,1,WK_HURT,ticks);
    }
}
// Pinwheel arm position at step k of a beat; arms strike at k = 0.
static void wk_arm(int k,int beat,int *u,int *v) {
    int a=wk.dx-wk.dz, b=wk.dx+wk.dz;
    int x=a*(beat-k)-b*k, z=b*(beat-k)+a*k, d=wk_len(x,z);
    if (!d) d=1;
    *u=x*FP/d; *v=z*FP/d;
}
static void wk_arms(int k,int to,int beat,int ticks) {
    int a,b,u,v;
    wk_arm(k,beat,&a,&b); wk_arm(to,beat,&u,&v);
    for (int j=0;j<4;j++) {
        for (int r=2;r<=5;r++) wk_trail(wk.x+r*a,96,wk.z+r*b,wk.x+r*u,96,wk.z+r*v,0.06f,2,WK_HURT,ticks);
        int t=a; a=-b; b=t;
        t=u; u=-v; v=t;
    }
}
static void wk_noise(int id,int pitch) { wk_sound(wk.cx+wk.x/FP,226,wk.cz+wk.z/FP,id,pitch); }
static void wk_pose(int pose,bool armored) {
    entities[0].flags=(uint8_t)((entities[0].flags&~(EF_POSE|EF_GLOW)) | pose<<4 | (armored?EF_GLOW:0));
}
static void wk_tell(int a) {
    static const uint8_t pose[]={POSE_INHALE,POSE_INHALE,POSE_SHOOT,POSE_INHALE,POSE_SLIDE,POSE_INHALE,POSE_LONG_JUMP,POSE_SHOOT};
    // breeze inhale, low drum, pling, breeze whirl, ravager roar, evoker summon, breeze jump, didgeridoo
    static const uint16_t sound[]={189,1051,1059,198,1226,532,193,1064};
    static const uint8_t pitch[]={40,20,48,32,36,44,24,40};
    int t=wk.time, body=entities[0].y-W_FLOOR*FP+500;
    wk_pose(pose[a],a==W_RAM || a==W_SKY);
    wk_noise(sound[a],pitch[a]);
    switch (a) {
    case W_GUST: wk_trail(wk.x,body,wk.z,wk.x,body,wk.z,1.3f,50,WK_WIND,t); break;
    case W_SHOVE: wk_circle(717,717,18,WK_HURT,t); wk_circle(0,717,9,WK_HURT,t); break;
    case W_LINE:
        for (int j=0;j<MAX_CONNS;j++) if (wk.lines>>j&1) {
            wick_player_t *p=&wk.p[j];
            wk_lane(p->lx,p->lz,p->ux,p->uz,-4*FP,4*FP,wk.lines&(wk.lines-1)?2*FP:FP,269,t);
        }
        break;
    case W_RING: wk_circle(691,691,12,WK_HURT,t); wk_circle(1613,1613,22,WK_HURT,t); wk_circle(691,1613,10,WK_HURT,t); break;
    case W_RAM: wk_trail(wk.x,200,wk.z,wk.x,200,wk.z,1,40,WK_ARMOR,t); break;
    case W_PULL: wk_circle(8*FP,FP,20,WK_PULL,t); break;
    case W_SKY: wk_trail(wk.x,300,wk.z,wk.x,900,wk.z,0.8f,40,WK_ARMOR,t); wk_circle(6*FP,6*FP,20,WK_HURT,t); break;
    case W_PIN: wk_arms(0,0,WK_PIN_BEAT,t); break;
    }
}
// Body language while a move runs. Height only: x and z decide hits.
static void wk_motion(void) {
    entity_t *e=&entities[0];
    bool live=wk_pending();
    int want=W_HOVER;
    if (live && (wk.act==W_RING || wk.act==W_PIN)) { e->yaw+=36; return; }
    if (live && wk.act==W_RAM) { e->yaw=mob_yaw(wk.dx,wk.dz); return; }
    if (wk_ready(wk.target)) e->yaw=mob_yaw(wk.p[wk.target].x-wk.x,wk.p[wk.target].z-wk.z);
    if (!live || wk.act==W_SKY) return;
    if (wk.act==W_GUST) want+=192;
    if (wk.act==W_SHOVE || wk.act==W_PULL) want=96;
    int y=W_FLOOR*FP+want-e->y;
    e->y+=y>64?64:y<-64?-64:y;
}

static int wk_dot(const int8_t *w,const uint8_t *x) {
    int s=0;
    for (int i=0;i<8;i++) s+=w[i]*x[i];
    return s;
}
static void wk_glide(void) {
    static const int8_t unit[]={0,90,127,90,0,-90,-127,-90,0,90};
    wick_player_t *t=&wk.p[wk.target];
    int best=-32768, rot=wk_rand()&7;
    wk.gx=wk.gz=0;
    for (int i=0;i<8;i++) {
        int j=(i+rot)&7, u=unit[j], v=unit[j+2];
        int x=t->x+10*u,z=t->z+10*v;
        if (wk_sq(x,z)>169*FP*FP || wk_post(x,z,2*FP) || !wk_clear(x,z,t->x,t->z)) continue;
        int other=30*FP;
        for (int c=0;c<MAX_CONNS;c++) if (c!=wk.target && wk_ready(c))
            other=wk_min(other,wk_len(x-wk.p[c].x,z-wk.p[c].z));
        int sp=wk_len(t->vx,t->vz);
        int ahead=sp>5 ? 15*(u*t->vx+v*t->vz)/(128*sp) : 0;
        int out=-(u*t->x+v*t->z)*15/(128*16*FP);
        uint8_t f[]={wk_len(x,z)/FP,out>0?wk_min(out,15):0,ahead>0?ahead:0,
            ahead<0?-ahead:0,other/512,wk_min(15,wk_len(x-wk.x,z-wk.z)/FP),
            wk_len(wk_abs(t->x)-7*FP,wk_abs(t->z)-7*FP)/FP,wk_rand()&15};
        int s=wk_dot(WK_GLIDE_W,f);
        if (s>best) { best=s; wk.gx=x; wk.gz=z; }
    }
}
static void wk_start(int a,int c,bool chain) {
    static const uint8_t tell[]={WK_GUST_TELL,WK_SHOVE_TELL,WK_LINE_TELL,WK_RING_TELL,
        WK_RAM_TELL,WK_UND_TELL,WK_SKY_TELL,WK_PIN_TELL};
    static const char *const names[]={"\u00a7b\u00a7lGUST BURST\u00a7r - weave","\u00a7f\u00a7lSHOVE\u00a7r - back up",
        "\u00a7f\u00a7lPRESSURE LINE\u00a7r - sidestep","\u00a7f\u00a7lGALE RING\u00a7r - get close or far out",
        "\u00a79\u00a7lKEEL RAM\u00a7r - armored, dodge sideways","\u00a73\u00a7lUNDERTOW\u00a7r - run",
        "\u00a79\u00a7lSKYFALL\u00a7r - armored, jump the ring","\u00a7f\u00a7lPINWHEEL\u00a7r - stand between the arms"};
    int t=chain?WK_SHOVE_CHAIN:tell[a];
    wk.state=W_TELL; wk.act=a; wk.time=wk.phase==3?(t*WK_P3_TELL+50)/100:t;
    wk.repeats=c==wk.target ? wk_min(2,wk.repeats+1) : 1;
    wk.next_shot=wk.target=c; wk.struck=wk.lines=0; wk.used[a]=s_tick;
    if (!chain && wk.bag[a]) wk.bag[a]--;
    for (int j=0;j<MAX_CONNS;j++) if (wk_ready(j)) {
        wick_player_t *p=&wk.p[j];
        wk_aim(p);
        p->lx=p->x; p->lz=p->z; p->ux=wk.dx; p->uz=wk.dz;
        wk.lines|=1<<j;
        if (a==W_SHOVE) p->hug=0;
    }
    wk_aim(&wk.p[c]);
    wk_cue(names[a]);
    wk_tell(a);
}
static bool wk_bonus(void) {
    return wk.state==W_REST && (wk.act==W_RAM || wk.act==W_SKY || wk.act==W_PIN);
}
static void wk_pick(void) {
    unsigned live=0, active=0;
    for (int c=0;c<MAX_CONNS;c++) if (wk_ready(c)) {
        live|=1<<c;
        if (s_tick-s_conn[c].active_at<=WK_ELIGIBLE_T) active|=1<<c;
    }
    if (!live) { wk.time=1; return; }
    if (!active) active=live;
    if ((active&(active-1)) && wk.repeats>=2) active&=~(1<<wk.target);
    int best=-32768, act=-1, target=0, dmg=0;
    for (int i=0;i<100;i++) dmg+=wk.dmg[i];
    for (int pass=0;pass<2 && act<0;pass++) {
        if (pass) {
            memset(wk.bag,1,wk.phase==1?5:8);
            wk.bag[W_GUST]=WK_GUST_BAG;
        }
        for (int c=0;c<MAX_CONNS;c++) if (active>>c&1) {
            wick_player_t *p=&wk.p[c];
            int d=wk_len(p->x-wk.x,p->z-wk.z), r=wk_len(p->x,p->z), near=0;
            for (int i=0;i<MAX_CONNS;i++) if (i!=c && (live>>i&1) &&
                wk_sq(p->x-wk.p[i].x,p->z-wk.p[i].z)<36*FP*FP) near+=5;
            uint8_t f[]={wk_min(15,d/512),r>2048?wk_min(15,r/128-16):0,near,
                wk_clear(wk.x,wk.z,p->x,p->z)?0:15,0,(20-s_conn[c].life.health)*15/20,
                wk_min(15,wk_len(p->vx,p->vz)*50/FP),wk_min(15,dmg/8)};
            static const uint8_t lo[]={0,0,0,4,6,0,0,0},hi[]={64,7,64,14,24,16,12,12};
            for (int a=0;a<8;a++) if (wk.bag[a] && d>=lo[a]*128 && d<=hi[a]*128 && !(a==W_PULL && f[3])) {
                f[4]=wk_min(15,(s_tick-wk.used[a])/10);
                int s=wk_dot(WK_WEIGHTS[a],f)+(int)(wk_rand()&31);
                if (s>best) { best=s; act=a; target=c; }
            }
        }
    }
    wk.forced=0;
    wk_start(act,target,false);
}
static void wk_hurt(int c,int hp,int x,int z,int push) {
    int d=wk_len(x,z);
    if (!d) d=1;
    combat_damage(c,(damage_t){0,hp,x*push/d,56,z*push/d,true});
}
static void wk_fire(int idx) {
    static const int8_t fan[]={0,56,-56,32,-32};
    int c=wk.next_shot;
    for (int i=0;i<MAX_CONNS && !wk_ready(c);i++) c=(c+1)%MAX_CONNS;
    if (!wk_ready(c)) return;
    wk_aim(&wk.p[c]);
    int f=fan[idx], m=128-f*f/256;
    wick_charge_t *s=&wk.shots[idx];
    *s=(wick_charge_t){wk.x,W_HOVER+358,wk.z,(wk.dx*m-wk.dz*f)/128,0,
        (wk.dz*m+wk.dx*f)/128,WK_GUST_LIFE,c};
    for (int i=0;i<MAX_CONNS;i++) { c=(c+1)%MAX_CONNS; if (wk_ready(c)) break; }
    wk.next_shot=c;
    wk_pose(POSE_SHOOT,false);
    wk_noise(192,32);
}
static void wk_charges(void) {
    for (int i=0;i<W_SHOTS;i++) {
        wick_charge_t *s=&wk.shots[i];
        if (!s->life) continue;
        wick_player_t *p=&wk.p[s->target];
        if (s->life>WK_GUST_LIFE-WK_GUST_HOME_T && wk_ready(s->target)) {
            int x=p->x-s->x,z=p->z-s->z,d=wk_len(x,z);
            if (!d) d=1;
            int u=s->vx,v=s->vz, h=wk_len(u,v), cross=u*z-v*x;
            int turn=wk.phase==3?(int)(WK_GUST_TURN3*FP+.5f):(int)(WK_GUST_TURN*FP+.5f);
            int speed=(int)(WK_GUST_SPEED*FP);
            int vy=(p->y+230-s->y)*h/d;
            s->vy=vy<-90?-90:wk_min(90,vy);
            int flat=speed-s->vy*s->vy/(2*speed);
            if (u*x+v*z>0 && wk_abs(cross)<h*d*turn/256) { u=x; v=z; }
            else {
                if (cross<0) turn=-turn;
                u-=v*turn/256; v+=s->vx*turn/256;
            }
            h=wk_len(u,v);
            if (!h) h=1;
            s->vx=u*flat/h; s->vz=v*flat/h;
        }
        for (int sub=0;sub<2 && s->life;sub++) {
            s->x+=s->vx/2; s->z+=s->vz/2; s->y+=s->vy/2;
            if (s->y<0 || wk_post(s->x,s->z,0) || wk_sq(s->x,s->z)>18*18*FP*FP) { s->life=0; break; }
            for (int c=0;c<MAX_CONNS;c++) if (wk_ready(c)) {
                p=&wk.p[c];
                if (wk_abs(s->y-p->y-230)<282 && wk_sq(s->x-p->x,s->z-p->z)<(int)((WK_GUST_HIT+.3f)*FP)*(int)((WK_GUST_HIT+.3f)*FP)) {
                    if (!p->wind) {
#ifdef WK_GUST_IFRAMES
                        p->wind=WK_GUST_IFRAMES;
#endif
                        wk_hurt(c,WK_GUST_DMG,s->vx,s->vz,128);
                    }
                    s->life=0; break;
                }
            }
        }
        if (s->life && !(--s->life&1))
            wk_trail(s->x,s->y,s->z,s->x+2*s->vx,s->y+2*s->vy,s->z+2*s->vz,0.14f,9,WK_WIND,3);
    }
}

static void wk_rest(int len) {
    static const uint8_t rec[]={WK_GUST_REC,WK_SHOVE_REC,WK_LINE_REC,WK_RING_REC,0,WK_UND_REC,0,WK_PIN_OPEN};
    if (!len) {
        len=rec[wk.act];
        if (wk.phase==3) {
            len=(len*WK_P3_REC+50)/100;
            if (len<WK_P3_REC_MIN) len=WK_P3_REC_MIN;
        }
    }
    wk.state=W_REST; wk.time=len;
    wk_pose(POSE_STAND,false);
    if (wk_bonus()) {
        wk_cue("\u00a7b\u00a7lOPENING!\u00a7r Hit now for 1.5x");
        wk_noise(1225,32);
        wk_trail(wk.x,300,wk.z,wk.x,300,wk.z,0.9f,40,WK_OPEN,len);
    }
}
static void wk_cast(void) {
    static const uint8_t damage[]={0,WK_SHOVE_DMG,WK_LINE_DMG,WK_RING_DMG,WK_RAM_DMG,0,WK_SKY_DMG,WK_PIN_DMG};
    static const uint16_t force[]={0,205,102,102,307,0,154,102};
    int a=wk.act, t=wk.time, fast=wk.phase==3;
    int beat=fast?7:WK_PIN_BEAT;
    int step=fast?(int)(WK_RAM_SPEED*FP*1.3f):(int)(WK_RAM_SPEED*FP);
    int prev=wk.wave, close=-1;
    if (a==W_GUST) {
        int gap=fast?3:WK_GUST_GAP;
        if (!(t%gap)) wk_fire(t/gap);
        if (t>=(W_SHOTS-1)*gap) wk_rest(0);
        return;
    }
    if (a==W_PIN) {
        // Four arms turn a quarter revolution per beat, starting 45 degrees
        // off aim. At impact the same two diagonals are dangerous each time.
        int k=(t+1)%beat, half=beat/2;
        if (!t) wk_arms(0,half,beat,half);
        else if (k==half) wk_arms(half,beat,beat,beat-half);
        else if (!k && t+1<beat*WK_PIN_BEATS) wk_arms(0,half,beat,half);
        if (k) return;
        wk.struck=0;
        wk_sound(wk.cx,225,wk.cz,1054,32);
    }
    if (a==W_SKY) {
        int grow=fast?171:(int)(WK_SKY_GROW*FP);
        if (wk.wave==1) wk_circle(0,6*FP,32,WK_HURT,6*FP/grow);
        wk.wave+=grow;
    }
    if (a==W_RAM) {
        int x=wk.x+step*wk.dx/FP,z=wk.z+step*wk.dz/FP;
        bool post=wk_post(x,z,192);
        if (post || wk_sq(x,z)>14*14*FP*FP) {
            int b=1<<((x>0)+2*(z>0));
            bool ring=post && !(wk.bells&b);
            if (ring) { wk.bells|=b; wk_sound(wk.cx+x/FP,226,wk.cz+z/FP,156,32); }
            wk_rest(ring?WK_RAM_BELL:WK_RAM_STUN);
            return;
        }
        wk.x=x; wk.z=z;
    }
    for (int c=0;c<MAX_CONNS;c++) if (wk_ready(c) && !(wk.struck>>c&1)) {
        wick_player_t *p=&wk.p[c];
        int x=p->x-wk.x,z=p->z-wk.z,d=wk_len(x,z);
        if (!wk_clear(wk.x,wk.z,p->x,p->z)) continue;
        int dot=(x*wk.dx+z*wk.dz)/FP, cross=(z*wk.dx-x*wk.dz)/FP;
        if (a==W_SHOVE) {
            if (d>717 || p->y>3*FP) continue;
        } else if (a==W_RING) {
            if (d<691 || d>1613 || p->y>384) continue;
        } else if (a==W_LINE) {
            int i=0;
            for (;i<MAX_CONNS;i++) if (wk.lines>>i&1) {
                wick_player_t *q=&wk.p[i];
                int u=p->x-q->lx,v=p->z-q->lz;
                if (wk_abs(u*q->ux+v*q->uz)<=1024*FP && wk_abs(u*q->uz-v*q->ux)<=269*FP) {
                    x=q->ux; z=q->uz; break;
                }
            }
            if (i==MAX_CONNS || p->y>640) continue;
        } else if (a==W_RAM) {
            if (dot < -step-128 || dot>154 || wk_abs(cross)>269 || p->y>=4*FP) continue;
            int s=cross<0?-1:1;
            x=wk.dx*3/5-wk.dz*s; z=wk.dz*3/5+wk.dx*s;
        } else if (a==W_PULL) {
            if (d<=640) close=c;
            if (d>=307 && d<=8*FP) player_velocity(c,-x*128/d,0,-z*128/d);
            continue;
        } else if (a==W_SKY) {
            if (d<prev-77 || d>wk.wave+77 || p->y>=231) continue;
        } else {
            if (d<(int)(WK_PIN_R0*FP)-77 || d>1485 || p->y>=231 || wk_abs(wk_abs(dot)-wk_abs(cross))>290) continue;
            int u=x; x=x/2-z; z=z/2+u;
        }
        wk.struck|=1<<c;
        wk_hurt(c,damage[a],x,z,force[a]);
    }
    if (a==W_SKY) { if (wk.wave>=6*FP) wk.wave=0; return; }
    if (a==W_RAM) { if ((t+1)*step>=10*FP) wk_rest(WK_RAM_STUN); return; }
    if (a==W_PULL) {
        if (t+1<WK_UND_T) return;
        if (close>=0) { wk_start(W_SHOVE,close,true); return; }
    }
    if (a!=W_PIN || t+1>=beat*WK_PIN_BEATS) wk_rest(0);
}
static void wk_fight(void) {
    entity_t *e=&entities[0];
    wk_charges();
    if (wk.wave) wk_cast();
    if (wk.state==W_TELL) {
        if (wk.act==W_RAM) {
            e->y=224*FP+128;
            if (wk_ready(wk.target)) wk_aim(&wk.p[wk.target]);
            // The lane swings with the target, then locks for the charge.
            if (wk.time==1) wk_lane(wk.x,wk.z,wk.dx,wk.dz,FP,10*FP,FP,269,
                10*FP/(int)(WK_RAM_SPEED*FP*(wk.phase==3?1.3f:1.f)));
            else if (wk.time%3==1) wk_lane(wk.x,wk.z,wk.dx,wk.dz,FP,9*FP,2*FP,269,3);
        } else if (wk.act==W_SKY) e->y=wk_min(229*FP,e->y+128);
        if (!--wk.time) {
            wk.state=W_CAST;
            if (wk.act==W_SKY) { e->y=224*FP; wk.wave=1; wk_rest(WK_SKY_STUN); wk_noise(843,28); }
            else if (wk.act==W_SHOVE || wk.act==W_LINE || wk.act==W_RING) {
                // gust burst, fangs snap, wind charge burst
                wk_noise(wk.act==W_SHOVE?199:wk.act==W_LINE?529:1612,32);
                if (wk.act!=W_LINE) wk_spark(wk.x,64,wk.z,wk.act==W_RING?25:26);
                else for (int c=0;c<MAX_CONNS;c++) if (wk.lines>>c&1)
                    for (int k=-3;k<=3;k+=2) wk_spark(wk.p[c].lx+k*wk.p[c].ux,128,wk.p[c].lz+k*wk.p[c].uz,23);
                wk_cast();
            }
        }
    } else if (wk.state==W_CAST) {
        wk_cast();
        if (wk.state==W_CAST) wk.time++;
    } else {
        e->y=224*FP+(wk_bonus()?0:W_HOVER);
        if (!wk_bonus()) {
            int x=wk.gx-wk.x,z=wk.gz-wk.z,d=wk_len(x,z);
            if (d>0) {
                int step=wk_min(d,(int)(WK_GLIDE*FP));
                x=wk.x+x*step/d; z=wk.z+z*step/d;
                if (!wk_post(x,z,192)) { wk.x=x; wk.z=z; }
            }
        }
        if (!--wk.time) {
            if (wk.state==W_IDLE) wk_pick();
            else {
                wk.state=W_IDLE; wk_glide();
                wk.time=wk.phase==1?WK_IDLE_P1:wk.phase==2?WK_IDLE_P2:WK_IDLE_P3;
            }
        }
    }
    wk_motion();
    for (int c=0;c<MAX_CONNS;c++) if (wk_ready(c)) {
        wick_player_t *p=&wk.p[c];
        if (!wk_bonus() && wk_sq(p->x-wk.x,p->z-wk.z)<9*FP*FP) p->hug=wk_min(p->hug+1,255);
        else p->hug-=wk_min(p->hug,2);
        p->perch=p->y>640?wk_min(p->perch+1,255):0;
        if (!wk_pending() && !wk.forced && !wk_bonus() &&
            (p->perch>=WK_PERCH_T || p->hug>=(wk.phase==3?WK_HUG_T*7/10:WK_HUG_T))) {
            wk.forced=1;
            wk_start(p->perch>=WK_PERCH_T?W_RAM:W_SHOVE,c,false);
        }
    }
}

static void wk_question(void) {
    static const char *const q[]={"is the fire in?","did somebody feed them?","are the roots holding?",
        "is it dark enough?","you'll stay?"};
    if (wk.rings<5) wk_cue(q[wk.rings]);
    // Stable across retries, independent of the combat RNG.
    unsigned r=g_world.seed;
    wk.lit=r&3;
    for (int i=0;i<wk.rings;i++) { r=r*1664525+1013904223; wk.lit=(wk.lit+1+r%3)&3; }
    wk.time=0;
}
static void wk_finish(int c) {
    g_game.story.asleep=1;
    if (!persist_save()) { g_game.story.asleep=0; return; }
    entity_remove(0);
    entity_spawn(0,ENT_ALLAY,wk.cx*FP+wk.p[c].x,225*FP,wk.cz*FP+wk.p[c].z,1);
    wb_text(pk(0x6b),"i've got you"); wk_send();
    for (int j=0;j<MAX_CONNS;j++) wick_leave(j);
    wk.state=W_EMPTY;
    story_finish();
}
static void wk_song(void) {
    entity_t *e=&entities[0];
    wk.time++;
    if (wk.state==W_SONG) {
        if (!(s_tick%6)) wk_spark(wk_bx(wk.lit)*FP+128,702,wk_bz(wk.lit)*FP+128,19);
        if (wk.rings<3) {
            if (wk.time==134) {
                for (int c=0;c<MAX_CONNS;c++) if (wk_ready(c)) {
                    wk.gx=wk.p[c].x; wk.gz=wk.p[c].z; break;
                }
                wk_cue("Gale - move!");
            }
            if (wk.time>=134 && !(wk.time%3)) wk_spark(wk.gx,256,wk.gz,23);
            if (wk.time==160) {
                for (int c=0;c<MAX_CONNS;c++) if (wk_ready(c)) {
                    wick_player_t *p=&wk.p[c];
                    if (wk_sq(p->x-wk.gx,p->z-wk.gz)<9*FP*FP && wk_clear(0,0,p->x,p->z))
                        wk_hurt(c,wk_min(4,s_conn[c].life.health-1),p->x,p->z,140);
                }
                wk.time=0;
            }
        } else if (wk.rings<5) {
            int d=(wk_abs((wk.time%700)-350)-175)*20;
            for (int i=0;i<2;i++) {
                int x=i?d:0,z=i?0:d;
                if (!(s_tick%4)) wk_spark(x,300,z,23);
                for (int c=0;c<MAX_CONNS;c++) if (wk_ready(c) && wk_sq(wk.p[c].x-x,wk.p[c].z-z)<384*384)
                    player_velocity(c,i?0:30,0,i?30:0);
            }
        }
    } else if (wk.state==W_ROLL) {
        wk.z-=26;
        if (wk.z<=-17*FP) { wk.state=W_FALL; wk.time=0; }
    } else if (wk.state==W_FALL) {
        e->y=225*FP-wk.time*FP/20;
        if (wk.time==300) { wk.state=W_LIFT; wk.time=0; wk_cue("...please catch me..."); }
    } else if (wk.state==W_LIFT) {
        e->y+=96;
        if (wk.time==40) {
            wk.time=0;
            if (++wk.falls==2) wk.state=W_WAIT;
            else { wk.z=-15*FP; wk.state=W_ROLL; }
        }
    } else {
        for (int c=0;c<MAX_CONNS;c++) if (wk_ready(c)) {
            wk.x=wk.p[c].x; wk.z=wk.p[c].z; e->y=225*FP;
            if (s_tick-s_conn[c].swung_at<=1) wk_finish(c);
            break;
        }
    }
}
// Quarter-turn symmetry and a parabolic sine approximation, byte angles.
static int wk_sin(int a) {
    int v=a&127;
    return (a&128?-1:1)*v*(128-v)/16;
}
static bool wk_catch(int c) {
    conn_t *p=&s_conn[c];
    int yaw=angle_byte(p->yaw), pitch=angle_byte(p->pitch);
    int x=wk.cx*FP+wk.p[c].x,y=(int)(p->y*FP)+415,z=wk.cz*FP+wk.p[c].z;
    entity_t *e=&entities[0];
    int dx=e->x-x,dy=e->y+FP-y,dz=e->z-z;
    int d=wk_len(wk_len(dx,dz),dy);
    if (d>32*FP) return false;
    int h=d*wk_sin(pitch+64)/FP;
    dx+=h*wk_sin(yaw)/FP; dz-=h*wk_sin(yaw+64)/FP; dy+=d*wk_sin(pitch)/FP;
    return wk_sq(dx,dz)+dy*dy<=4*FP*FP && combat_los(x,y,z,e->x,e->y+FP,e->z);
}
static bool wick_use(int c,int item,int x,int y,int z) {
    conn_t *p=&s_conn[c];
    if (!wk.steps || g_game.story.asleep || p->awaiting_tp) return false;
    if (!wick_active(c)) {
        if (item!=I_LOG || !p->sneaking || wk.steps<40 || p->y>=184) return false;
        int r=g_world.islands[g_game.story.sanctuary].reach;
        if (fabs(p->x-wk.cx)>r || fabs(p->z-wk.cz)>r) return false;
        if (g_game.story.boss_phase) wk_port(c,0,224,18);
        else wk_port(c,0,185,57);
        return true;
    }
    if (!wk_ready(c)) return true;
    if (wk.state==W_WAIT || ((wk.state==W_FALL || wk.state==W_LIFT) &&
        (item==I_HOOK || item==I_LONG_HOOK) && wk_catch(c))) {
        wk_finish(c);
        return true;
    }
    if (wk.state!=W_SONG || y!=226 || x!=wk.cx+wk_bx(wk.lit) || z!=wk.cz+wk_bz(wk.lit)) return false;
    // Use the live packet position. The player might have moved since the
    // last AI tick. The server already checked block reach before this hook.
    int u=(int)(p->x*FP)-wk.cx*FP,v=(int)(p->z*FP)-wk.cz*FP;
    int dx=(x-wk.cx)*FP+128,dz=(z-wk.cz)*FP+128;
    if (wk.last_ring!=s_tick && p->y==W_FLOOR && wk_sq(dx-u,dz-v)<=9*FP*FP && wk_clear(u,v,dx,dz)) {
        wk.last_ring=s_tick;
        wk_sound(x,y,z,156,22+4*wk.rings);
        wk.rings++;
        wk_bar(2);
        if (wk.rings==6) { wk.state=W_ROLL; wk.time=0; }
        else wk_question();
    }
    return true;
}
static int wk_hp(int phase) {
    static const uint8_t pct[]={0,100,(int)(WK_P2_FRAC*100+.5f),(int)(WK_P3_FRAC*100+.5f),0};
    return entities[0].max_hp*pct[phase]/100;
}
static void wk_change(int phase) {
    wk.state=W_CHANGE; wk.time=1; wk.phase=phase;
    wk.rings=wk.wave=wk.struck=wk.bells=wk.falls=wk.forced=wk.repeats=0;
    memset(wk.shots,0,sizeof wk.shots);
    memset(wk.bag,0,sizeof wk.bag);
    memset(wk.dmg,0,sizeof wk.dmg);
    entities[0].hp=phase==4?1:wk_hp(phase);
    wk_pose(POSE_STAND,false);
}
static bool wick_hit(int c,int damage) {
    if (!wk_ready(c) || wk.state<=W_CHANGE || damage<=0) return false;
    if (wk.state==W_WAIT) { wk_finish(c); return false; }
    if (wk.phase==4 || (wk_pending() && (wk.act==W_RAM || wk.act==W_SKY))) return false;
    if (wk_bonus()) damage+=damage/2;
    s_conn[c].active_at=s_tick;
    wk.dmg[s_tick%100]+=wk_min(damage,120);
    if ((int)entities[0].hp-damage<=wk_hp(wk.phase+1)) wk_change(wk.phase+1);
    else { entities[0].hp-=damage; wk_bar(2); }
    return true;
}
static void wk_checkpoint(void) {
    int old=g_game.story.boss_phase;
    if (old!=wk.phase) {
        if (--wk.time) return;
        g_game.story.boss_phase=wk.phase;
        if (!persist_save()) { g_game.story.boss_phase=old; wk.time=100; wk_cue("Save failed. Retrying..."); return; }
        wk.time=WK_TRANSITION;
        for (int c=0;c<MAX_CONNS;c++) {
            if (wick_active(c)) { wk_bar(1); pk_send(c); }
            else if (s_conn[c].in_world && !s_conn[c].gamemode && s_conn[c].life.health && wk_member(c)>=0) {
                wk.live|=1<<c;
                wk_land(c,wk_member(c));
            }
        }
        wk_bar(0);
    }
    wk.x-=wk.x/wk.time; wk.z-=wk.z/wk.time;
    entities[0].y=224*FP+W_HOVER;
    if (!--wk.time) {
        if (wk.phase==4) {
            wk.state=W_SONG; wk_question();
            system_chat(-1,"Ring the bell with the sparks.");
            entities[0].y=225*FP;
        } else { wk.state=W_IDLE; wk.time=1; }
    }
}
static void wk_begin(void) {
    wk.n=0;
    for (int c=0;c<MAX_CONNS;c++) if (wick_active(c)) {
        int i=wk.n++;
        strcpy(wk.crew[i].name,s_conn[c].name);
        wk.crew[i].soups=WK_SOUP_CREDITS; wk.crew[i].ate=s_tick-WK_SOUP_CD;
        wk_land(c,i);
    }
    wk.x=wk.z=0;
    entity_spawn(0,ENT_WICK,wk.cx*FP,224*FP+W_HOVER,wk.cz*FP,WK_HP_BASE+(wk.n-1)*WK_HP_PER);
    int phase=g_game.story.boss_phase;
    wk_change(phase?phase:1);
    if (phase) { wk.time=WK_TRANSITION; wk_bar(0); }
}
static void wk_roster(void) {
    unsigned stairs=0;
    for (int c=0;c<MAX_CONNS;c++) {
        conn_t *p=&s_conn[c];
        if (!p->in_world || p->gamemode || !p->life.health) { wick_leave(c); continue; }
        // A client withholding teleport confirmation must not hold the
        // attempt open indefinitely, immune to every attack.
        wick_player_t *a=&wk.p[c];
        if (p->awaiting_tp) {
            if (wick_active(c) && ++a->waiting>=200) wick_leave(c);
            continue;
        }
        a->waiting=0;
        if (fabs(p->x-wk.cx)>21 || fabs(p->z-wk.cz)>60 || p->y<184 || p->y>240) {
            if (wick_active(c)) wick_void(c);
            continue;
        }
        int x=(int)(p->x*FP)-wk.cx*FP,z=(int)(p->z*FP)-wk.cz*FP,y=(int)(p->y*FP)-224*FP;
        int r=wk_sq(x,z);
        bool on=y>=0 && y<=8*FP && r<=16*16*FP*FP;
        if (!wick_active(c)) {
            if (wk_abs(x)<=2*FP && z>=16*FP && z<=59*FP) stairs|=1<<c;
            if (!on) continue;
            if (wk.state>W_JOIN) { wk_port(c,0,224,18); continue; }
            wk.live|=1<<c;
            system_chat(c,"No building. Falls hurt. Death sits out a phase. Sneak on north amethyst 3s to retreat.");
        }
        if (a->shield) a->shield--;
        if (a->hook) a->hook--;
        if (a->wind) a->wind--;
        if (y<0 || y>8*FP || a->perch>=WK_PERCH_T+20 || r>4480*4480 ||
            (r>16*16*FP*FP && !y) || (y<6*FP && wk_post(x,z,0))) {
            a->perch=0;
            wick_void(c); continue;
        }
        a->vx=x-a->x; a->vz=z-a->z;
        a->x=x; a->z=z; a->y=y;
        if (!p->sneaking || wk_sq(x,z+12*FP)>4*FP*FP || y) a->retreat=0;
        else if (++a->retreat>=60) { wick_leave(c); wk_port(c,0,224,18); }
    }
    if (!wk.live) {
        if (wk.state>W_JOIN) entity_remove(0);
        wk.state=W_EMPTY; wk.phase=0;
    } else if (wk.state==W_EMPTY) {
        wk.state=W_JOIN; wk.join=0; wk.stairs=stairs;
    } else if (wk.state==W_JOIN && (++wk.join>=300 || (wk.join>=60 && !(wk.stairs&~wk.live)))) wk_begin();
}
static void wick_tick(void) {
    if (g_game.story.boilers!=7) return;
    if (g_game.story.ended) {
        if (wk.steps) { wk.steps=0; world_layers[LAYER_WICK]=(world_layer_t){0}; game_refresh(); }
        return;
    }
    if (g_game.story.asleep) return;
    if (!wk.steps) {
        wk_open(); game_refresh();
        system_chat(-1,"Cloud steps! Sneak-use your Log on the sanctuary to climb.");
    }
    if (wk.steps<40) {
        if (wk.steps && s_tick%3) return;
        int i=wk.steps++;
        for (int j=-1;j<=1;j++) block_update_all(wk.cx+j,184+i,wk.cz+57-i,B_WHITE_WOOL);
        wk_sound(wk.cx,184+i,wk.cz+57-i,1054,18+i);
        if (wk.steps==40) for (int j=-1;j<=1;j++) for (int z=16;z<=17;z++) block_update_all(wk.cx+j,223,wk.cz+z,B_WHITE_WOOL);
        return;
    }
    wk_roster();
    if (wk.state<=W_JOIN) return;
    wk.dmg[(s_tick+1)%100]=0;
    if (wk.state==W_CHANGE) wk_checkpoint();
    else if (wk.state>=W_SONG) wk_song();
    else wk_fight();
    if (wk.state!=W_EMPTY) { entities[0].x=wk.cx*FP+wk.x; entities[0].z=wk.cz*FP+wk.z; }
}
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
