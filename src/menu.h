#ifndef MENU_H
#define MENU_H

#include "text.h"

#define MENU_NONE (-1)

typedef struct {
    const TextId *items;
    int count;
    int cursor;
    float y;
} Menu;

int menu_update(Menu *menu);
void menu_draw(const Menu *menu);

#endif
