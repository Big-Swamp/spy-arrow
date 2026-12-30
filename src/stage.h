#ifndef STAGE_H
#define STAGE_H

#include <stdbool.h>

#define MAX_ROWS 10
#define MAX_COLS 10
#define MAX_ROBOTS 8
#define MAX_TURNS 99
#define MAX_FLIPS 9
#define MAX_ACTIONS (MAX_TURNS + MAX_FLIPS)

typedef enum {
    DIR_UP,
    DIR_RIGHT,
    DIR_DOWN,
    DIR_LEFT,
    DIR_COUNT,
    DIR_NONE = DIR_COUNT
} Direction;

typedef enum {
    ACTION_UP,
    ACTION_RIGHT,
    ACTION_DOWN,
    ACTION_LEFT,
    ACTION_FLIP,
    ACTION_NONE
} Action;

typedef enum {
    ROBOT_PLUS,
    ROBOT_ARROW,
    ROBOT_DIAGONAL,
    ROBOT_LAMP,
    ROBOT_TYPE_COUNT
} RobotType;

typedef struct {
    int row;
    int col;
} Cell;

typedef struct {
    RobotType type;
    Cell cell;
    Direction facing;
} Robot;

typedef struct {
    int turns;
    int flips;
    int rows;
    int cols;
    Direction board[MAX_ROWS][MAX_COLS];
    Cell spy;
    Cell door;
    Robot robots[MAX_ROBOTS];
    int robot_count;
    Action answer[MAX_ACTIONS];
    int answer_length;
} Stage;

bool stage_load(Stage *stage, const char *path);
bool stage_has_cell(const Stage *stage, Cell cell);

Cell cell_step(Cell cell, Direction direction);
bool cell_equal(Cell a, Cell b);
Direction direction_opposite(Direction direction);
Direction direction_clockwise(Direction direction);

#endif
