#include "stage_list.h"

#include <stdio.h>
#include <string.h>

#define PATH_SIZE 64

static void make_path(char *path, const char *name)
{
    snprintf(path, PATH_SIZE, "stages/%s.txt", name);
}

static bool stage_exists(const char *name)
{
    char path[PATH_SIZE];
    FILE *file;

    make_path(path, name);
    file = fopen(path, "r");
    if (file == NULL) {
        return false;
    }
    fclose(file);
    return true;
}

static bool add_stage(StageList *list, int group, int number)
{
    char name[STAGE_NAME_SIZE];

    snprintf(name, sizeof(name), "%d-%d", group, number);
    if (list->count >= MAX_STAGES || !stage_exists(name)) {
        return false;
    }
    strcpy(list->names[list->count++], name);
    return true;
}

void stage_list_scan(StageList *list)
{
    list->count = 0;
    for (int group = 1; add_stage(list, group, 1); group++) {
        int number = 2;
        while (add_stage(list, group, number)) {
            number++;
        }
    }
}

int stage_list_find(const StageList *list, const char *name)
{
    for (int i = 0; i < list->count; i++) {
        if (strcmp(list->names[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

bool stage_list_load(const StageList *list, int index, Stage *stage)
{
    char path[PATH_SIZE];

    make_path(path, list->names[index]);
    return stage_load(stage, path);
}
