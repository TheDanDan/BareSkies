#include <stdlib.h>
#include "../pico/net_usb.c"

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); exit(1); } } while (0)
static int opens, closes;
void server_on_open(int c) { ++opens; }
void server_on_close(int c) {
    ++closes;
    CHECK(!net_send(1, "leave", 5));
}
void server_on_data(int c, const uint8_t *p, int n) { abort(); }

static void receive(int type, int conn) {
    const uint8_t frame[] = {MAGIC, type, conn, 0, 0};
    memcpy(rx, frame, sizeof frame);
    rx_n = sizeof frame;
    net_poll();
}

int main(void) {
    receive(F_OPEN, 0);
    receive(F_OPEN, 1);
    CHECK(opens == 2);
    room = 3; // stop partway through a header without dropping DTR
    CHECK(!net_send(0, "test", 4));
    CHECK(!net_send(1, "other", 5) && !closes);
    net_poll();
    CHECK(closes == 2);
    room = 1000;
    net_poll();
    CHECK(tx_n == 14 && !memcmp(tx + 5, "test", 4) && tx[9] == MAGIC && tx[10] == F_HELLO);
    receive(F_OPEN, 0);
    CHECK(opens == 2);
    receive(F_HELLO, 0);
    receive(F_OPEN, 0);
    CHECK(opens == 3 && net_send(0, "ok", 2));
    connected = false;
    net_poll();
    CHECK(closes == 3);
    connected = true;
    net_poll();
    CHECK(tx_n == 5 && tx[1] == F_HELLO);
    receive(F_HELLO, 0);
    receive(F_OPEN, 1);
    CHECK(opens == 4 && net_send(1, "ok", 2));
    return 0;
}
