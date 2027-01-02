#include "board_view.h"

#include <math.h>

#include "sprite.h"
#include "ui.h"

#define SPRITE_UNIT 16

static const SpriteId ROBOT_SPRITES[ROBOT_TYPE_COUNT] = {
    SPRITE_ROBOT_PLUS, SPRITE_ROBOT_ARROW, SPRITE_ROBOT_DIAGONAL, SPRITE_ROBOT_LAMP
};

int board_cell_size(const Stage *stage, int width, int height, int max_size)
{
    int fit_width = width / stage->cols;
    int fit_height = height / stage->rows;
    int size = fit_width < fit_height ? fit_width : fit_height;

    return size > max_size ? max_size : size / SPRITE_UNIT * SPRITE_UNIT;
}

Rectangle board_cell_area(const Stage *stage, Rectangle board, Cell cell)
{
    float size = board.width / (float)stage->cols;
    return (Rectangle){board.x + size * (float)cell.col, board.y + size * (float)cell.row, size, size};
}

static Vector2 cell_center(const Stage *stage, Rectangle board, Cell cell)
{
    Rectangle area = board_cell_area(stage, board, cell);
    return (Vector2){area.x + area.width / 2.0f, area.y + area.height / 2.0f};
}

static float lerp(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

static Rectangle lerp_area(Rectangle from, Rectangle to, float amount)
{
    return (Rectangle){
        lerp(from.x, to.x, amount), lerp(from.y, to.y, amount),
        lerp(from.width, to.width, amount), lerp(from.height, to.height, amount)
    };
}

static float arrow_degrees(Direction direction)
{
    return 90.0f * (float)direction;
}

static bool cell_is_occupied(const Game *game, Cell cell)
{
    if (cell_equal(cell, game->spy) || cell_equal(cell, game->stage->door)) {
        return true;
    }
    for (int i = 0; i < game->stage->robot_count; i++) {
        if (cell_equal(cell, game->robots[i].cell)) {
            return true;
        }
    }
    return false;
}

static Rectangle slot_area(Rectangle cell, int slot)
{
    float unit = cell.width / 6.0f;

    switch (slot) {
    case 0:
        return (Rectangle){cell.x + unit * 0.25f, cell.y + unit * 0.25f, unit * 4.0f, unit * 4.0f};
    case 1:
        return (Rectangle){cell.x + unit * 3.75f, cell.y + unit * 0.25f, unit * 2.0f, unit * 2.0f};
    default:
        return (Rectangle){cell.x + unit * 0.25f, cell.y + unit * 3.75f, unit * 2.0f, unit * 2.0f};
    }
}

static Rectangle shared_area(const Game *game, Rectangle board, Cell cell, int robots_before)
{
    int slot = cell_equal(cell, game->spy) ? 1 : 0;

    for (int i = 0; i < robots_before; i++) {
        slot += cell_equal(cell, game->robots[i].cell) ? 1 : 0;
    }
    return slot_area(board_cell_area(game->stage, board, cell), slot);
}

static void draw_robot(const Robot *robot, Rectangle area)
{
    sprite_draw(ROBOT_SPRITES[robot->type], area);
    if (robot->type == ROBOT_LAMP) {
        Rectangle light = {area.x + area.width / 4.0f, area.y, area.width / 2.0f, area.height / 2.0f};
        sprite_draw_rotated(SPRITE_ARROW, light, arrow_degrees(robot->facing), COLOR_BACKGROUND);
    }
}

void board_draw_floor(const Game *game, Rectangle board)
{
    for (int row = 0; row < game->stage->rows; row++) {
        for (int col = 0; col < game->stage->cols; col++) {
            Cell cell = {row, col};
            if (stage_has_cell(game->stage, cell)) {
                sprite_draw(game->watched[row][col] ? SPRITE_FLOOR_WATCHED : SPRITE_FLOOR,
                    board_cell_area(game->stage, board, cell));
            }
        }
    }
}

void board_draw_trail(const Game *game, const Game *previous, Rectangle board, float progress)
{
    float thickness = board.width / (float)game->stage->cols / 12.0f;

    for (int turn = 1; turn <= game->turn; turn++) {
        Vector2 from = cell_center(game->stage, board, game->trail[turn - 1]);
        Vector2 to = cell_center(game->stage, board, game->trail[turn]);

        if (turn == game->turn && game->turn > previous->turn) {
            to.x = lerp(from.x, to.x, progress);
            to.y = lerp(from.y, to.y, progress);
        }
        DrawRectangleRec((Rectangle){
            fminf(from.x, to.x) - thickness / 2.0f, fminf(from.y, to.y) - thickness / 2.0f,
            fabsf(to.x - from.x) + thickness, fabsf(to.y - from.y) + thickness
        }, Fade(COLOR_TRAIL, 0.8f));
    }
}

void board_draw_arrows(const Game *game, Rectangle board, bool arrows_only)
{
    for (int row = 0; row < game->stage->rows; row++) {
        for (int col = 0; col < game->stage->cols; col++) {
            Cell cell = {row, col};
            Rectangle area = board_cell_area(game->stage, board, cell);
            float unit = area.width / 6.0f;
            bool flipped = game->flipped[row][col];

            if (!stage_has_cell(game->stage, cell)) {
                continue;
            }
            if (cell_is_occupied(game, cell) && !arrows_only) {
                Rectangle badge = {area.x + unit * 3.9f, area.y + unit * 3.9f, unit * 1.9f, unit * 1.9f};
                DrawRectangleRec(badge, flipped ? COLOR_ACCENT : COLOR_BACKGROUND);
                sprite_draw_rotated(SPRITE_ARROW, badge, arrow_degrees(game->board[row][col]),
                    flipped ? COLOR_BACKGROUND : WHITE);
            } else {
                Rectangle center = {area.x + unit, area.y + unit, unit * 4.0f, unit * 4.0f};
                sprite_draw_rotated(SPRITE_ARROW, center, arrow_degrees(game->board[row][col]),
                    flipped ? COLOR_ACCENT : COLOR_ARROW);
            }
        }
    }
}

void board_draw_characters(const Game *game, const Game *previous, Rectangle board, float progress)
{
    const Stage *stage = game->stage;
    Rectangle door_from = shared_area(previous, board, stage->door, stage->robot_count);
    Rectangle door_to = shared_area(game, board, stage->door, stage->robot_count);
    Rectangle spy_from = slot_area(board_cell_area(stage, board, previous->spy), 0);
    Rectangle spy_to = slot_area(board_cell_area(stage, board, game->spy), 0);

    sprite_draw(SPRITE_DOOR, lerp_area(door_from, door_to, progress));
    for (int i = 0; i < stage->robot_count; i++) {
        Rectangle from = shared_area(previous, board, previous->robots[i].cell, i);
        Rectangle to = shared_area(game, board, game->robots[i].cell, i);
        draw_robot(&game->robots[i], lerp_area(from, to, progress));
    }
    sprite_draw(SPRITE_SPY, lerp_area(spy_from, spy_to, progress));
}

void board_draw_preview(const Stage *stage, Rectangle area)
{
    int size = board_cell_size(stage, (int)area.width, (int)area.height, 48);
    Rectangle board = {0.0f, 0.0f, (float)(size * stage->cols), (float)(size * stage->rows)};
    Game game;

    board.x = (float)(int)(area.x + (area.width - board.width) / 2.0f);
    board.y = (float)(int)(area.y + (area.height - board.height) / 2.0f);
    game_start(&game, stage);
    for (int row = 0; row < stage->rows; row++) {
        for (int col = 0; col < stage->cols; col++) {
            Cell cell = {row, col};
            Rectangle tile = board_cell_area(stage, board, cell);

            if (stage_has_cell(stage, cell)) {
                sprite_draw(SPRITE_FLOOR, tile);
                if (!cell_is_occupied(&game, cell)) {
                    sprite_draw_rotated(SPRITE_ARROW, tile, arrow_degrees(stage->board[row][col]), COLOR_ARROW);
                }
            }
        }
    }
    sprite_draw(SPRITE_DOOR, board_cell_area(stage, board, stage->door));
    for (int i = 0; i < stage->robot_count; i++) {
        draw_robot(&stage->robots[i], board_cell_area(stage, board, stage->robots[i].cell));
    }
    sprite_draw(SPRITE_SPY, board_cell_area(stage, board, stage->spy));
}
