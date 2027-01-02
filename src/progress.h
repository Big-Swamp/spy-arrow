#ifndef PROGRESS_H
#define PROGRESS_H

#include "save_file.h"
#include "stage_list.h"

#define PROGRESS_PATH SAVE_DIRECTORY "/progress.txt"

typedef struct {
    char cleared[MAX_STAGES][STAGE_NAME_SIZE];
    int cleared_count;
    char last[STAGE_NAME_SIZE];
} Progress;

void progress_load(Progress *progress, const char *path);
bool progress_save(const Progress *progress, const char *path);

bool progress_is_cleared(const Progress *progress, const char *name);
void progress_mark_cleared(Progress *progress, const char *name);
void progress_set_last(Progress *progress, const char *name);

int progress_clears_to_open(const StageList *list, int group);
bool progress_group_is_open(const Progress *progress, const StageList *list, int group);

#endif
