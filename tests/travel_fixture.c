// One-client loopback fixture for tools/test_travel.js. Seed-independent,
// high above terrain. The production executable never includes this file.
#define server_tick tick_game
#include "../src/server.c"
#undef server_tick

void server_tick(void) {
    static bool ready;
    conn_t *p = s_conn;
    if (!ready && p->in_world && !p->awaiting_tp) {
        ready = true;
        world_set_block(0,187,0,B_STONE);
        world_set_block(0,189,17,B_STONE);
        world_set_block(0,191,42,B_STONE);
        teleport(0,0.5,188,0.5,90,0);
        p->inv.s[INV_HOTBAR] = (stack_t){I_HOOK,1};
        p->inv.s[INV_HOTBAR+1] = (stack_t){I_LONG_HOOK,1};
        p->inv.s[INV_HOTBAR+2] = (stack_t){I_SOUP,4};
        p->inv.s[INV_OFFHAND] = (stack_t){I_GUST,1};
        p->life.health = 7;
        p->food = 10;
        send_health(0);
        send_inventory(0);
        s_tick += 900 - s_tick%900;
    }
    tick_game();
}
