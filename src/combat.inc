static void combat_init(void) {  }
static void combat_leave(int c) {  }
static void combat_tick(void) {  }
static void entity_sync(void) {  }
static void entity_remove(int slot) { entities[slot] = (entity_t){0}; }
static void entity_spawn(int slot, int kind, int x, int y, int z, int hp) {
    entities[slot] = (entity_t){x,y,z,s_next_eid++,hp,hp,kind,0,0,0};
}
static void entity_hurt(int slot) {  }
static void player_velocity(int c, int vx, int vy, int vz) {  }
static bool combat_damage(int c, damage_t hit) { return hurt(c,hit.hp,HURT_GENERIC); }
static bool combat_los(int x, int y, int z, int tx, int ty, int tz) { return true; }
static void combat_interact(int c, rbuf_t *r) {  }
