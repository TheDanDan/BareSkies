// Main loop shared by all platforms: pump the transport, tick at 20 Hz.
#include "config.h"
#include "net.h"
#include "server.h"

#ifdef PLATFORM_PICO
void platform_init(void);
#else
static void platform_init(void) {}
#endif

int main(void) {
    platform_init();
    LOG("BareSkies - Minecraft %s (protocol %d)\n", MC_VERSION_NAME, MC_PROTOCOL_VERSION);
    if (net_init() != 0) { LOG("net_init failed\n"); return 1; }
    server_init();
    uint32_t next = net_millis();
    for (;;) {
        net_poll();
        uint32_t now = net_millis();
        if ((int32_t)(now - next) >= 0) {
            server_tick();
            next += MS_PER_TICK;
            if ((int32_t)(now - next) > 1000) next = now;   // don't spiral after a stall
        } else {
            net_sleep_ms(1);
        }
    }
}
