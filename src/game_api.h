// Internal server hooks. Coordinates are blocks except combat API vectors (FP units).
// *_use receives y = -1 for use in air. Hit hooks apply damage and return whether counted.
static entity_t entities[ENTITY_CAP]; // slot 0 Wick or Allay, 1-8 hostiles, 9 pot
static void game_refresh(void);
static void combat_init(void);
static void combat_leave(int c);
static void combat_tick(void);
static void entity_sync(void);
static void entity_remove(int slot);
static void entity_spawn(int slot, int kind, int x, int y, int z, int hp);
static void entity_hurt(int slot);
static void player_velocity(int c, int vx, int vy, int vz);
static bool combat_damage(int c, damage_t hit);
static bool combat_los(int x, int y, int z, int tx, int ty, int tz);
static void combat_interact(int c, rbuf_t *r);
static void mobs_init(void);
static void mobs_tick(void);
static void mob_wave(int kind, int island, int target);
static bool mob_hit(int slot, int c, int damage);
static void wick_init(void);
static void wick_tick(void);
static void wick_leave(int c);
static bool wick_active(int c);
static bool wick_hit(int c, int damage);
static bool wick_use(int c, int item, int x, int y, int z);
static bool wick_protected(int x, int y, int z);
static bool wick_void(int c);
static bool wick_consume_soup(int c);
static bool wick_hook(int c, int x, int y, int z);
static void story_init(void);
static void story_join(int c);
static void story_tick(void);
static void story_strike(int c, int x, int y, int z);
static uint16_t story_drop(uint16_t state, uint16_t drop); // signature drops by island type
static bool story_use(int c, int item, int x, int y, int z);
static bool story_protected(int x, int y, int z);
static bool story_trial(int c);
static bool story_peace(void);
static void story_finish(void);
static void travel_tick(void);
static void travel_leave(int c);
static bool travel_use(int c, int hand, int item, int x, int y, int z);
static void storage_tick(void);
static bool storage_open(int c, int x, int y, int z, int state);
static bool storage_blocked(int x, int y, int z);
static void smelting_tick(void);
static void furnace_sync(int c);
static void records_tick(void);
static void records_join(int c);
static void records_leave(int c);
static void records_init(void);
static bool records_admit(const char *name);  // a record exists or can be taken
static void records_snapshot(void);           // online players into their records
static void records_use(int c, int hand);     // start eating the held food
static void records_feed(int c, int points);  // e.g. Soup
