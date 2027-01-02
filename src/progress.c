#include "progress.h"

#include <string.h>

#define LINE_SIZE 1024
#define CLEARS_TO_OPEN 3

static bool is_stage_name(const char *name)
{
    int group;
    int number;
    char rest;

    return strlen(name) < STAGE_NAME_SIZE && sscanf(name, "%d-%d%c", &group, &number, &rest) == 2;
}

static bool parse_line(Progress *progress, char *line)
{
    const char *separators = " \t\r\n";
    const char *keyword = strtok(line, separators);
    const char *value = keyword != NULL ? strtok(NULL, separators) : NULL;

    if (keyword == NULL || keyword[0] == '#') {
        return true;
    }
    if (strcmp(keyword, "version") == 0) {
        int version = 0;
        return value != NULL && sscanf(value, "%d", &version) == 1 && version == SAVE_VERSION;
    }
    if (strcmp(keyword, "clear") == 0) {
        for (; value != NULL; value = strtok(NULL, separators)) {
            if (!is_stage_name(value)) {
                return false;
            }
            progress_mark_cleared(progress, value);
        }
        return true;
    }
    if (strcmp(keyword, "last") == 0) {
        if (value == NULL || !is_stage_name(value)) {
            return false;
        }
        progress_set_last(progress, value);
        return true;
    }
    return false;
}

void progress_load(Progress *progress, const char *path)
{
    char line[LINE_SIZE];
    bool ok = true;
    FILE *file = fopen(path, "r");

    memset(progress, 0, sizeof(*progress));
    if (file == NULL) {
        return;
    }
    while (ok && fgets(line, sizeof(line), file) != NULL) {
        ok = parse_line(progress, line);
    }
    fclose(file);
    if (!ok) {
        memset(progress, 0, sizeof(*progress));
    }
}

bool progress_save(const Progress *progress, const char *path)
{
    FILE *file = save_file_begin(path);

    if (file == NULL) {
        return false;
    }
    fprintf(file, "version %d\nclear", SAVE_VERSION);
    for (int i = 0; i < progress->cleared_count; i++) {
        fprintf(file, " %s", progress->cleared[i]);
    }
    fprintf(file, "\n");
    if (progress->last[0] != '\0') {
        fprintf(file, "last %s\n", progress->last);
    }
    return save_file_commit(file, path);
}

bool progress_is_cleared(const Progress *progress, const char *name)
{
    for (int i = 0; i < progress->cleared_count; i++) {
        if (strcmp(progress->cleared[i], name) == 0) {
            return true;
        }
    }
    return false;
}

void progress_mark_cleared(Progress *progress, const char *name)
{
    if (!progress_is_cleared(progress, name) && progress->cleared_count < MAX_STAGES) {
        snprintf(progress->cleared[progress->cleared_count++], STAGE_NAME_SIZE, "%s", name);
    }
}

void progress_set_last(Progress *progress, const char *name)
{
    snprintf(progress->last, sizeof(progress->last), "%s", name);
}

int progress_clears_to_open(const StageList *list, int group)
{
    int size = stage_list_group_size(list, group - 1);

    return group == 2 || size < CLEARS_TO_OPEN ? size : CLEARS_TO_OPEN;
}

bool progress_group_is_open(const Progress *progress, const StageList *list, int group)
{
    int cleared = 0;

    if (group == 1) {
        return true;
    }
    for (int i = 0; i < list->count; i++) {
        const StageEntry *entry = &list->entries[i];
        cleared += entry->group == group - 1 && progress_is_cleared(progress, entry->name) ? 1 : 0;
    }
    return cleared >= progress_clears_to_open(list, group);
}
