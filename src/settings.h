#ifndef SETTINGS_H
#define SETTINGS_H

#include "save_file.h"

#define SETTINGS_PATH SAVE_DIRECTORY "/settings.txt"
#define MAX_VOLUME 10

typedef enum {
    LANGUAGE_JAPANESE,
    LANGUAGE_ENGLISH,
    LANGUAGE_COUNT
} Language;

typedef struct {
    int bgm_volume;
    int se_volume;
    bool fullscreen;
    Language language;
} Settings;

void settings_load(Settings *settings, const char *path);
bool settings_save(const Settings *settings, const char *path);

#endif
