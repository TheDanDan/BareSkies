// Main loop shared by all platforms: pump the transport, tick at 20 Hz.
#include "config.h"
#include "net.h"
#include "server.h"

#ifdef PLATFORM_PICO
void platform_init(void);
#else
#include <stdlib.h>
#include <string.h>
static void platform_init(void) {}
#endif

int main(int argc, char **argv) {
    uint16_t port = SERVER_PORT;
    bool lan = false;
#ifdef PLATFORM_PC
    bool have_port = false;
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--lan")) { lan = true; continue; }
        char *end;
        long value = strtol(argv[i], &end, 10);
        if (*end || value < 1 || value > 65535 || have_port) {
            LOG("Usage: bareskies [port] [--lan]\n");
            return 1;
        }
        have_port = true;
        port = (uint16_t)value;
    }
#endif
    platform_init();
    LOG("BareSkies - Minecraft %s (protocol %d)\n", MC_VERSION_NAME, MC_PROTOCOL_VERSION);
    if (net_init(port, lan) != 0) { LOG("net_init failed\n"); return 1; }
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
            server_idle();
            net_sleep_ms(1);
        }
    }
}
