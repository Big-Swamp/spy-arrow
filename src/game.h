#ifndef GAME_H
#define GAME_H

#include "stage.h"

typedef enum {
    GAME_PLAYING,
    GAME_CLEARED,
    GAME_CAUGHT,
    GAME_OUT_OF_TURNS
} GameStatus;

typedef struct {
    const Stage *stage;
    Action actions[MAX_ACTIONS];
    int action_count;
    int recorded_count;

    GameStatus status;
    int turn;
    int flips_used;
    Cell spy;
    Robot robots[MAX_ROBOTS];
    Direction board[MAX_ROWS][MAX_COLS];
    bool flipped[MAX_ROWS][MAX_COLS];
    bool watched[MAX_ROWS][MAX_COLS];
    Cell trail[MAX_TURNS + 1];
} Game;

void game_start(Game *game, const Stage *stage);
bool game_can_act(const Game *game, Action action);
bool game_act(Game *game, Action action);

bool game_can_undo(const Game *game);
bool game_can_redo(const Game *game);
void game_undo(Game *game);
void game_redo(Game *game);
void game_reset(Game *game);

bool game_is_on_answer(const Game *game);
Action game_next_answer(const Game *game);

#endif
