#pragma once
// Protocol core. Call server_init() once, then server_tick() every MS_PER_TICK
// while pumping net_poll() in between.
void server_init(void);
void server_tick(void);
