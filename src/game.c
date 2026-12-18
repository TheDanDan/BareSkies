#include "game.h"
#include "persist.h"
game_t g_game;
void (*persist_presave)(void);
