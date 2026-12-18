// Test-only PC driver. Force a visible Stoker tell and projectile near the
// first player. The production target never includes this translation unit.
#define server_tick mob_fixture_tick
#include "../src/server.c"
#undef server_tick

void server_tick(void) {
    static bool fired;
    mob_fixture_tick();
    if (fired) return;
    for (int c=0;c<MAX_CONNS;c++) if (mob_players[c].eligible) {
        mob_player_t *p=&mob_players[c];
        mob_spawn(1,ENT_STOKER,p->island,p->x>>8,p->y>>8,p->z>>8,-1);
        mob_slots[1].target=c;
        mob_begin(1,M_VOLLEY);
        fired=true;
        break;
    }
}
