#pragma once
#include <stdint.h>
#include <stdbool.h>

// Generate and stream one chunk column to a connection. Returns false if the connection died.
typedef struct { uint32_t chunks, gen_us, total_us, bytes; } chunk_stats_t;
extern chunk_stats_t g_chunk_stats;

bool chunk_send(int conn, int32_t cx, int32_t cz);
