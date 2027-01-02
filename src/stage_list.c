#include "stage_list.h"

#include <stdio.h>
#include <string.h>

#define PATH_SIZE 64

static void make_path(char *path, const char *name)
{
    snprintf(path, PATH_SIZE, "stages/%s.txt", name);
}

static bool add_stage(StageList *list, int group, int number)
{
    char path[PATH_SIZE];
    StageEntry entry = {group, number, ""};

    snprintf(entry.name, sizeof(entry.name), "%d-%d", group, number);
    make_path(path, entry.name);

    FILE *file = fopen(path, "r");
    if (file == NULL) {
        return false;
    }
    fclose(file);
    list->entries[list->count++] = entry;
    return true;
}

void stage_list_scan(StageList *list)
{
    list->count = 0;
    list->group_count = 0;
    while (list->group_count < MAX_GROUPS && add_stage(list, list->group_count + 1, 1)) {
        int number = 2;

        list->group_count++;
        while (number <= STAGES_PER_GROUP && add_stage(list, list->group_count, number)) {
            number++;
        }
    }
}

int stage_list_find(const StageList *list, const char *name)
{
    for (int i = 0; i < list->count; i++) {
        if (strcmp(list->entries[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

int stage_list_index(const StageList *list, int group, int number)
{
    for (int i = 0; i < list->count; i++) {
        if (list->entries[i].group == group && list->entries[i].number == number) {
            return i;
        }
    }
    return -1;
}

int stage_list_group_size(const StageList *list, int group)
{
    int size = 0;

    for (int i = 0; i < list->count; i++) {
        size += list->entries[i].group == group ? 1 : 0;
    }
    return size;
}

bool stage_list_load(const StageList *list, int index, Stage *stage)
{
    char path[PATH_SIZE];

    make_path(path, list->entries[index].name);
    return stage_load(stage, path);
}
