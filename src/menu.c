#include "menu.h"

#include "ui.h"

#define ITEM_WIDTH 420
#define ITEM_HEIGHT 64
#define ITEM_GAP 14

static Rectangle item_area(const Menu *menu, int item)
{
    return (Rectangle){
        (CANVAS_WIDTH - ITEM_WIDTH) / 2.0f, menu->y + (float)((ITEM_HEIGHT + ITEM_GAP) * item), ITEM_WIDTH, ITEM_HEIGHT
    };
}

int menu_update(Menu *menu)
{
    for (int item = 0; item < menu->count; item++) {
        if (ui_area_hovered(item_area(menu, item))) {
            if (ui_mouse_moved()) {
                menu->cursor = item;
            }
            if (ui_area_clicked(item_area(menu, item))) {
                menu->cursor = item;
                return item;
            }
        }
    }
    if (ui_pressed_up()) {
        menu->cursor = (menu->cursor + menu->count - 1) % menu->count;
    } else if (ui_pressed_down()) {
        menu->cursor = (menu->cursor + 1) % menu->count;
    } else if (ui_pressed_decide()) {
        return menu->cursor;
    }
    return MENU_NONE;
}

void menu_draw(const Menu *menu)
{
    for (int item = 0; item < menu->count; item++) {
        Rectangle area = item_area(menu, item);
        bool selected = item == menu->cursor;

        DrawRectangleRec(area, selected ? COLOR_ACCENT : COLOR_BUTTON);
        DrawRectangleLinesEx(area, 4.0f, selected ? COLOR_TEXT : COLOR_LINE);
        text_draw_centered(text_get(menu->items[item]), area, 32, selected ? COLOR_BACKGROUND : COLOR_TEXT);
    }
}
