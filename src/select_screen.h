#ifndef SELECT_SCREEN_H
#define SELECT_SCREEN_H

#include "progress.h"
#include "stage_list.h"

typedef enum {
    SELECT_CONTINUE,
    SELECT_PLAY,
    SELECT_BACK
} SelectResult;

void select_screen_start(const StageList *stage_list, const Progress *player_progress, int opened_group);
SelectResult select_screen_update(int *chosen);
void select_screen_draw(void);

#endif
