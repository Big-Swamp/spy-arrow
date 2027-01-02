#include "settings_screen.h"

#include "sprite.h"
#include "text.h"
#include "ui.h"

#define ROW_WIDTH 800
#define ROW_HEIGHT 62
#define KEYS_ROW_HEIGHT 128
#define ROW_GAP 10
#define ROWS_Y 130

typedef enum {
    ROW_BGM,
    ROW_SE,
    ROW_SCREEN,
    ROW_LANGUAGE,
    ROW_KEYS,
    ROW_BACK,
    ROW_COUNT
} Row;

static const TextId ROW_TEXTS[ROW_COUNT] = {
    TEXT_BGM, TEXT_SE, TEXT_SCREEN, TEXT_LANGUAGE, TEXT_KEYS, TEXT_BACK
};

static int cursor;

static Rectangle row_area(int row)
{
    float y = ROWS_Y + (float)((ROW_HEIGHT + ROW_GAP) * row);

    if (row > ROW_KEYS) {
        y += KEYS_ROW_HEIGHT - ROW_HEIGHT;
    }
    return (Rectangle){
        (CANVAS_WIDTH - ROW_WIDTH) / 2.0f, y, ROW_WIDTH, row == ROW_KEYS ? KEYS_ROW_HEIGHT : ROW_HEIGHT
    };
}

static bool row_has_value(int row)
{
    return row <= ROW_LANGUAGE;
}

static Rectangle arrow_area(int row, int step)
{
    Rectangle area = row_area(row);
    return (Rectangle){area.x + (step < 0 ? 330.0f : 740.0f), area.y + 11.0f, 40.0f, 40.0f};
}

static int clamp_volume(int volume)
{
    if (volume < 0) {
        return 0;
    }
    return volume > MAX_VOLUME ? MAX_VOLUME : volume;
}

static void change_value(Settings *settings, int row, int step)
{
    switch (row) {
    case ROW_BGM:
        settings->bgm_volume = clamp_volume(settings->bgm_volume + step);
        break;
    case ROW_SE:
        settings->se_volume = clamp_volume(settings->se_volume + step);
        break;
    case ROW_SCREEN:
        settings->fullscreen = !settings->fullscreen;
        break;
    case ROW_LANGUAGE:
        settings->language = (Language)((settings->language + LANGUAGE_COUNT + step) % LANGUAGE_COUNT);
        break;
    default:
        break;
    }
}

void settings_screen_start(void)
{
    cursor = ROW_BGM;
}

static bool update_mouse(Settings *settings)
{
    for (int row = 0; row < ROW_COUNT; row++) {
        if (ui_mouse_moved() && ui_area_hovered(row_area(row))) {
            cursor = row;
        }
        for (int step = -1; row_has_value(row) && step <= 1; step += 2) {
            if (ui_area_clicked(arrow_area(row, step))) {
                change_value(settings, row, step);
            }
        }
    }
    return ui_area_clicked(row_area(ROW_BACK));
}

bool settings_screen_update(Settings *settings)
{
    bool back = update_mouse(settings);

    if (ui_pressed_up()) {
        cursor = (cursor + ROW_COUNT - 1) % ROW_COUNT;
    } else if (ui_pressed_down()) {
        cursor = (cursor + 1) % ROW_COUNT;
    } else if (ui_pressed_left()) {
        change_value(settings, cursor, -1);
    } else if (ui_pressed_right()) {
        change_value(settings, cursor, 1);
    }
    return back || IsKeyPressed(KEY_ESCAPE) || (cursor == ROW_BACK && ui_pressed_decide());
}

static void draw_volume(Rectangle area, int volume)
{
    for (int i = 0; i < MAX_VOLUME; i++) {
        Rectangle bar = {area.x + 394.0f + 33.0f * (float)i, area.y + 18.0f, 24.0f, 26.0f};
        DrawRectangleRec(bar, i < volume ? COLOR_ACCENT : COLOR_LINE);
    }
}

static void draw_keys(Rectangle area)
{
    for (int i = 0; i <= TEXT_KEYS_PEEK - TEXT_KEYS_MOVE; i++) {
        float x = area.x + 290.0f + 270.0f * (float)(i % 2);
        float y = area.y + 20.0f + 32.0f * (float)(i / 2);
        text_draw(text_get((TextId)(TEXT_KEYS_MOVE + i)), x, y, 20, COLOR_TEXT_SUB);
    }
}

static void draw_row(const Settings *settings, int row)
{
    Rectangle area = row_area(row);
    Rectangle value = {area.x + 370.0f, area.y, 370.0f, area.height};

    DrawRectangleRec(area, COLOR_PANEL);
    DrawRectangleLinesEx(area, 4.0f, row == cursor ? COLOR_ACCENT : COLOR_LINE);
    text_draw(text_get(ROW_TEXTS[row]), area.x + 24.0f, area.y + 19.0f, 24, COLOR_TEXT);
    if (row_has_value(row)) {
        sprite_draw_rotated(SPRITE_ARROW, arrow_area(row, -1), 270.0f, COLOR_TEXT_SUB);
        sprite_draw_rotated(SPRITE_ARROW, arrow_area(row, 1), 90.0f, COLOR_TEXT_SUB);
    }
    switch (row) {
    case ROW_BGM:
        draw_volume(area, settings->bgm_volume);
        break;
    case ROW_SE:
        draw_volume(area, settings->se_volume);
        break;
    case ROW_SCREEN:
        text_draw_centered(text_get(settings->fullscreen ? TEXT_FULLSCREEN : TEXT_WINDOW), value, 24, COLOR_TEXT);
        break;
    case ROW_LANGUAGE:
        text_draw_centered(text_get(TEXT_LANGUAGE_NAME), value, 24, COLOR_TEXT);
        break;
    case ROW_KEYS:
        draw_keys(area);
        break;
    default:
        break;
    }
}

void settings_screen_draw(const Settings *settings)
{
    Rectangle heading = {0.0f, 44.0f, CANVAS_WIDTH, 56.0f};
    Rectangle guide = {0.0f, CANVAS_HEIGHT - 44.0f, CANVAS_WIDTH, 24.0f};

    text_draw_centered(text_get(TEXT_SETTINGS), heading, 48, COLOR_TEXT);
    for (int row = 0; row < ROW_COUNT; row++) {
        draw_row(settings, row);
    }
    text_draw_centered(text_get(TEXT_GUIDE_SETTINGS), guide, 20, COLOR_TEXT_SUB);
}
