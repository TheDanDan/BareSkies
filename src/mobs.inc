// Ordinary hostiles, slots 1..8. Coordinates are FP except column probes,
// home (block centres) and spawn candidates. Countdown timers survive tick wrap.
#include "mob_ai/ai.c"
#include "mob_ai/weights.h"

enum { M_SEEK, M_TELL, M_RECOVER, M_STUN, M_CHARGE, M_FROZEN, M_GRACE,
       M_PRESSURE, M_OPEN, M_DORMANT, M_HOME, M_VENT };
enum { M_SHOVE, M_GAFF, M_LUNGE, M_RUSH, M_GORE, M_VOLLEY, M_PUFF };
// Same wire adapter bits as EF_* in the combat stream.
enum { M_FIRE=1, M_AGGRO=2, M_ALT=4, M_GLOW=8 };
typedef struct {
    int32_t eid;
    int16_t hx,hz, dx,dz, kx,kz; // home, aim (unit FP), impulse per tick
    uint16_t best;
    int8_t target, challenger, script; // script -2 ambient, -1 wave, >=0 chase player
    uint8_t island,phase,hy, state,left,attack,cd[2],immune, hitmask;
    uint8_t action,age,stall,alone,swap, impulse,first,rem, climb,posted;
    union {
        uint8_t gaff;
        struct { uint8_t seen, watched, pressure; } ck;
        struct { uint8_t bits[10],head,count; } st;
    };
} mob_t;
typedef struct {
    int x,y,z, ox,oz;
    int16_t vx,vy,vz;
    uint8_t life,owner;
} mob_bolt_t;
typedef struct {
    int x,y,z, eid,tp;
    int8_t island;
    uint8_t grace,yaw,pitch,eligible;
} mob_player_t;
static mob_t mob_slots[9];
static mob_bolt_t mob_bolts[5];
static mob_player_t mob_players[MAX_CONNS];
static uint32_t mob_seed;
_Static_assert(sizeof(mob_t) <= 96 && MAX_CONNS <= 8, "mob slot or hit mask");
_Static_assert(sizeof mob_ai_deckhand_w + sizeof mob_ai_caulker_w +
               sizeof mob_ai_bolter_w + sizeof mob_ai_stoker_w <= 4096, "ordinary weights");

static const struct {
    uint8_t hp, speed, range, cap, kb; // speed in tenths of a block/sec
    uint16_t loot;
    const int8_t *weights;
} mob_type[] = {
    [ENT_DECKHAND] = {32,45,16,4,20,I_STICK,mob_ai_deckhand_w},
    [ENT_CAULKER]  = {48,45,20,1, 0,I_STICK,mob_ai_caulker_w},
    [ENT_BOLTER]   = {60,35,18,2,13,I_COAL,mob_ai_bolter_w},
    [ENT_STOKER]   = {40,25,18,3,64,I_COAL,mob_ai_stoker_w}
};
static const struct {
    uint8_t wind,cd,recover,dmg,slot;
    uint16_t sound;
} mob_move[] = {
    [M_SHOVE]  = {14,40,20,4,0,784}, [M_GAFF] = {24,80,30,2,1,273},
    [M_LUNGE]  = {16,60,20,10,0,380},[M_RUSH] = {20,50,30,10,0,741},
    [M_GORE]   = {16,50,15,8,1,741}, [M_VOLLEY]={20,0,36,8,0,167},
    [M_PUFF]   = {16,100,20,8,1,167}
};

static int mob_abs(int x) { return x < 0 ? -x : x; }
static int mob_len(int x,int z) {
    // Scale first for non-local distances (island tests, nearest ally).
    if (mob_abs(x) > 32767 || mob_abs(z) > 32767)
        return 32 * mob_len(x/32,z/32);
    unsigned n = x*x + z*z, r = 0;
    for (unsigned b=1u<<30; b; b>>=2) {
        if (n >= r+b) { n -= r+b; r = (r>>1)+b; }
        else r >>= 1;
    }
    return (int)r;
}
static int mob_unit(int x,int d) { return d ? x*FP/d : 0; }
static int mob_sin(uint8_t a) {
    static const int16_t q[] = {0,25,50,74,98,121,142,162,181,198,213,226,237,245,251,255,256};
    int i = ((a+2)>>2)&31;
    int v = q[i>16 ? 32-i : i];
    return a & 128 ? -v : v;
}
static uint8_t mob_yaw(int x,int z) {
    int ax=mob_abs(x), az=mob_abs(z);
    if (!(ax|az)) return 0;
    int a = ax <= az ? 32*ax/az : 64-32*az/ax;
    if (z < 0) a=128-a;
    return x > 0 ? -a : a;
}
static void mob_aim(int s,int x,int z) {
    mob_t *m=&mob_slots[s];
    int d=mob_len(x,z);
    if (!d) return;
    m->dx=mob_unit(x,d); m->dz=mob_unit(z,d);
    entities[s].yaw=mob_yaw(x,z);
}

// Direct-mapped cache of generated terrain only. Always read current layers
// and edits, even when a player builds a wall in the middle of a cast.
typedef struct {
    int16_t x,z;
    int8_t id;
    uint8_t y,top,valid;
    uint16_t cells[8];
} mob_column_t;
static mob_column_t mob_cache[64];
static uint16_t mob_phases;
static mob_column_t *mob_column(int x,int y,int z) {
    mob_column_t *col=&mob_cache[((unsigned)x*37u+(unsigned)z*11u)&63];
    if (!col->valid || col->x!=x || col->z!=z || (unsigned)(y-col->y)>=8) {
        int top;
        col->x=x; col->z=z; col->valid=1;
        col->y=y<4 ? 0 : y>252 ? 248 : y-4;
        col->id=world_probe_column(x,col->y,z,col->cells,&top);
        col->top=top<0 ? 0 : top;
    }
    return col;
}
static bool mob_solid(int x,int y,int z) {
    if ((unsigned)y >= WORLD_HEIGHT) return false;
    int b=-1;
    for (int i=LAYER_COUNT-1; i>=0 && b<0; --i)
        if (world_layers[i].block) b=world_layers[i].block(x,y,z);
    if (b<0) b=edits_get(x,y,z);
    if (b<0) {
        mob_column_t *col=mob_column(x,y,z);
        b=col->cells[y-col->y];
    }
    if (cushions_fall(b)) return false;
    switch (b) {
    case B_AIR: case B_SHORT_GRASS: case B_FERN: case B_DEAD_BUSH: case B_DANDELION:
    case B_POPPY: case B_CORNFLOWER: case B_AZURE_BLUET: case B_LILY_OF_THE_VALLEY:
    case B_RED_MUSHROOM: case B_BROWN_MUSHROOM: case B_GLOW_LICHEN: case B_PINK_PETALS:
    case B_CRIMSON_ROOTS: case B_WARPED_ROOTS: case B_CRIMSON_FUNGUS: case B_WARPED_FUNGUS:
    case B_HANGING_ROOTS: case B_SNOW_LAYER: return false;
    default: return true;
    }
}
static bool mob_clear(int kind,int x,int y,int z,int height) {
    int r=kind==ENT_BOLTER ? 179 : 77;
    for (int i=(x-r)>>8; i<=(x+r-1)>>8; ++i)
        for (int j=(z-r)>>8; j<=(z+r-1)>>8; ++j)
            for (int h=y; h<y+height; ++h)
                if (mob_solid(i,h,j)) return false;
    return true;
}

static void mob_remove(int s) {
    for (int i=0;i<5;i++) if (mob_bolts[i].owner==s) mob_bolts[i].life=0;
    entity_remove(s);
    mob_slots[s]=(mob_t){0};
}

// One substep. Sweep the union of the old and new footprint at corners.
// -1 unsupported, 0 blocked, 1 success. Only forced movement may fall.
static int mob_step(int s,int dx,int dz,bool charge) {
    entity_t *e=&entities[s];
    mob_t *m=&mob_slots[s];
    int k=e->kind, x=e->x+dx, z=e->z+dz, y=e->y>>8;
    int h=y, floor=y-1;
    bool checked=false;
    if (k==ENT_STOKER) {
        while (floor>=y-6 && !mob_solid(x>>8,floor,z>>8)) --floor;
        if (floor<y-6) return -1;
        int goal=floor+3;
        h+= (goal>y)-(goal<y);
        if (h>y && !mob_clear(k,x,h,z,2)) h=y;
    } else {
        checked=true;
        if (!mob_clear(k,x,h,z,2)) {
            if (charge) return 0;
            int limit=k==ENT_CAULKER ? 6 : 1;
            for (++h; h<=y+limit; ++h)
                if (mob_clear(k,x,h,z,2)) break;
            if (h>y+limit || !mob_clear(k,e->x,y+2,e->z,h-y)) return 0;
            if (h>y+1) {
                if (m->climb+h-y>6) return 0;
                for (int n=y;n<h;n++) if (mob_clear(k,x,n,z,1)) return 0;
                ++m->climb; e->y+=FP;
                return 1;
            }
        }
        if (h==y) {
            if (!mob_solid(x>>8,y-1,z>>8)) {
                if (charge) return -1;
                while (!mob_solid(x>>8,h-1,z>>8)) {
                    if (h<=y-3) return -1;
                    --h;
                }
                // Stay on the upper step until the trailing edge clears.
                while (h<y && !mob_clear(k,x,h,z,y-h)) ++h;
            }
        }
    }
    if ((!checked || h!=y) && !mob_clear(k,x,h,z,2)) return 0;
    int sweep=h>y ? h : y;
    if (dx && dz) {
        // Only the two trailing corners of the swept box can extend
        // beyond both endpoint footprints.
        int r=k==ENT_BOLTER ? 179 : 77;
        int oldx=(e->x+(dx>0 ? -r : r-1))>>8, oldz=(e->z+(dz>0 ? -r : r-1))>>8;
        int newx=(x+(dx>0 ? r-1 : -r))>>8, newz=(z+(dz>0 ? r-1 : -r))>>8;
        if (oldx!=newx && oldz!=newz &&
            (mob_solid(oldx,sweep,newz) || mob_solid(oldx,sweep+1,newz) ||
             mob_solid(newx,sweep,oldz) || mob_solid(newx,sweep+1,oldz))) return 0;
    }
    m->climb=0; e->x=x; e->z=z; e->y=h*FP;
    return 1;
}
static void mob_steer(int s,int gx,int gz,int speed) {
    entity_t *e=&entities[s];
    mob_t *m=&mob_slots[s];
    int x=gx-e->x,z=gz-e->z,d=mob_len(x,z);
    if (d<76) return;
    if (!speed) {
        int v=mob_type[e->kind].speed*FP+m->rem;
        speed=v/200; m->rem=v%200;
    }
    x=x*speed/d; z=z*speed/d;
    for (int i=0;i<5;i++) {
        int a=i==0 ? 0 : i==1 ? 32 : i==2 ? -32 : i==3 ? 64 : -64;
        int sn=mob_sin(a),cs=mob_sin(a+64);
        int dx=(x*cs-z*sn)/FP,dz=(z*cs+x*sn)/FP;
        if (mob_step(s,dx,dz,false)>0) {
            if (m->state!=M_TELL) e->yaw=mob_yaw(dx,dz);
            return;
        }
    }
}

static void mob_send(int x,int z) {
    for (int c=0;c<MAX_CONNS;c++) {
        conn_t *p=&s_conn[c];
        if (p->in_world && mob_abs(mob_players[c].x-x)<=48*FP &&
            mob_abs(mob_players[c].z-z)<=48*FP) pk_send(c);
    }
}
// Protocol 772, minecraft-data sound registry index + 1, hostile category.
static void mob_sound(int s,int sound) {
    entity_t *e=&entities[s];
    wbuf_t *w=pk(0x6e);
    wb_varint(w,sound+1); wb_varint(w,5);
    wb_i32(w,e->x>>5); wb_i32(w,e->y>>5); wb_i32(w,e->z>>5);
    wb_f32(w,1); wb_f32(w,1); wb_i64(w,s_tick);
    mob_send(e->x,e->z);
}
static void mob_flame(const mob_bolt_t *b) {
    wbuf_t *w=pk(0x29);
    wb_bool(w,false); wb_bool(w,false);
    wb_f64(w,(double)b->x/FP); wb_f64(w,(double)b->y/FP); wb_f64(w,(double)b->z/FP);
    for (int i=0;i<4;i++) wb_f32(w,0);
    wb_i32(w,2); wb_varint(w,31);
    mob_send(b->x,b->z);
}

static bool mob_ray(int s,int c) {
    entity_t *e=&entities[s]; mob_player_t *p=&mob_players[c];
    return combat_los(e->x,e->y+230,e->z,p->x,p->y+230,p->z);
}
static bool mob_owner(const mob_t *m,const mob_player_t *p) {
    // A posted gangway may extend past the generated footprint.
    return p->eligible && (p->island==m->island || (m->posted && p->island<0));
}
static void mob_damage(int s,int c,int dx,int dz,int kb) {
    mob_t *m=&mob_slots[s];
    if (m->attack!=M_VOLLEY && (m->hitmask & (1<<c))) return;
    m->hitmask |= 1<<c;
    // Horizontal impulse decays in the client. Send one velocity via combat,
    // which also owns Anchor suppression, hurt cooldown and knockback gates.
    int d=mob_len(dx,dz);
    damage_t hit={s,mob_move[m->attack].dmg,mob_unit(dx,d)*kb/5,
                  kb ? 65 : 0,mob_unit(dz,d)*kb/5,false};
    if (combat_damage(c,hit)) mob_players[c].eligible=0;
}
static void mob_fire(int s,int c) {
    entity_t *e=&entities[s]; mob_player_t *p=&mob_players[c];
    int x=p->x-e->x,y=p->y-e->y,z=p->z-e->z,d=mob_len(mob_len(x,z),y);
    if (!d || d>32*FP) return;
    for (int i=0;i<5;i++) if (!mob_bolts[i].life) {
        mob_bolts[i]=(mob_bolt_t){e->x,e->y+230,e->z,e->x,e->z,
            x*269/d,y*269/d,z*269/d,28,s};
        return;
    }
}
static void mob_projectiles(void) {
    for (int i=0;i<5;i++) {
        mob_bolt_t *b=&mob_bolts[i];
        if (!b->life) continue;
        int s=b->owner;
        if (!entities[s].kind) { b->life=0; continue; }
        for (int n=0;n<2 && b->life;n++) {
            int x=b->x+((b->vx+n)>>1),y=b->y+((b->vy+n)>>1),z=b->z+((b->vz+n)>>1);
            if (!combat_los(b->x,b->y,b->z,x,y,z)) { b->life=0; break; }
            b->x=x; b->y=y; b->z=z;
            if (mob_len(x-b->ox,z-b->oz)<4*FP) continue;
            for (int c=0;c<MAX_CONNS;c++) {
                mob_player_t *p=&mob_players[c];
                if (!mob_owner(&mob_slots[s],p) ||
                    mob_abs(y-p->y-230)>=FP || mob_len(p->x-x,p->z-z)>=154 ||
                    !combat_los(x,y,z,p->x,p->y+230,p->z)) continue;
                mob_damage(s,c,b->vx,b->vz,1);
                b->life=0; break;
            }
        }
        if (b->life) { mob_flame(b); --b->life; }
    }
}
static void mob_begin(int s,int attack) {
    mob_t *m=&mob_slots[s]; entity_t *e=&entities[s];
    mob_player_t *p=&mob_players[m->target];
    m->state=M_TELL; m->left=mob_move[attack].wind;
    m->attack=attack; m->hitmask=m->stall=0;
    mob_aim(s,p->x-e->x,p->z-e->z);
    e->flags=(e->flags&M_ALT) | M_AGGRO | (attack==M_VOLLEY ? M_FIRE : M_GLOW);
    mob_sound(s,mob_move[attack].sound);
}
static void mob_cooldown(int s) {
    mob_t *m=&mob_slots[s];
    m->cd[mob_move[m->attack].slot]=mob_move[m->attack].cd;
    if (m->attack==M_GAFF) m->gaff=0;
    if (m->attack==M_PUFF) memset(&m->st,0,sizeof m->st);
    entities[s].flags&=M_ALT;
    m->age=0;
}
static void mob_resolve(int s) {
    mob_t *m=&mob_slots[s]; entity_t *e=&entities[s];
    int c=m->target;
    mob_player_t *p=&mob_players[c];
    int x=p->x-e->x,z=p->z-e->z,d=mob_len(x,z),r=mob_len(d,p->y-e->y);
    int dot=m->dx*x+m->dz*z;
    mob_cooldown(s);
    m->state=M_RECOVER; m->left=mob_move[m->attack].recover;
    switch (m->attack) {
    case M_SHOVE:
        if (r<=819 && (d<103 || dot>=181*d) && mob_ray(s,c))
            mob_damage(s,c,m->dx,m->dz,m->first ? 2 : 4);
        break;
    case M_GAFF:
        if (d<=6*FP && r<=9*FP && mob_ray(s,c)) mob_damage(s,c,-x,-z,3);
        break;
    case M_LUNGE:
        if (r<=870 && (d<103 || dot>=128*d) && mob_ray(s,c))
            mob_damage(s,c,m->dx,m->dz,0);
        else { m->state=M_OPEN; m->left=40; }
        break;
    case M_GORE:
        if (r<=998 && mob_ray(s,c)) mob_damage(s,c,x,z,2);
        break;
    case M_RUSH:
        m->state=M_CHARGE; m->left=22; break;
    case M_VOLLEY:
        m->state=M_VENT; m->left+=16; mob_fire(s,c); break;
    case M_PUFF:
        if (d<=4*FP && r<=5*FP && mob_ray(s,c)) mob_damage(s,c,x,z,2);
        m->impulse=12; m->kx=-m->dx/2; m->kz=-m->dz/2;
        break;
    }
}
static void mob_charge(int s) {
    mob_t *m=&mob_slots[s]; entity_t *e=&entities[s];
    for (int c=0;c<MAX_CONNS;c++) {
        mob_player_t *p=&mob_players[c];
        if (!mob_owner(m,p) || mob_abs(p->y-e->y)>=384) continue;
        int x=p->x-e->x,z=p->z-e->z;
        int a=(x*m->dx+z*m->dz)/FP;
        if (a>=-128 && a<=416 && mob_abs(z*m->dx-x*m->dz)<FP*FP && mob_ray(s,c)) {
            mob_damage(s,c,m->dx,m->dz,5);
            m->left=1;
        }
    }
    int step=mob_step(s,m->dx*160/FP,m->dz*160/FP,true);
    if (step<0) { mob_remove(s); return; }
    if (!step || !--m->left) {
        bool stun=!step && !m->immune;
        m->state=stun ? M_STUN : M_RECOVER; m->left=stun ? 60 : 30;
        m->cd[0]=50;
    }
}

static bool mob_hit(int s,int c,int damage) {
    if (s<1 || s>8 || (unsigned)c>=MAX_CONNS || damage<=0) return false;
    mob_t *m=&mob_slots[s]; entity_t *e=&entities[s]; conn_t *p=&s_conn[c];
    if (!e->kind || !p->in_world || p->gamemode || p->awaiting_tp ||
        m->phase!=g_world.phase[m->island] || m->state==M_HOME) return false;
    if (e->kind==ENT_CAULKER && m->state!=M_TELL && m->state!=M_OPEN &&
        m->state!=M_DORMANT && m->state!=M_RECOVER && m->state!=M_STUN) return false;
    if (damage>=e->hp) {
        // Only lethal player melee awards salvage. No drops for an unsupported
        // victim, a retreat, a scripted removal, or the charger's last step.
        int y=e->y>>8;
        if (e->kind==ENT_STOKER)
            for (int i=0;i<2 && !mob_solid(e->x>>8,y-1,e->z>>8);++i) --y;
        if (mob_solid(e->x>>8,y-1,e->z>>8) &&
            !inventory_add(&p->inv,(stack_t){mob_type[e->kind].loot,1})) send_inventory(c);
        e->hp=0;
        mob_remove(s);
        return true;
    }
    e->hp-=damage;
    if (m->state==M_TELL && !m->immune && m->attack!=M_VOLLEY &&
        !(m->attack==M_LUNGE && m->ck.pressure)) {
        mob_cooldown(s);
        m->state=M_STUN;
        m->left=(e->kind==ENT_CAULKER ? 60 : 30)+(inventory_hand(&p->inv,false)->item==I_BLADE ? 20 : 0);
    }
    int kb=mob_type[e->kind].kb;
    if (kb && m->state!=M_CHARGE) {
        int x=e->x-(int)(p->x*FP),z=e->z-(int)(p->z*FP),d=mob_len(x,z);
        m->kx=mob_unit(x,d)*kb/FP; m->kz=mob_unit(z,d)*kb/FP; m->impulse=10;
    }
    return true;
}

// Network conversion happens only at the boundary. A reused connection or
// new teleport id starts its own protection period, including auto-respawn.
static void mob_snapshot(bool advance) {
    for (int c=0;c<MAX_CONNS;c++) {
        conn_t *p=&s_conn[c]; mob_player_t *v=&mob_players[c];
        if (!p->used || p->closing || !p->in_world || fabs(p->x)>WORLD_LIMIT ||
            fabs(p->z)>WORLD_LIMIT || fabs(p->y)>WORLD_LIMIT) {
            *v=(mob_player_t){.island=-1,.x=WORLD_LIMIT*FP}; continue;
        }
        if (p->eid!=v->eid || p->tp_id!=v->tp) {
            v->eid=p->eid; v->tp=p->tp_id; v->grace=60;
        } else if (advance && v->grace) --v->grace;
        v->x=(int)(p->x*FP); v->y=(int)(p->y*FP); v->z=(int)(p->z*FP);
        v->yaw=angle_byte(p->yaw); v->pitch=angle_byte(p->pitch);
        v->island=-1;
        if (mob_abs(v->x)<=(WORLD_RADIUS+32)*FP && mob_abs(v->z)<=(WORLD_RADIUS+32)*FP &&
            (unsigned)v->y<WORLD_HEIGHT*FP)
            v->island=mob_column(v->x>>8,v->y>>8,v->z>>8)->id;
        v->eligible=!v->grace && !p->gamemode && !p->awaiting_tp &&
                    p->life.health && !story_trial(c) && !wick_active(c);
    }
}
static int mob_hunters(int c) {
    int n=0;
    for (int i=1;i<=8;i++) n+=entities[i].kind && mob_slots[i].target==c;
    return n;
}
static bool mob_target(int s) {
    mob_t *m=&mob_slots[s]; entity_t *e=&entities[s];
    int best=-1,near=0,score=INT32_MAX,old=INT32_MAX;
    for (int c=0;c<MAX_CONNS;c++) {
        mob_player_t *p=&mob_players[c];
        if (!s_conn[c].in_world) continue;
        int d=mob_len(p->x-e->x,p->z-e->z);
        if (d<=48*FP) near=1;
        if (!mob_owner(m,p) || (m->script>=0 && m->script!=c)) continue;
        if (d>(m->script>=0 ? 48 : mob_type[e->kind].range)*FP ||
            mob_abs(p->y-e->y)>24*FP) continue;
        if (c!=m->target && mob_hunters(c)>=3) continue;
        if (inventory_hand(&s_conn[c].inv,true)->item==I_ANCHOR) d-=6*FP;
        if (m->target==c) old=d;
        if (d<score) { score=d; best=c; }
    }
    if (near) m->alone=0;
    if ((!near && ++m->alone>=100) || (m->script>=0 &&
        (!s_conn[m->script].in_world || mob_players[m->script].island!=m->island ||
         (m->target>=0 && !mob_players[m->script].eligible)))) {
        mob_remove(s); return false;
    }
    if (old!=INT32_MAX) {
        if (m->state!=M_SEEK || score>old-4*FP) { m->swap=0; return true; }
        if (m->challenger!=best) { m->challenger=best; m->swap=0; }
        if (++m->swap<40) return true;
    }
    if (m->target!=best) {
        if (m->state==M_TELL || m->state==M_VENT) {
            mob_cooldown(s); m->state=M_RECOVER; m->left=20;
        }
        if (e->kind==ENT_DECKHAND) m->gaff=0;
        if (e->kind==ENT_STOKER) memset(&m->st,0,sizeof m->st);
        m->target=best; m->swap=0; m->best=UINT16_MAX;
    }
    return true;
}

static bool mob_watched(int s) {
    entity_t *e=&entities[s];
    for (int c=0;c<MAX_CONNS;c++) {
        mob_player_t *p=&mob_players[c];
        if (!p->eligible) continue;
        int x=e->x-p->x,z=e->z-p->z,d=mob_len(x,z);
        if (d>24*FP || (d>=128 && z*mob_sin(p->yaw+64)-x*mob_sin(p->yaw)<165*d)) continue;
        int pitch=(int8_t)mob_yaw(e->y-p->y,d);
        if (mob_abs((int8_t)p->pitch-pitch)<=29 &&
            combat_los(p->x,p->y+414,p->z,e->x,e->y+410,e->z)) return true;
    }
    return false;
}

// Estimate local edge exposure from the island's overlapping lobes.
static int mob_edge(const island_t *a,int x,int z) {
    int edge=0;
    for (int i=0;i<a->lobe_count;i++) {
        const lobe_t *l=&a->lobes[i];
        int d=l->radius*FP-mob_len(x-(a->x+l->dx)*FP,z-(a->z+l->dz)*FP);
        if (d>edge) edge=d;
    }
    return edge;
}
// Keep feature scratch out of server_tick's frame on Cortex-M0+.
#if defined(__GNUC__)
__attribute__((noinline))
#endif
static void mob_decide(int s,int d,int range) {
    mob_t *m=&mob_slots[s]; entity_t *e=&entities[s];
    int c=m->target;
    mob_player_t *p=&mob_players[c]; const island_t *a=&g_world.islands[m->island];
    int x=e->x-p->x,z=e->z-p->z,ux=mob_unit(x,d),uz=mob_unit(z,d);
    int ix=a->x*FP-p->x,iz=a->z*FP-p->z,id=mob_len(ix,iz);
    int n=0,ally=0,sep=0,nearest=INT32_MAX;
    for (int i=1;i<=8;i++) {
        entity_t *o=&entities[i];
        if (i==s || !o->kind || mob_slots[i].island!=m->island) continue;
        ++n;
        if (mob_slots[i].state==M_TELL || mob_slots[i].state==M_CHARGE) ally=127;
        int dist=mob_len(o->x-e->x,o->z-e->z);
        if (dist<nearest) {
            nearest=dist;
            int ax=o->x-p->x,az=o->z-p->z,ad=mob_len(ax,az);
            sep=(mob_unit(ax,ad)*ux+mob_unit(az,ad)*uz)/FP;
        }
    }
    bool los=mob_ray(s,c);
    int pe=mob_edge(a,p->x,p->z),me=mob_edge(a,e->x,e->z);
    int8_t f[MOB_AI_NF]={
        127,mob_ai_q(d,16*FP),mob_ai_q(uz*mob_sin(p->yaw+64)-ux*mob_sin(p->yaw),FP*FP),
        mob_ai_q(e->hp,e->max_hp),mob_ai_q(s_conn[c].life.health,20),los ? 127 : 0,
        pe>=6*FP ? 0 : mob_ai_q(6*FP-pe,6*FP),me>=4*FP ? 0 : mob_ai_q(4*FP-me,4*FP),
        mob_ai_q(ux*mob_unit(ix,id)+uz*mob_unit(iz,id),FP*FP),mob_ai_q(n,2),ally,
        mob_ai_q(sep,FP),s_tick-s_conn[c].swung_at>=12 ? 127 : 0,
        !s_conn[c].life.grounded || s_tick-s_conn[c].damaged_at<16 ? 127 : 0,
        mob_ai_q(m->age,100),e->kind==ENT_CAULKER && m->ck.seen ? 127 : 0
    };
    int primary=-1,secondary=-1;
    switch (e->kind) {
    case ENT_DECKHAND:
        if (range<=819) primary=M_SHOVE;
        if (m->gaff>=30) secondary=M_GAFF;
        break;
    case ENT_CAULKER: if (range<=896) primary=M_LUNGE; break;
    case ENT_BOLTER:
        if (d>=4*FP && d<=14*FP && mob_abs(p->y-e->y)<384) primary=M_RUSH;
        if (range<=845 && m->cd[0]) secondary=M_GORE;
        break;
    case ENT_STOKER:
        if (d>=4*FP && d<=16*FP) primary=M_VOLLEY;
        if (m->st.count>=50) secondary=M_PUFF;
        break;
    }
    uint16_t mask=(1<<MOB_MA_N)-1;
    if (primary<0 || m->cd[0] || !los) mask&=~1;
    if (secondary<0 || m->cd[1] || !los) mask&=~2;
    else if (secondary!=M_GORE) mask=2;
    if (m->age>160) mask&=~((1<<MOB_MA_RETREAT)|(1<<MOB_MA_HOLD)|(1<<MOB_MA_FLANK_L)|(1<<MOB_MA_FLANK_R));
    int8_t rows[MOB_MA_N][MOB_AI_NROW]={{0}};
    if (m->action<MOB_MA_N) rows[m->action][0]=127;
    mob_ai_net_t net={MOB_AI_SCORER,MOB_MA_N,0,mob_type[e->kind].weights};
    m->action=mob_ai_decide(&net,f,rows,mask,NULL);
    if (m->action<2) mob_begin(s,m->action ? secondary : primary);
}
static void mob_walk(int s,int d,int act) {
    mob_t *m=&mob_slots[s]; entity_t *e=&entities[s];
    mob_player_t *p=&mob_players[m->target]; const island_t *a=&g_world.islands[m->island];
    int x=p->x,z=p->z,ux=mob_unit(e->x-x,d),uz=mob_unit(e->z-z,d);
    int pref=e->kind==ENT_BOLTER ? 8*FP : e->kind==ENT_STOKER ? 9*FP : 0;
    switch (act) {
    case MOB_MA_APPROACH: x+=ux*pref/FP; z+=uz*pref/FP; break;
    case MOB_MA_RETREAT: x=e->x+3*ux; z=e->z+3*uz; break;
    case MOB_MA_FLANK_L: case MOB_MA_FLANK_R: {
        int offset=((pref ? pref : 640)-d)/2, side=act==MOB_MA_FLANK_L ? 2 : -2;
        x=e->x-uz*side+ux*offset/FP; z=e->z+ux*side+uz*offset/FP;
        break;
    }
    case MOB_MA_INLAND: {
        int dx=a->x*FP-x,dz=a->z*FP-z,len=mob_len(dx,dz);
        x+=2*mob_unit(dx,len); z+=2*mob_unit(dz,len); break;
    }
    case MOB_MA_BEHIND: x+=2*mob_sin(p->yaw); z-=2*mob_sin(p->yaw+64); break;
    case MOB_MA_HOLD: return;
    }
    mob_steer(s,x,z,0);
}

// The story stream posts guards at exact tunnel and gangway coordinates via
// entity_spawn. Adopt each fresh identity once, including after slot reuse.
static void mob_adopt(int s) {
    entity_t *e=&entities[s];
    int x=e->x>>8,y=e->y>>8,z=e->z>>8;
    int island=mob_column(x,y,z)->id;
    if (island<0) {
        int best=INT32_MAX;
        for (int i=0;i<g_world.island_count;i++) {
            island_t *a=&g_world.islands[i];
            int d=mob_len(a->x-x,a->z-z);
            if (d<best) { best=d; island=i; }
        }
    }
    for (int i=0;i<5;i++) if (mob_bolts[i].owner==s) mob_bolts[i].life=0;
    mob_slots[s]=(mob_t){.eid=e->eid,.hx=x,.hy=y,.hz=z,.script=-1,.target=-1,
        .island=island,.phase=g_world.phase[island],.posted=8|g_game.story.boilers,
        .best=UINT16_MAX,.action=MOB_MA_APPROACH};
    e->hp=e->max_hp=mob_type[e->kind].hp;
}

#if defined(__GNUC__)
__attribute__((noinline))
#endif
static void mob_update(int s) {
    entity_t *e=&entities[s]; mob_t *m=&mob_slots[s];
    if (!e->kind) return;
    if (m->eid!=e->eid) mob_adopt(s);
    if (m->phase!=g_world.phase[m->island] ||
        (m->posted && m->posted!=(8|g_game.story.boilers))) { mob_remove(s); return; }
    if (!mob_target(s)) return;
    if (m->age<255) ++m->age;
    if (m->immune) --m->immune;
    if (m->cd[0]) --m->cd[0];
    if (m->cd[1]) --m->cd[1];
    if (m->impulse) {
        --m->impulse;
        int step=mob_step(s,m->kx,m->kz,false);
        if (step<0 && !(e->kind==ENT_STOKER && m->attack==M_PUFF && m->state==M_RECOVER)) {
            mob_remove(s); return;
        }
        if (step<=0) m->impulse=0;
    }
    if (!m->climb && (e->kind==ENT_STOKER || !mob_solid(e->x>>8,(e->y>>8)-1,e->z>>8)) && m->state!=M_CHARGE) {
        if (mob_step(s,0,0,false)<0) { mob_remove(s); return; }
    }
    int c=m->target;
    mob_player_t *p=c<0 ? NULL : &mob_players[c];
    int x=p ? p->x-e->x : 0,z=p ? p->z-e->z : 0;
    int d=mob_len(x,z),r=p ? mob_len(d,p->y-e->y) : INT32_MAX;
    if (e->kind==ENT_CAULKER && !((s_tick+s)%4)) m->ck.seen=mob_watched(s);
    if (e->kind==ENT_STOKER) {
        uint8_t *b=&m->st.bits[m->st.head>>3],bit=1u<<(m->st.head&7);
        if (*b&bit) --m->st.count;
        *b&=~bit;
        if (p && d<=4*FP) { *b|=bit; ++m->st.count; }
        if (++m->st.head==80) m->st.head=0;
    }
    if (e->kind==ENT_DECKHAND) {
        if (p && p->y>=e->y+2*FP && d<=6*FP && r<=9*FP && mob_ray(s,c)) {
            if (m->gaff<30) ++m->gaff;
        } else m->gaff=0;
    }
    switch (m->state) {
    case M_TELL: {
        int a=m->attack;
        int t=mob_move[a].wind-m->left+1;
        if (a==M_SHOVE || a==M_GORE || a==M_LUNGE) mob_steer(s,p->x,p->z,56);
        if ((a==M_SHOVE && t<=10) || (a==M_RUSH && t<=14) || a==M_GAFF || a==M_VOLLEY)
            mob_aim(s,p->x-e->x,p->z-e->z);
        if (!--m->left) mob_resolve(s);
        return;
    }
    case M_CHARGE: mob_charge(s); return;
    case M_VENT:
        if (p) {
            if (m->left==45 || m->left==37) mob_fire(s,c);
            mob_walk(s,d,MOB_MA_APPROACH);
        }
        if (!--m->left) m->state=M_SEEK;
        return;
    case M_STUN:
        if (!--m->left) {
            m->immune=60;
            m->state=e->kind==ENT_CAULKER ? M_DORMANT : M_SEEK;
            m->left=160;
        }
        return;
    case M_RECOVER: case M_OPEN: case M_DORMANT:
        if (!--m->left) m->state=M_SEEK;
        return;
    case M_HOME:
        if (++m->stall>=200) { mob_remove(s); return; }
        mob_steer(s,m->hx*FP+128,m->hz*FP+128,0);
        return;
    case M_PRESSURE:
        if (p && m->left<=40) {
            if (r<=896 && !m->cd[0] && mob_ray(s,c)) {
                mob_begin(s,M_LUNGE); m->ck.pressure=1; return;
            }
            mob_steer(s,p->x,p->z,26);
        }
        if (!--m->left) { m->state=M_GRACE; m->left=40; }
        return;
    }
    if (!p) return;
    if (e->kind==ENT_CAULKER) {
        m->ck.pressure=0;
        if (m->ck.seen) {
            e->flags=0;
            m->state=M_FROZEN;
            if (d>6*FP) m->ck.watched=0;
            else if (++m->ck.watched>=160) {
                m->state=M_PRESSURE; m->left=64; m->ck.watched=0;
                mob_sound(s,380);
            }
            return;
        }
        if (m->state==M_FROZEN) {
            m->ck.watched=0; m->state=M_GRACE; m->left=40;
            mob_sound(s,377); return;
        }
        if (m->state==M_GRACE && --m->left) return;
        m->state=M_SEEK;
        e->flags=M_AGGRO;
        if (!((s_tick+s)%8)) mob_sound(s,382);
    }
    if (m->best==UINT16_MAX || r+FP<=m->best) { m->best=r; m->stall=0; }
    if ((s_tick+s)%5==0 || (e->kind==ENT_STOKER && m->st.count==50) ||
        (e->kind==ENT_DECKHAND && m->gaff==30 && !m->cd[1])) mob_decide(s,d,r);
    if (m->state!=M_SEEK) return;
    if (++m->stall>=60) { m->state=M_HOME; return; }
    mob_walk(s,d,m->action);
}

static uint32_t mob_rand(void) {
    mob_seed^=mob_seed<<13;
    mob_seed^=mob_seed>>17;
    return mob_seed^=mob_seed<<5;
}
static int mob_slot(bool wave) {
    int idle=0;
    for (int s=1;s<=8;s++) {
        if (!entities[s].kind) return s;
        if (wave && mob_slots[s].script==-2 && mob_slots[s].target<0) idle=s;
    }
    return idle;
}
static void mob_spawn(int s,int kind,int island,int x,int y,int z,int script) {
    if (s<1 || s>8) return;
    if (entities[s].kind) mob_remove(s);
    mob_t *m=&mob_slots[s];
    *m=(mob_t){.hx=x,.hy=y,.hz=z,.script=script,.target=-1,.island=island,
        .phase=g_world.phase[island],.best=UINT16_MAX,.action=MOB_MA_APPROACH};
    if (kind==ENT_DECKHAND && !g_game.story.first_mob) {
        m->first=g_game.story.first_mob=1;
        persist_mark_dirty();
    }
    if (kind==ENT_STOKER && mob_clear(kind,x*FP+128,y+2,z*FP+128,2)) y+=2;
    entity_spawn(s,kind,x*FP+128,y*FP,z*FP+128,mob_type[kind].hp);
    m->eid=entities[s].eid;
    if (kind==ENT_DECKHAND && m->phase) entities[s].flags=M_ALT;
}
static int mob_roll(int island,int depth) {
    int day=(s_world_age+s_time_offset)%24000;
    bool night=day>=13000 && day<=23000, fire=g_world.phase[island];
    int w[]={0,0,depth<=3 ? (night ? 8 : 0) : depth<=15 ? 2 : 0,
             depth>15 ? 2 : 0, fire && depth<=3 ? (night ? 4 : 2) : 0,
             fire && depth>3 ? 2 : 0};
    int roll=mob_rand()&15;
    for (int k=ENT_DECKHAND;k<=ENT_STOKER;k++) if (w[k]) {
        int n=0;
        for (int s=1;s<=8;s++)
            if (entities[s].kind==k && (k!=ENT_CAULKER || mob_slots[s].island==island)) ++n;
        if (n<mob_type[k].cap && (roll-=w[k])<0) return k;
    }
    return 0;
}
static bool mob_safe(int island,int x,int y,int z,bool wave) {
    const island_t *a=&g_world.islands[island];
    if (!wave && mob_len(x-a->x,z-a->z)<12) return false;
    if (story_protected(x,y,z) || wick_protected(x,y,z)) return false;
    for (int i=0;i<MAX_CONNS;i++) {
        if (!s_conn[i].in_world) continue;
        mob_player_t *p=&mob_players[i];
        int d=mob_len(x*FP+128-p->x,z*FP+128-p->z);
        if (d<(wave ? 4 : story_trial(i) ? 32 : 12)*FP) return false;
    }
    for (int s=1;s<=8;s++) if (entities[s].kind &&
        mob_len(x*FP+128-entities[s].x,z*FP+128-entities[s].z)<2*FP) return false;
    return true;
}
static void mob_attempt(int kind,int island,int c) {
    bool wave=kind!=0;
    int s=mob_slot(wave);
    if (!s || story_peace() || entities[0].kind) return;
    const island_t *a=&g_world.islands[island];
    int x0=a->x,z0=a->z,y0=a->top+ISLAND_LANDING_RISE+1;
    if (c>=0 && mob_players[c].island==island) {
        x0=mob_players[c].x>>8; z0=mob_players[c].z>>8; y0=mob_players[c].y>>8;
    }
    int base=mob_rand()&255;
    for (int i=0;i<8;i++) {
        int angle=base+32*i;
        int dist=wave ? 6+(int)(mob_rand()%7) : 16+(int)(mob_rand()%13);
        int x=x0+mob_sin(angle)*dist/FP,z=z0+mob_sin(angle+64)*dist/FP;
        mob_column_t *col=mob_column(x,y0,z);
        if (col->id!=island) continue;
        int top=col->top;
        for (int j=0;j<6;j++) {
            static const int8_t offset[]={0,1,-1,2,-2,-3};
            int y=y0+offset[j];
            if (!mob_solid(x,y-1,z) || mob_solid(x,y,z) || mob_solid(x,y+1,z) ||
                !mob_safe(island,x,y,z,wave)) continue;
            int dirx=mob_abs(x-x0)>mob_abs(z-z0) ? (x<x0 ? 1 : -1) : 0;
            int dirz=dirx ? 0 : (z<z0 ? 1 : -1);
            if (!mob_solid(x+dirx,y-1,z+dirz) && !mob_solid(x+dirx,y-2,z+dirz) &&
                !mob_solid(x+dirx,y,z+dirz)) continue;
            int k=wave ? kind : mob_roll(island,top-y+1);
            if (!k) return;
            if (!mob_clear(k,x*FP+128,y,z*FP+128,2)) continue;
            mob_spawn(s,k,island,x,y,z,!wave ? -2 : k==ENT_CAULKER ? c : -1);
            return;
        }
    }
}
static void mob_wave(int kind,int island,int target) {
    if (kind<ENT_DECKHAND || kind>ENT_STOKER || (unsigned)island>=g_world.island_count ||
        target< -1 || target>=MAX_CONNS) return;
    mob_snapshot(false);
    int count=1;
    if (kind==ENT_DECKHAND && target<0) {
        int online=0;
        for (int c=0;c<MAX_CONNS;c++) online+=s_conn[c].in_world;
        count=online>1 ? 3 : 2;
    }
    while (count--) mob_attempt(kind,island,target);
}
static void mobs_init(void) {
    memset(mob_slots,0,sizeof mob_slots);
    memset(mob_players,0,sizeof mob_players);
    memset(mob_bolts,0,sizeof mob_bolts);
    memset(mob_cache,0,sizeof mob_cache);
    mob_seed=g_world.seed|1;
}
static __attribute__((noinline)) void mobs_tick(void) {
    uint16_t phases=0;
    for (int i=0;i<g_world.island_count;i++) phases|=g_world.phase[i]<<i;
    if (phases!=mob_phases) {
        mob_phases=phases;
        memset(mob_cache,0,sizeof mob_cache);
    }
    mob_snapshot(true);
    for (int s=1;s<=8;s++) mob_update(s);
    mob_projectiles();
    unsigned player=0;
    for (int c=0;c<MAX_CONNS;c++) if (s_conn[c].in_world) {
        if (s_tick%40==10*player++ && mob_players[c].eligible && mob_players[c].island>=0 && mob_hunters(c)<3)
            mob_attempt(0,mob_players[c].island,c);
    }
}
