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
    static const char *const names[]={"Gust Burst - weave","Shove - back up","Pressure Line - sidestep",
        "Gale Ring - inside 3 or beyond 6","Keel Ram - armored! Dodge","Undertow - run",
        "Skyfall - armored! Jump the ring","Pinwheel - jump on the beat"};
    int t=chain?WK_SHOVE_CHAIN:tell[a];
    wk.state=W_TELL; wk.act=a; wk.time=wk.phase==3?(t*WK_P3_TELL+50)/100:t;
    wk.repeats=c==wk.target ? wk_min(2,wk.repeats+1) : 1;
    wk.target=c; wk.struck=wk.lines=0; wk.used[a]=s_tick;
    if (!chain && wk.bag[a]) wk.bag[a]--;
    for (int j=0;j<MAX_CONNS;j++) if (wk_ready(j)) {
        wick_player_t *p=&wk.p[j];
        wk_aim(p);
        p->lx=p->x; p->lz=p->z; p->ux=wk.dx; p->uz=wk.dz;
        wk.lines|=1<<j;
        if (a==W_SHOVE) p->hug=0;
        if (a==W_LINE) for (int k=-4;k<=4;k+=2) wk_spark(p->x+k*wk.dx,48,p->z+k*wk.dz,19);
    }
    wk_aim(&wk.p[c]);
    wk_cue(names[a]);
    wk_sound(wk.cx+wk.x/FP,226,wk.cz+wk.z/FP,1054,18+a*4);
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
            wk.bag[W_GUST]=2;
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
    int c=wk.target;
    for (int i=0;i<MAX_CONNS && !wk_ready(c);i++) c=(c+1)%MAX_CONNS;
    if (!wk_ready(c)) return;
    wk_aim(&wk.p[c]);
    int f=fan[idx], m=128-f*f/256;
    wick_charge_t *s=&wk.shots[idx];
    *s=(wick_charge_t){wk.x,W_HOVER+358,wk.z,(wk.dx*m-wk.dz*f)/128,0,
        (wk.dz*m+wk.dx*f)/128,WK_GUST_LIFE,c};
    for (int i=0;i<MAX_CONNS;i++) { c=(c+1)%MAX_CONNS; if (wk_ready(c)) break; }
    wk.target=c;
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
            int turn=wk.phase==3?31:22;
            int speed=wk.phase==3?(int)(WK_GUST_SPEED*FP*1.15f):(int)(WK_GUST_SPEED*FP);
            int vy=(p->y+230-s->y)*h/d;
            s->vy=vy<-90?-90:wk_min(90,vy);
            int flat=wk_len(speed,0)-s->vy*s->vy/(2*speed);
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
                if (wk_abs(s->y-p->y-230)<282 && wk_sq(s->x-p->x,s->z-p->z)<103*103) {
                    wk_hurt(c,WK_GUST_DMG,s->vx,s->vz,128);
                    s->life=0; break;
                }
            }
        }
        if (s->life && (--s->life&1)) wk_spark(s->x,s->y,s->z,24);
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
    if (wk_bonus()) wk_cue("Opening! 1.5x");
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
        if ((t+1)%beat) return;
        wk.struck=0;
        wk_sound(wk.cx,225,wk.cz,1054,32);
    }
    if (a==W_SKY) {
        wk.wave+=fast?171:(int)(WK_SKY_GROW*FP);
        for (int i=0;i<4;i++) wk_spark(wk.x+wk_pad[i][0]*wk.wave/12,32,wk.z+wk_pad[i][1]*wk.wave/12,24);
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
        } else if (wk.act==W_SKY) e->y=wk_min(229*FP,e->y+128);
        if (!--wk.time) {
            wk.state=W_CAST;
            if (wk.act==W_SKY) { e->y=224*FP; wk.wave=1; wk_rest(WK_SKY_STUN); }
            else if (wk.act==W_SHOVE || wk.act==W_LINE || wk.act==W_RING) wk_cast();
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
    for (int c=0;c<MAX_CONNS;c++) if (wk_ready(c)) {
        wick_player_t *p=&wk.p[c];
        if (!wk_bonus() && wk_sq(p->x-wk.x,p->z-wk.z)<9*FP*FP) p->hug=wk_min(p->hug+1,255);
        else p->hug-=wk_min(p->hug,2);
        p->perch=p->y>640?wk_min(p->perch+1,255):0;
        if (!wk_pending() && !wk.forced && !wk_bonus() &&
            (p->perch>=WK_PERCH_T || p->hug>=(wk.phase==3?WK_HUG_T*7/10:WK_HUG_T))) {
            wk.forced=1;
            wk_start(p->perch>=WK_PERCH_T?W_RAM:W_SHOVE,c,false);
            p->perch=0;
        }
    }
}
