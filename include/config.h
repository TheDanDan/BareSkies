#pragma once

// ============================================================
// BareSkies — compile-time configuration
// Targets:
//   PLATFORM_PICO  — Raspberry Pi Pico / Pico W (RP2040, 264 KB SRAM).
//                    Network transport: USB (bridge on host) or Wi-Fi (Pico W).
//   PLATFORM_PC    — Desktop (Win32 / POSIX sockets), for fast iteration.
// ============================================================

// --- Network ---
#ifndef SERVER_PORT
#define SERVER_PORT           25565
#endif
#define MAX_PLAYERS           4       // simultaneous players in the world
#define MAX_CONNS             (MAX_PLAYERS + 2) // + spare slots for status pings / logins
#define RECV_BUF_SIZE         2048    // per-connection inbound packet buffer
#define PKT_BUF_SIZE          4096    // shared outbound packet build buffer
#define COMPRESS_THRESHOLD    512     // Set Compression threshold: above any normal client packet (chat <= ~300 B)
#define KEEPALIVE_MS          10000
#define TIMEOUT_MS            30000

// --- World ---
// Must match tools/gen_data.py (dimension type is sent with these values).
#define WORLD_MIN_Y           0
#define WORLD_HEIGHT          256
#define WORLD_SECTIONS        (WORLD_HEIGHT / 16)
#define VIEW_RADIUS           5       // chunks sent around each player (square radius)
#define WORLD_SEED            0xB5A11E5u
#define WORLD_LIMIT           1536    // |x|,|z| beyond this is empty sky (islands live inside)
#define VOID_Y                -16     // below this, players return from the sky (survival takes damage)
#define VOID_RETURN_RISE      32      // blocks above the ground a void fall returns you to
// Gentler falls than vanilla (gravity 0.08, safe 3, x1): sent as player attributes and
// mirrored by the server's own fall-damage check.
#define PLAYER_GRAVITY        0.07    // blocks/tick^2; jumps reach ~1.4 blocks
#define SAFE_FALL_DISTANCE    5       // blocks fallen before damage starts
#define FALL_DAMAGE_MULT      0.75

// --- Floating islands ---
#define ISLAND_COUNT          13
#define ISLAND_R_MIN          10      // core radii, before satellites and coast noise
#define ISLAND_R_MAX          32
#define ISLAND_Y_MIN          112     // section-aligned surface bases
#define ISLAND_Y_MAX          144

// --- Persistence ---
#define EDIT_MAX_RECORDS      4096    // player edits kept in RAM (4 bytes each, 16 KB)
#define EDIT_MAX_CHUNKS       512     // distinct edited chunks (4 bytes each, 2 KB)

// --- Tick rate ---
#define TICKS_PER_SECOND      20
#define MS_PER_TICK           (1000 / TICKS_PER_SECOND)
#define CHUNK_TIME_BUDGET_US  35000   // per tick, shared by all players (keeps the loop responsive)

// --- Protocol ---
#define MC_PROTOCOL_VERSION   772     // Minecraft 1.21.8
#define MC_VERSION_NAME       "1.21.8"
#define MC_BRAND              "BareSkies"
#define MC_MOTD               "BareSkies \\u00a77- a sky full of islands"
