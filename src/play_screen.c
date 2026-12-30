#include "play_screen.h"

#include <math.h>

#include "raylib.h"
#include "sprite.h"
#include "text.h"
#include "ui.h"

#define HEADER_HEIGHT 64
#define PANEL_WIDTH 340
#define PANEL_X (CANVAS_WIDTH - PANEL_WIDTH)
#define FIELD_MARGIN 32
#define MAX_CELL_SIZE 96
#define SPRITE_UNIT 16
#define PAD_SIZE 64
#define PAD_GAP 8
#define PAD_Y 268
#define PAD_ICON_SIZE 48.0f
#define BOARD_BORDER 8.0f
#define MOVE_TIME 0.16f
#define ALERT_TIME 0.9f

typedef enum {
    MENU_RESUME,
    MENU_RESTART,
    MENU_NEXT,
    MENU_PREVIOUS,
    MENU_QUIT,
    MENU_COUNT
} MenuItem;

typedef struct {
    Button actions[ACTION_NONE];
    Button undo;
    Button redo;
    Button reset;
    Button next;
    Button hint;
    Button menu;
    Button menu_items[MENU_COUNT];
} PlayButtons;

static const TextId MENU_TEXTS[MENU_COUNT] = {
    TEXT_RESUME, TEXT_RESTART, TEXT_NEXT_STAGE, TEXT_PREVIOUS_STAGE, TEXT_QUIT
};

static const SpriteId ROBOT_SPRITES[ROBOT_TYPE_COUNT] = {
    SPRITE_ROBOT_PLUS, SPRITE_ROBOT_ARROW, SPRITE_ROBOT_DIAGONAL, SPRITE_ROBOT_LAMP
};

static Game game;
static Game previous;
static const char *name;
static bool previous_stage_exists;
static bool next_stage_exists;
static bool hint_visible;
static bool menu_open;
static int menu_cursor;
static float state_time;
static Vector2 last_mouse;

static bool menu_item_enabled(int item)
{
    return (item != MENU_NEXT || next_stage_exists)
        && (item != MENU_PREVIOUS || previous_stage_exists);
}

static bool game_is_lost(void)
{
    return game.status == GAME_CAUGHT || game.status == GAME_OUT_OF_TURNS;
}

static Action hinted_action(void)
{
    return hint_visible && game.status == GAME_PLAYING ? game_next_answer(&game) : ACTION_NONE;
}

static Rectangle pad_area(int col, int row)
{
    float step = PAD_SIZE + PAD_GAP;
    float left = PANEL_X + (PANEL_WIDTH - 3 * step + PAD_GAP) / 2.0f;

    return (Rectangle){left + step * (float)col, PAD_Y + step * (float)row, PAD_SIZE, PAD_SIZE};
}

static PlayButtons layout_buttons(void)
{
    PlayButtons buttons = {0};
    Action hinted = hinted_action();
    bool off_answer = hint_visible && game.status == GAME_PLAYING && !game_is_on_answer(&game);
    float x = PANEL_X + 24;

    buttons.actions[ACTION_UP].area = pad_area(1, 0);
    buttons.actions[ACTION_LEFT].area = pad_area(0, 1);
    buttons.actions[ACTION_FLIP].area = pad_area(1, 1);
    buttons.actions[ACTION_RIGHT].area = pad_area(2, 1);
    buttons.actions[ACTION_DOWN].area = pad_area(1, 2);
    for (int action = 0; action < ACTION_NONE; action++) {
        buttons.actions[action].enabled = game_can_act(&game, (Action)action);
        buttons.actions[action].glowing = hinted == (Action)action;
    }
    buttons.undo = (Button){{x, 500, 88, 48}, game_can_undo(&game), game_is_lost() || off_answer};
    buttons.redo = (Button){{x + 96, 500, 88, 48}, game_can_redo(&game), false};
    buttons.reset = (Button){{x + 192, 500, 100, 48}, game_can_undo(&game), false};
    buttons.next = (Button){{x, 572, 292, 64}, game.status == GAME_CLEARED && next_stage_exists, true};
    buttons.hint = (Button){{PANEL_X + 24, 10, 112, 44}, game.status == GAME_PLAYING, hint_visible};
    buttons.menu = (Button){{PANEL_X + 148, 10, 168, 44}, true, false};
    for (int item = 0; item < MENU_COUNT; item++) {
        buttons.menu_items[item] = (Button){
            {CANVAS_WIDTH / 2.0f - 180, 212 + 68.0f * (float)item, 360, 56},
            menu_item_enabled(item),
            menu_cursor == item
        };
    }
    return buttons;
}

static void begin_transition(void)
{
    previous = game;
    state_time = 0.0f;
}

static void perform_action(Action action)
{
    if (game_can_act(&game, action)) {
        begin_transition();
        game_act(&game, action);
        hint_visible = false;
    }
}

static void perform_history(void (*change)(Game *), bool possible)
{
    if (possible) {
        begin_transition();
        change(&game);
        hint_visible = false;
    }
}

static Action pressed_action(const PlayButtons *buttons)
{
    static const int keys[ACTION_NONE][2] = {
        {KEY_UP, KEY_W}, {KEY_RIGHT, KEY_D}, {KEY_DOWN, KEY_S}, {KEY_LEFT, KEY_A}, {KEY_F, KEY_SPACE}
    };

    for (int action = 0; action < ACTION_NONE; action++) {
        if (IsKeyPressed(keys[action][0]) || IsKeyPressed(keys[action][1])
            || ui_button_clicked(&buttons->actions[action])) {
            return (Action)action;
        }
    }
    return ACTION_NONE;
}

static void open_menu(void)
{
    menu_open = true;
    menu_cursor = MENU_RESUME;
    last_mouse = ui_mouse();
}

static PlayResult choose_menu_item(int item)
{
    menu_open = false;
    switch (item) {
    case MENU_RESTART:
        perform_history(game_reset, game_can_undo(&game));
        return PLAY_CONTINUE;
    case MENU_NEXT:
        return PLAY_NEXT_STAGE;
    case MENU_PREVIOUS:
        return PLAY_PREVIOUS_STAGE;
    case MENU_QUIT:
        return PLAY_QUIT;
    default:
        return PLAY_CONTINUE;
    }
}

static void move_menu_cursor(int step)
{
    do {
        menu_cursor = (menu_cursor + step + MENU_COUNT) % MENU_COUNT;
    } while (!menu_item_enabled(menu_cursor));
}

static PlayResult update_menu(const PlayButtons *buttons)
{
    Vector2 mouse = ui_mouse();
    bool mouse_moved = mouse.x != last_mouse.x || mouse.y != last_mouse.y;

    last_mouse = mouse;
    for (int item = 0; item < MENU_COUNT; item++) {
        const Button *button = &buttons->menu_items[item];
        if (ui_button_clicked(button)) {
            return choose_menu_item(item);
        }
        if (mouse_moved && button->enabled && CheckCollisionPointRec(mouse, button->area)) {
            menu_cursor = item;
        }
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        menu_open = false;
    } else if (IsKeyPressed(KEY_ENTER)) {
        return choose_menu_item(menu_cursor);
    } else if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        move_menu_cursor(-1);
    } else if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        move_menu_cursor(1);
    }
    return PLAY_CONTINUE;
}

void play_screen_start(const Stage *stage, const char *stage_name, bool has_previous, bool has_next)
{
    game_start(&game, stage);
    previous = game;
    name = stage_name;
    previous_stage_exists = has_previous;
    next_stage_exists = has_next;
    hint_visible = false;
    menu_open = false;
    state_time = MOVE_TIME;
}

PlayResult play_screen_update(void)
{
    PlayButtons buttons = layout_buttons();

    state_time += GetFrameTime();
    if (menu_open) {
        return update_menu(&buttons);
    }
    if (IsKeyPressed(KEY_ESCAPE) || ui_button_clicked(&buttons.menu)) {
        open_menu();
    } else if (buttons.next.enabled && (IsKeyPressed(KEY_ENTER) || ui_button_clicked(&buttons.next))) {
        return PLAY_NEXT_STAGE;
    } else if (IsKeyPressed(KEY_Z) || ui_button_clicked(&buttons.undo)) {
        perform_history(game_undo, game_can_undo(&game));
    } else if (IsKeyPressed(KEY_X) || ui_button_clicked(&buttons.redo)) {
        perform_history(game_redo, game_can_redo(&game));
    } else if (IsKeyPressed(KEY_R) || ui_button_clicked(&buttons.reset)) {
        perform_history(game_reset, game_can_undo(&game));
    } else if (IsKeyPressed(KEY_H) || ui_button_clicked(&buttons.hint)) {
        hint_visible = game.status == GAME_PLAYING && !hint_visible;
    } else {
        perform_action(pressed_action(&buttons));
    }
    return PLAY_CONTINUE;
}

static float move_progress(void)
{
    float progress = fminf(state_time / MOVE_TIME, 1.0f);
    return progress * progress * (3.0f - 2.0f * progress);
}

static Rectangle board_area(void)
{
    int fit_width = (PANEL_X - 2 * FIELD_MARGIN) / game.stage->cols;
    int fit_height = (CANVAS_HEIGHT - HEADER_HEIGHT - 2 * FIELD_MARGIN) / game.stage->rows;
    int size = fit_width < fit_height ? fit_width : fit_height;

    size = size > MAX_CELL_SIZE ? MAX_CELL_SIZE : size / SPRITE_UNIT * SPRITE_UNIT;
    int width = size * game.stage->cols;
    int height = size * game.stage->rows;
    int x = (PANEL_X - width) / 2;
    int y = HEADER_HEIGHT + (CANVAS_HEIGHT - HEADER_HEIGHT - height) / 2;

    if (game_is_lost() && state_time > MOVE_TIME && state_time < MOVE_TIME + 0.3f) {
        x += (int)(8.0f * sinf(state_time * 60.0f));
    }
    return (Rectangle){(float)x, (float)y, (float)width, (float)height};
}

static Rectangle cell_area(Rectangle board, Cell cell)
{
    float size = board.width / (float)game.stage->cols;
    return (Rectangle){board.x + size * (float)cell.col, board.y + size * (float)cell.row, size, size};
}

static Vector2 cell_center(Rectangle board, Cell cell)
{
    Rectangle area = cell_area(board, cell);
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

static bool cell_is_occupied(const Game *state, Cell cell)
{
    if (cell_equal(cell, state->spy) || cell_equal(cell, state->stage->door)) {
        return true;
    }
    for (int i = 0; i < state->stage->robot_count; i++) {
        if (cell_equal(cell, state->robots[i].cell)) {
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

static Rectangle robot_area(const Game *state, Rectangle board, int index)
{
    Cell cell = state->robots[index].cell;
    int slot = cell_equal(cell, state->spy) ? 1 : 0;

    for (int i = 0; i < index; i++) {
        slot += cell_equal(cell, state->robots[i].cell) ? 1 : 0;
    }
    return slot_area(cell_area(board, cell), slot);
}

static Rectangle door_area(const Game *state, Rectangle board)
{
    Cell cell = state->stage->door;
    int slot = cell_equal(cell, state->spy) ? 1 : 0;

    for (int i = 0; i < state->stage->robot_count; i++) {
        slot += cell_equal(cell, state->robots[i].cell) ? 1 : 0;
    }
    return slot_area(cell_area(board, cell), slot);
}

static void draw_floor(Rectangle board)
{
    for (int row = 0; row < game.stage->rows; row++) {
        for (int col = 0; col < game.stage->cols; col++) {
            Cell cell = {row, col};
            if (stage_has_cell(game.stage, cell)) {
                sprite_draw(game.watched[row][col] ? SPRITE_FLOOR_WATCHED : SPRITE_FLOOR, cell_area(board, cell));
            }
        }
    }
}

static void draw_trail(Rectangle board)
{
    float thickness = board.width / (float)game.stage->cols / 12.0f;
    Color color = Fade(COLOR_TRAIL, 0.8f);

    for (int turn = 1; turn <= game.turn; turn++) {
        Vector2 from = cell_center(board, game.trail[turn - 1]);
        Vector2 to = cell_center(board, game.trail[turn]);
        if (turn == game.turn && game.turn > previous.turn) {
            to.x = lerp(from.x, to.x, move_progress());
            to.y = lerp(from.y, to.y, move_progress());
        }
        DrawRectangleRec((Rectangle){
            fminf(from.x, to.x) - thickness / 2.0f, fminf(from.y, to.y) - thickness / 2.0f,
            fabsf(to.x - from.x) + thickness, fabsf(to.y - from.y) + thickness
        }, color);
    }
}

static void draw_arrows(Rectangle board, bool arrows_only)
{
    for (int row = 0; row < game.stage->rows; row++) {
        for (int col = 0; col < game.stage->cols; col++) {
            Cell cell = {row, col};
            Rectangle area = cell_area(board, cell);
            float unit = area.width / 6.0f;
            bool flipped = game.flipped[row][col];
            Color color = flipped ? COLOR_ACCENT : COLOR_ARROW;

            if (!stage_has_cell(game.stage, cell)) {
                continue;
            }
            if (cell_is_occupied(&game, cell) && !arrows_only) {
                Rectangle badge = {area.x + unit * 3.9f, area.y + unit * 3.9f, unit * 1.9f, unit * 1.9f};
                DrawRectangleRec(badge, flipped ? COLOR_ACCENT : COLOR_BACKGROUND);
                sprite_draw_rotated(SPRITE_ARROW, badge, game.board[row][col], flipped ? COLOR_BACKGROUND : WHITE);
            } else {
                Rectangle center = {area.x + unit, area.y + unit, unit * 4.0f, unit * 4.0f};
                sprite_draw_rotated(SPRITE_ARROW, center, game.board[row][col], color);
            }
        }
    }
}

static void draw_characters(Rectangle board)
{
    float progress = move_progress();
    Rectangle spy_from = slot_area(cell_area(board, previous.spy), 0);
    Rectangle spy_to = slot_area(cell_area(board, game.spy), 0);

    sprite_draw(SPRITE_DOOR, lerp_area(door_area(&previous, board), door_area(&game, board), progress));
    for (int i = 0; i < game.stage->robot_count; i++) {
        const Robot *robot = &game.robots[i];
        Rectangle area = lerp_area(robot_area(&previous, board, i), robot_area(&game, board, i), progress);

        sprite_draw(ROBOT_SPRITES[robot->type], area);
        if (robot->type == ROBOT_LAMP) {
            Rectangle light = {area.x + area.width / 4.0f, area.y, area.width / 2.0f, area.height / 2.0f};
            sprite_draw_rotated(SPRITE_ARROW, light, robot->facing, COLOR_BACKGROUND);
        }
    }
    sprite_draw(SPRITE_SPY, lerp_area(spy_from, spy_to, progress));
}

static void draw_cell_marks(Rectangle board)
{
    Action hinted = hinted_action();

    for (int row = 0; row < game.stage->rows; row++) {
        for (int col = 0; col < game.stage->cols; col++) {
            if (game.flipped[row][col]) {
                DrawRectangleLinesEx(cell_area(board, (Cell){row, col}), 4.0f, COLOR_ACCENT);
            }
        }
    }
    if (hinted != ACTION_NONE) {
        Cell target = hinted == ACTION_FLIP ? game.spy : cell_step(game.spy, (Direction)hinted);
        DrawRectangleLinesEx(cell_area(board, target), 6.0f, Fade(COLOR_ACCENT, 0.3f + 0.7f * ui_pulse()));
    }
    if (game.status == GAME_CAUGHT && state_time > MOVE_TIME) {
        DrawRectangleLinesEx(cell_area(board, game.spy), 6.0f, COLOR_ALERT);
    }
}

static void draw_board(void)
{
    Rectangle board = board_area();
    bool arrows_only = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    Rectangle frame = {
        board.x - BOARD_BORDER, board.y - BOARD_BORDER,
        board.width + 2.0f * BOARD_BORDER, board.height + 2.0f * BOARD_BORDER
    };

    DrawRectangleRec(frame, COLOR_PANEL);
    DrawRectangleLinesEx(frame, BOARD_BORDER / 2.0f, COLOR_LINE);
    draw_floor(board);
    if (!arrows_only) {
        draw_trail(board);
    }
    draw_arrows(board, arrows_only);
    if (!arrows_only) {
        draw_characters(board);
    }
    draw_cell_marks(board);
}

static void draw_header(const PlayButtons *buttons)
{
    DrawRectangle(0, 0, CANVAS_WIDTH, HEADER_HEIGHT, COLOR_PANEL);
    DrawRectangle(0, HEADER_HEIGHT - 4, CANVAS_WIDTH, 4, COLOR_LINE);
    text_draw(TextFormat("%s %s", text_get(TEXT_STAGE), name), 24, 14, 32, COLOR_TEXT);
    ui_draw_text_button(&buttons->hint, text_get(TEXT_HINT), 24);
    ui_draw_text_button(&buttons->menu, text_get(TEXT_MENU), 24);
}

static void draw_counters(void)
{
    float x = PANEL_X + 24;
    const char *turns = TextFormat("%d", game.stage->turns - game.turn);

    text_draw(text_get(TEXT_TURNS_LEFT), x, 84, 20, COLOR_TEXT_SUB);
    text_draw(turns, x, 108, 48, COLOR_ACCENT);
    text_draw(TextFormat(" / %d%s", game.stage->turns, text_get(TEXT_TURNS_UNIT)),
        x + (float)text_width(turns, 48), 128, 24, COLOR_TEXT_SUB);
    if (game.stage->flips > 0) {
        text_draw(text_get(TEXT_FLIPS_LEFT), x, 176, 20, COLOR_TEXT_SUB);
    }
    for (int i = 0; i < game.stage->flips; i++) {
        Rectangle dot = {x + 32.0f * (float)i, 206, 24, 24};
        if (i < game.stage->flips - game.flips_used) {
            DrawRectangleRec(dot, COLOR_ACCENT);
        }
        DrawRectangleLinesEx(dot, 4.0f, COLOR_ACCENT);
    }
}

static void draw_pad(const PlayButtons *buttons)
{
    for (int action = 0; action < ACTION_FLIP; action++) {
        const Button *button = &buttons->actions[action];
        Rectangle icon = {
            button->area.x + (PAD_SIZE - PAD_ICON_SIZE) / 2.0f, button->area.y + (PAD_SIZE - PAD_ICON_SIZE) / 2.0f,
            PAD_ICON_SIZE, PAD_ICON_SIZE
        };
        ui_draw_button(button);
        sprite_draw_rotated(SPRITE_ARROW, icon, action, Fade(COLOR_TEXT, button->enabled ? 1.0f : 0.35f));
    }
    ui_draw_text_button(&buttons->actions[ACTION_FLIP], text_get(TEXT_FLIP), 24);
}

static void draw_key_guide(void)
{
    for (int i = 0; i <= TEXT_KEYS_PEEK - TEXT_KEYS_MOVE; i++) {
        text_draw(text_get((TextId)(TEXT_KEYS_MOVE + i)), PANEL_X + 24, 566 + 28.0f * (float)i, 20, COLOR_TEXT_SUB);
    }
}

static void draw_panel(const PlayButtons *buttons)
{
    DrawRectangle(PANEL_X, HEADER_HEIGHT, PANEL_WIDTH, CANVAS_HEIGHT - HEADER_HEIGHT, COLOR_PANEL);
    DrawRectangle(PANEL_X, HEADER_HEIGHT, 4, CANVAS_HEIGHT - HEADER_HEIGHT, COLOR_LINE);
    draw_counters();
    draw_pad(buttons);
    ui_draw_text_button(&buttons->undo, text_get(TEXT_UNDO), 24);
    ui_draw_text_button(&buttons->redo, text_get(TEXT_REDO), 24);
    ui_draw_text_button(&buttons->reset, text_get(TEXT_RESET), 20);
    if (buttons->next.enabled) {
        ui_draw_text_button(&buttons->next, text_get(TEXT_NEXT_STAGE), 32);
    } else {
        draw_key_guide();
    }
}

static void draw_result_glow(void)
{
    float time = state_time - MOVE_TIME;

    if (time < 0.0f) {
        return;
    }
    if (game.status == GAME_CLEARED) {
        ui_draw_edge_glow(COLOR_CLEAR, fminf(time * 4.0f, 0.8f));
    } else if (game_is_lost()) {
        float strength = time < ALERT_TIME ? 0.65f + 0.35f * cosf(time * 20.0f) : 0.5f;
        ui_draw_edge_glow(COLOR_ALERT, strength);
    }
}

static void draw_menu(const PlayButtons *buttons)
{
    Rectangle window = {CANVAS_WIDTH / 2.0f - 240, 120, 480, 460};
    Rectangle heading = {window.x, window.y + 24, window.width, 48};

    DrawRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, Fade(BLACK, 0.7f));
    DrawRectangleRec(window, COLOR_PANEL);
    DrawRectangleLinesEx(window, 4.0f, COLOR_LINE);
    text_draw_centered(text_get(TEXT_MENU), heading, 32, COLOR_TEXT);
    for (int item = 0; item < MENU_COUNT; item++) {
        ui_draw_text_button(&buttons->menu_items[item], text_get(MENU_TEXTS[item]), 24);
    }
}

void play_screen_draw(void)
{
    PlayButtons buttons = layout_buttons();

    draw_board();
    draw_header(&buttons);
    draw_panel(&buttons);
    draw_result_glow();
    if (menu_open) {
        draw_menu(&buttons);
    }
}
