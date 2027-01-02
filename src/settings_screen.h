#ifndef SETTINGS_SCREEN_H
#define SETTINGS_SCREEN_H

#include "settings.h"

void settings_screen_start(void);
bool settings_screen_update(Settings *settings);
void settings_screen_draw(const Settings *settings);

#endif
