#include "settings.h"

#include <string.h>

#define LINE_SIZE 128

static const Settings DEFAULT_SETTINGS = {7, 7, false, LANGUAGE_JAPANESE};
static const char *LANGUAGE_CODES[LANGUAGE_COUNT] = {"ja", "en"};

static bool parse_number(const char *value, int max, int *number)
{
    return sscanf(value, "%d", number) == 1 && *number >= 0 && *number <= max;
}

static bool parse_language(const char *value, Language *language)
{
    for (int i = 0; i < LANGUAGE_COUNT; i++) {
        if (strcmp(value, LANGUAGE_CODES[i]) == 0) {
            *language = (Language)i;
            return true;
        }
    }
    return false;
}

static bool parse_line(Settings *settings, const char *line)
{
    char keyword[16];
    char value[16];
    int number = 0;
    int fields = sscanf(line, "%15s %15s", keyword, value);

    if (fields < 1 || keyword[0] == '#') {
        return true;
    }
    if (fields < 2) {
        return false;
    }
    if (strcmp(keyword, "version") == 0) {
        return sscanf(value, "%d", &number) == 1 && number == SAVE_VERSION;
    }
    if (strcmp(keyword, "bgm") == 0) {
        return parse_number(value, MAX_VOLUME, &settings->bgm_volume);
    }
    if (strcmp(keyword, "se") == 0) {
        return parse_number(value, MAX_VOLUME, &settings->se_volume);
    }
    if (strcmp(keyword, "fullscreen") == 0) {
        bool ok = parse_number(value, 1, &number);
        settings->fullscreen = number == 1;
        return ok;
    }
    if (strcmp(keyword, "lang") == 0) {
        return parse_language(value, &settings->language);
    }
    return false;
}

void settings_load(Settings *settings, const char *path)
{
    char line[LINE_SIZE];
    bool ok = true;
    FILE *file = fopen(path, "r");

    *settings = DEFAULT_SETTINGS;
    if (file == NULL) {
        return;
    }
    while (ok && fgets(line, sizeof(line), file) != NULL) {
        ok = parse_line(settings, line);
    }
    fclose(file);
    if (!ok) {
        *settings = DEFAULT_SETTINGS;
    }
}

bool settings_save(const Settings *settings, const char *path)
{
    FILE *file = save_file_begin(path);

    if (file == NULL) {
        return false;
    }
    fprintf(file, "version %d\n", SAVE_VERSION);
    fprintf(file, "bgm %d\n", settings->bgm_volume);
    fprintf(file, "se %d\n", settings->se_volume);
    fprintf(file, "fullscreen %d\n", settings->fullscreen ? 1 : 0);
    fprintf(file, "lang %s\n", LANGUAGE_CODES[settings->language]);
    return save_file_commit(file, path);
}
