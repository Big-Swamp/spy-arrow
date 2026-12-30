#ifndef TEXT_H
#define TEXT_H

#include "raylib.h"

typedef enum {
    TEXT_TITLE,
    TEXT_STAGE,
    TEXT_HINT,
    TEXT_MENU,
    TEXT_TURNS_LEFT,
    TEXT_TURNS_UNIT,
    TEXT_FLIPS_LEFT,
    TEXT_FLIP,
    TEXT_UNDO,
    TEXT_REDO,
    TEXT_RESET,
    TEXT_NEXT_STAGE,
    TEXT_PREVIOUS_STAGE,
    TEXT_RESUME,
    TEXT_RESTART,
    TEXT_QUIT,
    TEXT_KEYS_MOVE,
    TEXT_KEYS_FLIP,
    TEXT_KEYS_UNDO,
    TEXT_KEYS_RESET,
    TEXT_KEYS_PEEK,
    TEXT_COUNT
} TextId;

void text_load(void);
void text_unload(void);
const char *text_get(TextId id);
void text_draw(const char *text, float x, float y, int size, Color color);
void text_draw_centered(const char *text, Rectangle area, int size, Color color);
int text_width(const char *text, int size);

#endif
