#pragma once
#include <stdint.h>
#include <stdbool.h>

// Generate and stream one chunk column to a connection. Returns false if the connection died.
bool chunk_send(int conn, int32_t cx, int32_t cz);
