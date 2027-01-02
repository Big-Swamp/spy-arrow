#ifndef PLAY_SCREEN_H
#define PLAY_SCREEN_H

#include "game.h"

typedef enum {
    PLAY_CONTINUE,
    PLAY_CLEARED,
    PLAY_NEXT,
    PLAY_SELECT,
    PLAY_SETTINGS
} PlayResult;

void play_screen_start(const Stage *stage, const char *stage_name);
void play_screen_set_next(bool exists);
PlayResult play_screen_update(void);
void play_screen_draw(void);

#endif
