#ifndef STAGE_LIST_H
#define STAGE_LIST_H

#include "stage.h"

#define MAX_STAGES 99
#define STAGE_NAME_SIZE 32

typedef struct {
    char names[MAX_STAGES][STAGE_NAME_SIZE];
    int count;
} StageList;

void stage_list_scan(StageList *list);
int stage_list_find(const StageList *list, const char *name);
bool stage_list_load(const StageList *list, int index, Stage *stage);

#endif
