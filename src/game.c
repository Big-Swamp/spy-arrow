#include "game.h"

#include <string.h>

static void watch_cell(Game *game, Cell cell)
{
    if (stage_has_cell(game->stage, cell)) {
        game->watched[cell.row][cell.col] = true;
    }
}

static void watch_line(Game *game, Cell cell, Direction direction)
{
    while (stage_has_cell(game->stage, cell)) {
        watch_cell(game, cell);
        cell = cell_step(cell, direction);
    }
}

static void watch_neighbors(Game *game, Cell cell)
{
    for (int direction = 0; direction < DIR_COUNT; direction++) {
        watch_cell(game, cell_step(cell, (Direction)direction));
    }
}

static void watch_diagonals(Game *game, Cell cell)
{
    for (int direction = 0; direction < DIR_COUNT; direction++) {
        Cell side = cell_step(cell, (Direction)direction);
        watch_cell(game, cell_step(side, direction_clockwise((Direction)direction)));
    }
}

static void update_watched(Game *game)
{
    memset(game->watched, 0, sizeof(game->watched));
    for (int i = 0; i < game->stage->robot_count; i++) {
        const Robot *robot = &game->robots[i];
        Cell cell = robot->cell;

        watch_cell(game, cell);
        switch (robot->type) {
        case ROBOT_PLUS:
            watch_neighbors(game, cell);
            break;
        case ROBOT_ARROW:
            watch_line(game, cell, game->board[cell.row][cell.col]);
            break;
        case ROBOT_DIAGONAL:
            watch_diagonals(game, cell);
            break;
        case ROBOT_LAMP:
            watch_line(game, cell, robot->facing);
            break;
        default:
            break;
        }
    }
}

static void move_robots(Game *game)
{
    for (int i = 0; i < game->stage->robot_count; i++) {
        Robot *robot = &game->robots[i];

        if (robot->type == ROBOT_LAMP) {
            robot->facing = direction_clockwise(robot->facing);
        } else {
            robot->cell = cell_step(robot->cell, game->board[robot->cell.row][robot->cell.col]);
        }
    }
}

static void flip_arrow(Game *game)
{
    Direction *arrow = &game->board[game->spy.row][game->spy.col];

    *arrow = direction_opposite(*arrow);
    game->flipped[game->spy.row][game->spy.col] = true;
    game->flips_used++;
}

static void update_status(Game *game)
{
    if (game->watched[game->spy.row][game->spy.col]) {
        game->status = GAME_CAUGHT;
    } else if (cell_equal(game->spy, game->stage->door)) {
        game->status = GAME_CLEARED;
    } else if (game->turn >= game->stage->turns) {
        game->status = GAME_OUT_OF_TURNS;
    }
}

static void apply_action(Game *game, Action action)
{
    if (action == ACTION_FLIP) {
        flip_arrow(game);
        update_watched(game);
        return;
    }
    move_robots(game);
    game->spy = cell_step(game->spy, (Direction)action);
    game->turn++;
    game->trail[game->turn] = game->spy;
    update_watched(game);
    update_status(game);
}

static void replay_actions(Game *game)
{
    const Stage *stage = game->stage;

    game->status = GAME_PLAYING;
    game->turn = 0;
    game->flips_used = 0;
    game->spy = stage->spy;
    game->trail[0] = stage->spy;
    memcpy(game->robots, stage->robots, sizeof(game->robots));
    memcpy(game->board, stage->board, sizeof(game->board));
    memset(game->flipped, 0, sizeof(game->flipped));
    update_watched(game);
    for (int i = 0; i < game->action_count; i++) {
        apply_action(game, game->actions[i]);
    }
}

void game_start(Game *game, const Stage *stage)
{
    memset(game, 0, sizeof(*game));
    game->stage = stage;
    replay_actions(game);
}

bool game_can_act(const Game *game, Action action)
{
    if (game->status != GAME_PLAYING || action == ACTION_NONE) {
        return false;
    }
    if (action == ACTION_FLIP) {
        Direction arrow = game->board[game->spy.row][game->spy.col];
        return game->flips_used < game->stage->flips
            && !game->flipped[game->spy.row][game->spy.col]
            && stage_has_cell(game->stage, cell_step(game->spy, direction_opposite(arrow)));
    }
    return stage_has_cell(game->stage, cell_step(game->spy, (Direction)action));
}

bool game_act(Game *game, Action action)
{
    if (!game_can_act(game, action)) {
        return false;
    }
    if (!game_can_redo(game) || game->actions[game->action_count] != action) {
        game->actions[game->action_count] = action;
        game->recorded_count = game->action_count + 1;
    }
    game->action_count++;
    apply_action(game, action);
    return true;
}

bool game_can_undo(const Game *game)
{
    return game->action_count > 0;
}

bool game_can_redo(const Game *game)
{
    return game->action_count < game->recorded_count;
}

void game_undo(Game *game)
{
    if (game_can_undo(game)) {
        game->action_count--;
        replay_actions(game);
    }
}

void game_redo(Game *game)
{
    if (game_can_redo(game)) {
        apply_action(game, game->actions[game->action_count++]);
    }
}

void game_reset(Game *game)
{
    game->action_count = 0;
    replay_actions(game);
}

bool game_is_on_answer(const Game *game)
{
    return game->action_count <= game->stage->answer_length
        && memcmp(game->actions, game->stage->answer, game->action_count * sizeof(Action)) == 0;
}

Action game_next_answer(const Game *game)
{
    if (!game_is_on_answer(game) || game->action_count == game->stage->answer_length) {
        return ACTION_NONE;
    }
    return game->stage->answer[game->action_count];
}
