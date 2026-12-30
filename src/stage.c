#include "stage.h"

#include <stdio.h>
#include <string.h>

#define LINE_SIZE 256

static const char DIRECTION_LETTERS[] = "URDL";
static const char ACTION_LETTERS[] = "URDLF";
static const char *ROBOT_NAMES[ROBOT_TYPE_COUNT] = {"plus", "arrow", "diagonal", "lamp"};

Cell cell_step(Cell cell, Direction direction)
{
    static const Cell offsets[DIR_COUNT] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};

    cell.row += offsets[direction].row;
    cell.col += offsets[direction].col;
    return cell;
}

bool cell_equal(Cell a, Cell b)
{
    return a.row == b.row && a.col == b.col;
}

Direction direction_opposite(Direction direction)
{
    return (Direction)((direction + 2) % DIR_COUNT);
}

Direction direction_clockwise(Direction direction)
{
    return (Direction)((direction + 1) % DIR_COUNT);
}

bool stage_has_cell(const Stage *stage, Cell cell)
{
    return cell.row >= 0 && cell.row < stage->rows
        && cell.col >= 0 && cell.col < stage->cols
        && stage->board[cell.row][cell.col] != DIR_NONE;
}

static int letter_index(const char *letters, char letter)
{
    const char *found = letter != '\0' ? strchr(letters, letter) : NULL;
    return found != NULL ? (int)(found - letters) : -1;
}

static bool parse_board_row(Stage *stage, const char *text)
{
    int length = (int)strlen(text);

    if (stage->rows >= MAX_ROWS || length > MAX_COLS) {
        return false;
    }
    if (stage->rows > 0 && length != stage->cols) {
        return false;
    }
    for (int col = 0; col < length; col++) {
        int index = letter_index(DIRECTION_LETTERS, text[col]);
        if (index < 0 && text[col] != '.') {
            return false;
        }
        stage->board[stage->rows][col] = index < 0 ? DIR_NONE : (Direction)index;
    }
    stage->cols = length;
    stage->rows++;
    return true;
}

static bool parse_robot(Stage *stage, const char *line)
{
    char name[16];
    char facing = '\0';
    Robot robot = {ROBOT_PLUS, {0, 0}, DIR_UP};
    int type = 0;
    int fields = sscanf(line, "robot %15s %d %d %c", name, &robot.cell.row, &robot.cell.col, &facing);

    if (fields < 3 || stage->robot_count >= MAX_ROBOTS) {
        return false;
    }
    while (type < ROBOT_TYPE_COUNT && strcmp(name, ROBOT_NAMES[type]) != 0) {
        type++;
    }
    if (type == ROBOT_TYPE_COUNT) {
        return false;
    }
    robot.type = (RobotType)type;
    if (robot.type == ROBOT_LAMP) {
        int index = letter_index(DIRECTION_LETTERS, facing);
        if (index < 0) {
            return false;
        }
        robot.facing = (Direction)index;
    }
    stage->robots[stage->robot_count++] = robot;
    return true;
}

static bool parse_answer(Stage *stage, const char *text)
{
    stage->answer_length = 0;
    for (; *text != '\0'; text++) {
        int index = letter_index(ACTION_LETTERS, *text);
        if (index < 0 || stage->answer_length >= MAX_ACTIONS) {
            return false;
        }
        stage->answer[stage->answer_length++] = (Action)index;
    }
    return true;
}

static bool parse_line(Stage *stage, const char *line, bool *in_board)
{
    char keyword[16];
    char value[LINE_SIZE];
    int fields = sscanf(line, "%15s %255s", keyword, value);

    if (fields == 1 && strcmp(keyword, "board") == 0) {
        *in_board = true;
        return true;
    }
    if (fields == 1 && *in_board) {
        return parse_board_row(stage, keyword);
    }
    *in_board = false;
    if (fields < 2) {
        return false;
    }
    if (strcmp(keyword, "turns") == 0) {
        return sscanf(value, "%d", &stage->turns) == 1;
    }
    if (strcmp(keyword, "flips") == 0) {
        return sscanf(value, "%d", &stage->flips) == 1;
    }
    if (strcmp(keyword, "spy") == 0) {
        return sscanf(line, "spy %d %d", &stage->spy.row, &stage->spy.col) == 2;
    }
    if (strcmp(keyword, "door") == 0) {
        return sscanf(line, "door %d %d", &stage->door.row, &stage->door.col) == 2;
    }
    if (strcmp(keyword, "robot") == 0) {
        return parse_robot(stage, line);
    }
    if (strcmp(keyword, "answer") == 0) {
        return parse_answer(stage, value);
    }
    return false;
}

static bool arrows_stay_on_board(const Stage *stage)
{
    for (int row = 0; row < stage->rows; row++) {
        for (int col = 0; col < stage->cols; col++) {
            Cell cell = {row, col};
            if (stage_has_cell(stage, cell)
                && !stage_has_cell(stage, cell_step(cell, stage->board[row][col]))) {
                return false;
            }
        }
    }
    return true;
}

static bool stage_is_valid(const Stage *stage)
{
    if (stage->turns < 1 || stage->turns > MAX_TURNS || stage->flips < 0 || stage->flips > MAX_FLIPS) {
        return false;
    }
    if (!stage_has_cell(stage, stage->spy) || !stage_has_cell(stage, stage->door)) {
        return false;
    }
    for (int i = 0; i < stage->robot_count; i++) {
        if (!stage_has_cell(stage, stage->robots[i].cell)) {
            return false;
        }
    }
    return arrows_stay_on_board(stage);
}

bool stage_load(Stage *stage, const char *path)
{
    char line[LINE_SIZE];
    bool in_board = false;
    bool ok = true;
    FILE *file = fopen(path, "r");

    if (file == NULL) {
        return false;
    }
    memset(stage, 0, sizeof(*stage));
    stage->spy.row = -1;
    stage->door.row = -1;
    while (ok && fgets(line, sizeof(line), file) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] != '\0' && line[0] != '#') {
            ok = parse_line(stage, line, &in_board);
        }
    }
    fclose(file);
    return ok && stage_is_valid(stage);
}
