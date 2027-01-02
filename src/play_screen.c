#include "play_screen.h"

#include <math.h>

#include "board_view.h"
#include "menu.h"
#include "raylib.h"
#include "sprite.h"
#include "text.h"
#include "ui.h"

#define HEADER_HEIGHT 64
#define PANEL_WIDTH 340
#define PANEL_X (CANVAS_WIDTH - PANEL_WIDTH)
#define FIELD_MARGIN 32
#define MAX_CELL_SIZE 96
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
    MENU_SELECT,
    MENU_SETTINGS,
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
} PlayButtons;

static const TextId MENU_ITEMS[MENU_COUNT] = {TEXT_RESUME, TEXT_RESTART, TEXT_TO_SELECT, TEXT_SETTINGS};

static Game game;
static Game previous;
static const char *name;
static bool next_puzzle_exists;
static bool hint_visible;
static bool menu_open;
static float state_time;
static Menu menu = {MENU_ITEMS, MENU_COUNT, MENU_RESUME, 250.0f};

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
    buttons.next = (Button){{x, 572, 292, 64}, game.status == GAME_CLEARED, true};
    buttons.hint = (Button){{PANEL_X + 24, 10, 112, 44}, game.status == GAME_PLAYING, hint_visible};
    buttons.menu = (Button){{PANEL_X + 148, 10, 168, 44}, true, false};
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

static PlayResult update_menu(void)
{
    int chosen = menu_update(&menu);

    if (IsKeyPressed(KEY_ESCAPE) || chosen == MENU_RESUME) {
        menu_open = false;
    } else if (chosen == MENU_RESTART) {
        menu_open = false;
        perform_history(game_reset, game_can_undo(&game));
    } else if (chosen == MENU_SELECT) {
        return PLAY_SELECT;
    } else if (chosen == MENU_SETTINGS) {
        return PLAY_SETTINGS;
    }
    return PLAY_CONTINUE;
}

void play_screen_start(const Stage *stage, const char *stage_name)
{
    game_start(&game, stage);
    previous = game;
    name = stage_name;
    next_puzzle_exists = false;
    hint_visible = false;
    menu_open = false;
    state_time = MOVE_TIME;
}

void play_screen_set_next(bool exists)
{
    next_puzzle_exists = exists;
}

static void update_game(const PlayButtons *buttons)
{
    if (IsKeyPressed(KEY_Z) || ui_button_clicked(&buttons->undo)) {
        perform_history(game_undo, game_can_undo(&game));
    } else if (IsKeyPressed(KEY_X) || ui_button_clicked(&buttons->redo)) {
        perform_history(game_redo, game_can_redo(&game));
    } else if (IsKeyPressed(KEY_R) || ui_button_clicked(&buttons->reset)) {
        perform_history(game_reset, game_can_undo(&game));
    } else if (IsKeyPressed(KEY_H) || ui_button_clicked(&buttons->hint)) {
        hint_visible = game.status == GAME_PLAYING && !hint_visible;
    } else {
        perform_action(pressed_action(buttons));
    }
}

PlayResult play_screen_update(void)
{
    PlayButtons buttons = layout_buttons();
    GameStatus status = game.status;

    state_time += GetFrameTime();
    if (menu_open) {
        return update_menu();
    }
    if (IsKeyPressed(KEY_ESCAPE) || ui_button_clicked(&buttons.menu)) {
        menu_open = true;
        menu.cursor = MENU_RESUME;
        return PLAY_CONTINUE;
    }
    if (buttons.next.enabled && (IsKeyPressed(KEY_ENTER) || ui_button_clicked(&buttons.next))) {
        return next_puzzle_exists ? PLAY_NEXT : PLAY_SELECT;
    }
    update_game(&buttons);
    return status != GAME_CLEARED && game.status == GAME_CLEARED ? PLAY_CLEARED : PLAY_CONTINUE;
}

static float move_progress(void)
{
    float progress = fminf(state_time / MOVE_TIME, 1.0f);
    return progress * progress * (3.0f - 2.0f * progress);
}

static Rectangle board_area(void)
{
    int size = board_cell_size(game.stage, PANEL_X - 2 * FIELD_MARGIN,
        CANVAS_HEIGHT - HEADER_HEIGHT - 2 * FIELD_MARGIN, MAX_CELL_SIZE);
    int width = size * game.stage->cols;
    int height = size * game.stage->rows;
    int x = (PANEL_X - width) / 2;
    int y = HEADER_HEIGHT + (CANVAS_HEIGHT - HEADER_HEIGHT - height) / 2;

    if (game_is_lost() && state_time > MOVE_TIME && state_time < MOVE_TIME + 0.3f) {
        x += (int)(8.0f * sinf(state_time * 60.0f));
    }
    return (Rectangle){(float)x, (float)y, (float)width, (float)height};
}

static void draw_cell_marks(Rectangle board)
{
    Action hinted = hinted_action();

    for (int row = 0; row < game.stage->rows; row++) {
        for (int col = 0; col < game.stage->cols; col++) {
            if (game.flipped[row][col]) {
                DrawRectangleLinesEx(board_cell_area(game.stage, board, (Cell){row, col}), 4.0f, COLOR_ACCENT);
            }
        }
    }
    if (hinted != ACTION_NONE) {
        Cell target = hinted == ACTION_FLIP ? game.spy : cell_step(game.spy, (Direction)hinted);
        DrawRectangleLinesEx(board_cell_area(game.stage, board, target), 6.0f, Fade(COLOR_ACCENT, 0.3f + 0.7f * ui_pulse()));
    }
    if (game.status == GAME_CAUGHT && state_time > MOVE_TIME) {
        DrawRectangleLinesEx(board_cell_area(game.stage, board, game.spy), 6.0f, COLOR_ALERT);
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
    board_draw_floor(&game, board);
    if (!arrows_only) {
        board_draw_trail(&game, &previous, board, move_progress());
    }
    board_draw_arrows(&game, board, arrows_only);
    if (!arrows_only) {
        board_draw_characters(&game, &previous, board, move_progress());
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
    text_draw(TextFormat(text_get(TEXT_TURNS_LIMIT), game.stage->turns),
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
        sprite_draw_rotated(SPRITE_ARROW, icon, 90.0f * (float)action, Fade(COLOR_TEXT, button->enabled ? 1.0f : 0.35f));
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
        ui_draw_text_button(&buttons->next, text_get(next_puzzle_exists ? TEXT_NEXT_STAGE : TEXT_TO_SELECT), 32);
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

static void draw_menu(void)
{
    Rectangle heading = {0.0f, 150.0f, CANVAS_WIDTH, 64.0f};
    Rectangle guide = {0.0f, CANVAS_HEIGHT - 56.0f, CANVAS_WIDTH, 32.0f};

    DrawRectangle(0, 0, CANVAS_WIDTH, CANVAS_HEIGHT, Fade(BLACK, 0.7f));
    text_draw_centered(text_get(TEXT_MENU), heading, 48, COLOR_TEXT);
    menu_draw(&menu);
    text_draw_centered(text_get(TEXT_GUIDE_PLAY_MENU), guide, 20, COLOR_TEXT_SUB);
}

void play_screen_draw(void)
{
    PlayButtons buttons = layout_buttons();

    draw_board();
    draw_header(&buttons);
    draw_panel(&buttons);
    draw_result_glow();
    if (menu_open) {
        draw_menu();
    }
}
