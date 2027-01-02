#include "title_screen.h"

#include <math.h>

#include "menu.h"
#include "sprite.h"
#include "ui.h"

#define TILE_SIZE 80.0f
#define WALK_SPEED 64.0f
#define WALKER_COUNT 4

static const TextId MENU_ITEMS[] = {TEXT_START, TEXT_SETTINGS, TEXT_QUIT};
static Menu menu = {MENU_ITEMS, 3, 0, 306.0f};

TitleResult title_screen_update(void)
{
    static const TitleResult results[] = {TITLE_START, TITLE_SETTINGS, TITLE_QUIT};
    int chosen = menu_update(&menu);

    return chosen == MENU_NONE ? TITLE_CONTINUE : results[chosen];
}

static void draw_walkers(float y)
{
    static const SpriteId walkers[WALKER_COUNT] = {
        SPRITE_SPY, SPRITE_ROBOT_PLUS, SPRITE_ROBOT_ARROW, SPRITE_ROBOT_DIAGONAL
    };
    float road = CANVAS_WIDTH + TILE_SIZE * 8.0f;
    float time = (float)GetTime();

    for (float x = 0.0f; x < CANVAS_WIDTH; x += TILE_SIZE) {
        Rectangle tile = {x, y, TILE_SIZE, TILE_SIZE};
        sprite_draw(SPRITE_FLOOR, tile);
        sprite_draw_rotated(SPRITE_ARROW, (Rectangle){x + 16.0f, y + 16.0f, 48.0f, 48.0f}, 90.0f, COLOR_ARROW);
    }
    for (int i = 0; i < WALKER_COUNT; i++) {
        float ahead = i == 0 ? TILE_SIZE * 5.0f : TILE_SIZE * 1.5f * (float)(WALKER_COUNT - 1 - i);
        float x = fmodf(time * WALK_SPEED + ahead, road) - TILE_SIZE;
        float step = fmodf(time * 4.0f + (float)i * 0.5f, 2.0f) < 1.0f ? 0.0f : 4.0f;
        sprite_draw(walkers[i], (Rectangle){x, y - step, TILE_SIZE, TILE_SIZE});
    }
}

void title_screen_draw(void)
{
    Rectangle logo = {0.0f, 110.0f, CANVAS_WIDTH, 96.0f};
    Rectangle shadow = {6.0f, 116.0f, CANVAS_WIDTH, 96.0f};
    Rectangle guide = {0.0f, CANVAS_HEIGHT - 44.0f, CANVAS_WIDTH, 24.0f};

    text_draw_centered(text_get(TEXT_TITLE), shadow, 96, COLOR_LINE);
    text_draw_centered(text_get(TEXT_TITLE), logo, 96, COLOR_ACCENT);
    menu_draw(&menu);
    draw_walkers(568.0f);
    text_draw_centered(text_get(TEXT_GUIDE_MENU), guide, 20, COLOR_TEXT_SUB);
}
