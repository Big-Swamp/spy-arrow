#ifndef STAGE_LIST_H
#define STAGE_LIST_H

#include "stage.h"

#define STAGES_PER_GROUP 6
#define MAX_GROUPS 9
#define MAX_STAGES (STAGES_PER_GROUP * MAX_GROUPS)
#define STAGE_NAME_SIZE 32

typedef struct {
    int group;
    int number;
    char name[STAGE_NAME_SIZE];
} StageEntry;

typedef struct {
    StageEntry entries[MAX_STAGES];
    int count;
    int group_count;
} StageList;

void stage_list_scan(StageList *list);
int stage_list_find(const StageList *list, const char *name);
int stage_list_index(const StageList *list, int group, int number);
int stage_list_group_size(const StageList *list, int group);
bool stage_list_load(const StageList *list, int index, Stage *stage);

#endif
