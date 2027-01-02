#ifndef TEXT_H
#define TEXT_H

#include "raylib.h"
#include "settings.h"

typedef enum {
    TEXT_TITLE,
    TEXT_START,
    TEXT_SETTINGS,
    TEXT_QUIT,
    TEXT_STAGE,
    TEXT_STAGE_OPENED,
    TEXT_CLEAR_ALL_TO_OPEN,
    TEXT_CLEAR_SOME_TO_OPEN,
    TEXT_CLEARED,
    TEXT_HINT,
    TEXT_MENU,
    TEXT_TURNS_LEFT,
    TEXT_TURNS_LIMIT,
    TEXT_FLIPS_LEFT,
    TEXT_FLIP,
    TEXT_UNDO,
    TEXT_REDO,
    TEXT_RESET,
    TEXT_NEXT_STAGE,
    TEXT_TO_SELECT,
    TEXT_RESUME,
    TEXT_RESTART,
    TEXT_BGM,
    TEXT_SE,
    TEXT_SCREEN,
    TEXT_WINDOW,
    TEXT_FULLSCREEN,
    TEXT_LANGUAGE,
    TEXT_LANGUAGE_NAME,
    TEXT_KEYS,
    TEXT_BACK,
    TEXT_GUIDE_MENU,
    TEXT_GUIDE_PLAY_MENU,
    TEXT_GUIDE_SETTINGS,
    TEXT_GUIDE_SELECT,
    TEXT_KEYS_MOVE,
    TEXT_KEYS_FLIP,
    TEXT_KEYS_UNDO,
    TEXT_KEYS_RESET,
    TEXT_KEYS_PEEK,
    TEXT_COUNT
} TextId;

void text_set_language(Language language);
void text_load(void);
void text_unload(void);
const char *text_get(TextId id);
void text_draw(const char *text, float x, float y, int size, Color color);
void text_draw_rotated(const char *text, Vector2 center, int size, float degrees, Color color);
void text_draw_centered(const char *text, Rectangle area, int size, Color color);
int text_width(const char *text, int size);

#endif
