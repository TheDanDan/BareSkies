#pragma once
typedef struct { int bit_rate; } cdc_line_coding_t;
static bool connected = true;
static uint8_t rx[128], tx[4096];
static int rx_n, tx_n, room;
static inline void tusb_init(void) {}
static inline void tud_task(void) { clock_ms += 10; }
static inline bool tud_cdc_connected(void) { return connected; }
static inline void tud_cdc_write_clear(void) { tx_n = 0; }
static inline void tud_cdc_write_flush(void) {}
static inline uint32_t tud_cdc_write(const void *p, int n) {
    if (n > room) n = room;
    memcpy(tx + tx_n, p, n);
    room -= n;
    tx_n += n;
    return n;
}
static inline int tud_cdc_available(void) { return rx_n; }
static inline int tud_cdc_read(void *p, int n) {
    if (n > rx_n) n = rx_n;
    memcpy(p, rx, n);
    rx_n -= n;
    memmove(rx, rx + n, rx_n);
    return n;
}
