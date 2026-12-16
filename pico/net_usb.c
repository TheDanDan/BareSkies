// Pico transport: multiplexed connections over USB CDC to tools/bridge.py.
//
// Frame: 0xB5, type, conn, len_lo, len_hi, payload[len]
//   host->device: OPEN(1) DATA(2) CLOSE(3) BOOTSEL(4) HELLO(5)
//   device->host: DATA(2) CLOSE(3) HELLO(5) LOG(6)
// Baud-rate 1200 "touch" also reboots into the UF2 bootloader for flashing.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "pico/bootrom.h"
#include "hardware/clocks.h"
#include "pico/rand.h"
#include "hardware/vreg.h"
#include "tusb.h"
#include "net.h"
#include "config.h"

enum { F_OPEN = 1, F_DATA = 2, F_CLOSE = 3, F_BOOTSEL = 4, F_HELLO = 5, F_LOG = 6 };
#define MAGIC 0xB5
#define MAX_FRAME 1024

static bool    s_open[MAX_CONNS];
static uint8_t s_rx[MAX_FRAME + 5];
static int     s_rxn;

void platform_init(void) {
    vreg_set_voltage(VREG_VOLTAGE_1_15);   // headroom for 200 MHz
    sleep_ms(2);
    set_sys_clock_khz(200000, true);       // RP2040 is validated at 200 MHz (SDK 2.1+)
    tusb_init();
}

uint32_t net_millis(void) { return to_ms_since_boot(get_absolute_time()); }
uint32_t net_micros(void) { return time_us_32(); }
uint32_t net_random32(void) { return get_rand_32(); }

void net_sleep_ms(uint32_t ms) {
    uint32_t end = net_millis() + ms;
    do { tud_task(); } while ((int32_t)(net_millis() - end) < 0);
}

static bool link_up(void) { return tud_cdc_connected(); }

// A timeout can leave even the frame header half-written. Preserve the
// unsent tail so the bridge can parse the following HELLO on recovery.
static uint8_t s_tx[MAX_FRAME + 5 + 5];
static int s_sent, s_total;
static bool s_dead, s_wait_hello;

static bool pump_tx(void) {
    if (s_sent < s_total)
        s_sent += tud_cdc_write(s_tx + s_sent, s_total - s_sent);
    return s_sent == s_total;
}

static bool send_frame(uint8_t type, uint8_t conn, const void *data, int len) {
    if (s_dead || s_wait_hello || len > MAX_FRAME) return false;
    uint8_t h[5] = { MAGIC, type, conn, (uint8_t)len, (uint8_t)(len >> 8) };
    memcpy(s_tx, h, 5);
    if (len) memcpy(s_tx + 5, data, len);
    s_sent = 0;
    s_total = len + 5;
    uint32_t stall = net_millis();
    while (link_up()) {
        int before = s_sent;
        if (pump_tx()) return true;
        if (s_sent != before) stall = net_millis();
        tud_cdc_write_flush();
        tud_task();
        if (net_millis() - stall > 2000) break;
    }
    s_dead = true;  // no server callbacks from send, including logging
    return false;
}

void log_printf(const char *fmt, ...) {
    static char buf[200];
    va_list ap; va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (n <= 0 || !link_up()) return;
    if (n >= (int)sizeof(buf)) n = sizeof(buf) - 1;
    send_frame(F_LOG, 0, buf, n);
    tud_cdc_write_flush();
}

int net_init(uint16_t port, bool lan) {
    // Wait (briefly) for the host so early log lines aren't lost.
    uint32_t t = net_millis();
    while (!link_up() && net_millis() - t < 3000) tud_task();
    return 0;
}

static void drop_all(void) {
    for (int i = 0; i < MAX_CONNS; i++)
        if (s_open[i]) { s_open[i] = false; server_on_close(i); }
}

static void handle_frame(uint8_t type, uint8_t conn, const uint8_t *d, int len) {
    if (type == F_BOOTSEL) reset_usb_boot(0, 0);
    if (type == F_HELLO) {
        s_wait_hello = true;
        drop_all();
        s_wait_hello = false;
        LOG("[usb] bridge connected\n");
        return;
    }
    if (s_wait_hello) return;
    if (conn >= MAX_CONNS) {
        if (type == F_OPEN) send_frame(F_CLOSE, conn, NULL, 0);
        return;
    }
    switch (type) {
    case F_OPEN:
        if (s_open[conn]) server_on_close(conn);
        s_open[conn] = true;
        server_on_open(conn);
        break;
    case F_DATA:
        if (s_open[conn]) server_on_data(conn, d, len);
        break;
    case F_CLOSE:
        if (s_open[conn]) { s_open[conn] = false; server_on_close(conn); }
        break;
    }
}

void net_poll(void) {
    static bool was_up;
    tud_task();
    bool up = link_up();
    if (!up) {
        if (was_up || s_dead) {
            s_wait_hello = true;
            drop_all();
            s_rxn = s_sent = s_total = 0;
            s_dead = false;
            tud_cdc_write_clear();
        }
        was_up = false;
        return;
    }
    if (!was_up && s_wait_hello) s_dead = true; // DTR returned
    was_up = true;
    if (s_dead) {
        s_wait_hello = true;
        drop_all();
        const uint8_t hello[] = {MAGIC, F_HELLO, 0, 0, 0};
        memcpy(s_tx + s_total, hello, sizeof hello);
        s_total += sizeof hello;
        s_dead = false;
    }
    if (s_sent < s_total) {
        bool done = pump_tx();
        tud_cdc_write_flush();
        if (!done) return;
    }

    while (!s_dead && tud_cdc_available()) {
        int want;
        if (!s_rxn) want = 1;
        else if (s_rxn < 5) want = 5 - s_rxn;
        else want = 5 + (s_rx[3] | (s_rx[4] << 8)) - s_rxn;
        int got = (int)tud_cdc_read(s_rx + s_rxn, (uint32_t)want);
        if (got <= 0) break;
        if (s_rxn == 0 && s_rx[0] != MAGIC) continue;   // resync
        s_rxn += got;
        if (s_rxn == 5) {
            int len = s_rx[3] | (s_rx[4] << 8);
            if (len > MAX_FRAME) { s_rxn = 0; continue; }
        }
        if (s_rxn >= 5 && s_rxn == 5 + (s_rx[3] | (s_rx[4] << 8))) {
            handle_frame(s_rx[1], s_rx[2], s_rx + 5, s_rxn - 5);
            s_rxn = 0;
        }
    }
}

bool net_send(int c, const void *data, int len) {
    if (c < 0 || c >= MAX_CONNS || !s_open[c]) return false;
    const uint8_t *p = (const uint8_t *)data;
    while (len > 0) {
        int n = len > MAX_FRAME ? MAX_FRAME : len;
        if (!send_frame(F_DATA, (uint8_t)c, p, n)) return false;
        p += n; len -= n;
    }
    return true;
}

void net_flush(int c) { (void)c; tud_cdc_write_flush(); }

void net_close(int c) {
    if (c < 0 || c >= MAX_CONNS || !s_open[c]) return;
    s_open[c] = false;
    send_frame(F_CLOSE, (uint8_t)c, NULL, 0);
    tud_cdc_write_flush();
}

// 1200-baud touch -> UF2 bootloader (lets tools/flash.py reflash without the button).
void tud_cdc_line_coding_cb(uint8_t itf, cdc_line_coding_t const *coding) {
    (void)itf;
    if (coding->bit_rate == 1200) reset_usb_boot(0, 0);
}
