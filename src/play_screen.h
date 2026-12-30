#ifndef PLAY_SCREEN_H
#define PLAY_SCREEN_H

#include "game.h"

typedef enum {
    PLAY_CONTINUE,
    PLAY_NEXT_STAGE,
    PLAY_PREVIOUS_STAGE,
    PLAY_QUIT
} PlayResult;

void play_screen_start(const Stage *stage, const char *stage_name, bool has_previous, bool has_next);
PlayResult play_screen_update(void);
void play_screen_draw(void);

#endif
