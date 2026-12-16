#pragma once
#include <stdint.h>
#include <stdbool.h>

// Generate and stream one chunk column to a connection. Returns false if the connection died.
typedef struct { uint32_t chunks, gen_us, total_us, bytes; } chunk_stats_t;
extern chunk_stats_t g_chunk_stats;
// 0 = full-bright sky light arrays over the chunk content, 1 = no light data (client default)
extern int g_light_mode;

// compress: connection uses Set Compression framing (packets >= COMPRESS_THRESHOLD are zlib).
bool chunk_send(int conn, int32_t cx, int32_t cz, bool compress);
