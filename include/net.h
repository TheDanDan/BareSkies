#pragma once
// Transport abstraction. The server core only sees numbered byte-stream connections.
// Implementations: net_sock.c (PC sockets), pico/net_usb.c (USB link to tools/bridge.py).
#include <stdint.h>
#include <stdbool.h>

int      net_init(uint16_t port, bool lan);
// Pump I/O. Invokes the server_on_* callbacks below.
void     net_poll(void);
// Queue bytes for a connection. Blocks (pumping I/O) until accepted.
// Returns false if the connection is gone.
bool     net_send(int conn, const void *data, int len);
// Push any buffered output for this connection.
void     net_flush(int conn);
void     net_close(int conn);
uint32_t net_millis(void);
uint32_t net_micros(void);
uint32_t net_random32(void);   // non-deterministic (hardware RNG on Pico)
void     net_sleep_ms(uint32_t ms);

// Implemented by the server core.
void server_on_open(int conn);
void server_on_data(int conn, const uint8_t *data, int len);
void server_on_close(int conn);

// Logging (printf-style). On Pico this goes over the USB link to the bridge console.
void log_printf(const char *fmt, ...);
#define LOG(...) log_printf(__VA_ARGS__)
