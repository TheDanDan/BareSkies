// PC transport: plain TCP sockets (Win32 or POSIX), non-blocking accept/recv,
// blocking send. Used for development without hardware.
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include "net.h"
#include "config.h"

#ifdef _WIN32
  #include <io.h>
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
  typedef SOCKET sock_t;
  #define CLOSESOCK closesocket
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <netinet/tcp.h>
  #include <unistd.h>
  #include <fcntl.h>
  #include <errno.h>
  #include <time.h>
  typedef int sock_t;
  #define INVALID_SOCKET (-1)
  #define CLOSESOCK close
#endif

static sock_t s_listen = INVALID_SOCKET;
static sock_t s_fd[MAX_CONNS];

static void set_nonblock(sock_t fd, int on) {
#ifdef _WIN32
    u_long m = (u_long)on; ioctlsocket(fd, FIONBIO, &m);
#else
    int f = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, on ? (f | O_NONBLOCK) : (f & ~O_NONBLOCK));
#endif
}

void log_printf(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); vprintf(fmt, ap); va_end(ap);
    fflush(stdout);
}

uint32_t net_millis(void) {
#ifdef _WIN32
    return (uint32_t)GetTickCount();
#else
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
#endif
}

uint32_t net_micros(void) {
#ifdef _WIN32
    LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c);
    return (uint32_t)(c.QuadPart * 1000000 / f.QuadPart);
#else
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000000u + ts.tv_nsec / 1000u);
#endif
}

uint32_t net_random32(void) {
    static uint32_t x;
    x ^= (uint32_t)time(NULL) ^ net_micros() ^ (uint32_t)(uintptr_t)&x;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return x;
}

void net_sleep_ms(uint32_t ms) {
#ifdef _WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

int net_init(uint16_t port, bool lan) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return -1;
#endif
    for (int i = 0; i < MAX_CONNS; i++) s_fd[i] = INVALID_SOCKET;
    s_listen = socket(AF_INET, SOCK_STREAM, 0);
    if (s_listen == INVALID_SOCKET) return -1;
    int one = 1;
    setsockopt(s_listen, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof(one));
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(lan ? INADDR_ANY : INADDR_LOOPBACK);
    if (bind(s_listen, (struct sockaddr *)&a, sizeof(a)) != 0) return -1;
    if (listen(s_listen, 8) != 0) return -1;
    set_nonblock(s_listen, 1);
    LOG("[net] listening on TCP %d\n", port);
    return 0;
}

void net_poll(void) {
    sock_t fd = accept(s_listen, NULL, NULL);
    if (fd != INVALID_SOCKET) {
        int slot = -1;
        for (int i = 0; i < MAX_CONNS; i++) if (s_fd[i] == INVALID_SOCKET) { slot = i; break; }
        if (slot < 0) CLOSESOCK(fd);
        else {
            int one = 1;
            setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, (const char *)&one, sizeof(one));
            set_nonblock(fd, 1);
            s_fd[slot] = fd;
            server_on_open(slot);
        }
    }
    static uint8_t buf[2048];
    for (int i = 0; i < MAX_CONNS; i++) {
        if (s_fd[i] == INVALID_SOCKET) continue;
        for (;;) {
            int n = (int)recv(s_fd[i], (char *)buf, sizeof(buf), 0);
            if (n > 0) { server_on_data(i, buf, n); if (s_fd[i] == INVALID_SOCKET) break; continue; }
#ifdef _WIN32
            if (n < 0 && WSAGetLastError() == WSAEWOULDBLOCK) break;
#else
            if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
#endif
            CLOSESOCK(s_fd[i]);
            s_fd[i] = INVALID_SOCKET;
            server_on_close(i);
            break;
        }
    }
}

bool net_send(int c, const void *data, int len) {
    if (c < 0 || c >= MAX_CONNS || s_fd[c] == INVALID_SOCKET) return false;
    const char *p = (const char *)data;
    while (len > 0) {
        int n = (int)send(s_fd[c], p, len, 0);
        if (n > 0) { p += n; len -= n; continue; }
#ifdef _WIN32
        if (n < 0 && WSAGetLastError() == WSAEWOULDBLOCK) { Sleep(1); continue; }
#else
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) { usleep(1000); continue; }
#endif
        return false;
    }
    return true;
}

void net_flush(int c) { (void)c; }

void net_close(int c) {
    if (c < 0 || c >= MAX_CONNS || s_fd[c] == INVALID_SOCKET) return;
    CLOSESOCK(s_fd[c]);
    s_fd[c] = INVALID_SOCKET;
}

// ---- persistence backend (PC): world.bin, replaced atomically via rename ----
#include "persist.h"
bool persist_backend_write(const persist_hdr_t *h, const void *a, uint32_t na, const void *b, uint32_t nb,
                           const void *g, uint32_t ng) {
    FILE *f = fopen("world.bin.tmp", "wb");
    if (!f) return false;
    bool ok = fwrite(h, sizeof(*h), 1, f) == 1 && (!na || fwrite(a, na, 1, f) == 1) && (!nb || fwrite(b, nb, 1, f) == 1) &&
              (!ng || fwrite(g, ng, 1, f) == 1);
    // On disk before the rename, so power loss can't leave an empty world.bin.
    ok = ok && fflush(f) == 0;
#ifdef _WIN32
    ok = ok && _commit(_fileno(f)) == 0;
#else
    ok = ok && fsync(fileno(f)) == 0;
#endif
    ok = (fclose(f) == 0) && ok;
    if (!ok) return false;
#ifdef _WIN32
    return MoveFileExA("world.bin.tmp", "world.bin", MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return rename("world.bin.tmp", "world.bin") == 0;
#endif
}
bool persist_backend_prepare(uint32_t len) { (void)len; return false; }
bool persist_backend_read(persist_hdr_t *h, void *a, uint32_t max_a, void *b, uint32_t max_b,
                          void *g, uint32_t ng) {
    FILE *f = fopen("world.bin", "rb");
    if (!f) return false;
    bool ok = fread(h, sizeof(*h), 1, f) == 1 && persist_compatible(h);
    uint32_t na = ok ? h->dir_n * 4u : 0, nb = ok ? h->rec_n * 4u : 0;
    ok = ok && na <= max_a && nb <= max_b && h->game_len == ng && (!na || fread(a, na, 1, f) == 1) &&
         (!nb || fread(b, nb, 1, f) == 1) && (!ng || fread(g, ng, 1, f) == 1);
    fclose(f);
    return ok && persist_crc32(persist_crc32(persist_crc32(persist_header_crc(h), a, na), b, nb), g, ng) == h->crc;
}
