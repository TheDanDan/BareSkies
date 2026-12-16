#pragma once
#include <stdint.h>
#include <stdbool.h>
static uint32_t clock_ms;
static inline uint32_t get_absolute_time(void) { return clock_ms; }
static inline uint32_t to_ms_since_boot(uint32_t t) { return t; }
static inline uint32_t time_us_32(void) { return clock_ms * 1000; }
static inline void sleep_ms(uint32_t ms) { clock_ms += ms; }
