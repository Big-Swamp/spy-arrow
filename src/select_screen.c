#include "select_screen.h"

#include <math.h>

#include "board_view.h"
#include "sprite.h"
#include "text.h"
#include "ui.h"

#define CARD_COLS 3
#define CARD_ROWS 2
#define CARD_WIDTH 330
#define CARD_HEIGHT 220
#define CARD_GAP_X 50
#define CARD_GAP_Y 34
#define CARDS_X ((CANVAS_WIDTH - CARD_COLS * CARD_WIDTH - (CARD_COLS - 1) * CARD_GAP_X) / 2)
#define CARDS_Y 118
#define CARD_GROW 8.0f
#define LOCK_SIZE 112.0f

#define REVEAL_TIME 0.3f
#define TOAST_TIME 1.4f
#define TURN_PAGE_TIME 1.1f
#define OPENING_TIME 1.5f

#define COLOR_CARD CLITERAL(Color){228, 230, 242, 255}
#define COLOR_CARD_LOCKED CLITERAL(Color){78, 78, 104, 255}
#define COLOR_QUESTION CLITERAL(Color){62, 84, 150, 255}
#define COLOR_RIBBON CLITERAL(Color){216, 38, 42, 255}

static const StageList *stages;
static const Progress *progress;
static Stage previews[STAGES_PER_GROUP];
static bool preview_loaded[STAGES_PER_GROUP];
static int group;
static int cursor;
static float reveal_time;
static int toast_group;
static float toast_time;
static float opening_time;

static bool group_is_open(void)
{
    return progress_group_is_open(progress, stages, group);
}

static bool group_is_opening(void)
{
    return opening_time < OPENING_TIME;
}

static bool cards_are_ready(void)
{
    return group_is_open() && !group_is_opening() && toast_group == 0;
}

static void set_cursor(int card)
{
    if (card != cursor) {
        cursor = card;
        reveal_time = 0.0f;
    }
}

static void show_group(int new_group)
{
    int size = stage_list_group_size(stages, new_group);

    group = new_group;
    reveal_time = 0.0f;
    cursor = cursor < size ? cursor : size - 1;
    for (int card = 0; card < size; card++) {
        preview_loaded[card] = stage_list_load(stages, stage_list_index(stages, group, card + 1), &previews[card]);
    }
}

void select_screen_start(const StageList *stage_list, const Progress *player_progress, int opened_group)
{
    int last;

    stages = stage_list;
    progress = player_progress;
    last = stage_list_find(stages, progress->last);
    opening_time = OPENING_TIME;
    toast_group = opened_group;
    toast_time = 0.0f;
    cursor = last >= 0 ? stages->entries[last].number - 1 : 0;
    show_group(last >= 0 ? stages->entries[last].group : 1);
}

static Rectangle card_area(int card)
{
    return (Rectangle){
        (float)(CARDS_X + card % CARD_COLS * (CARD_WIDTH + CARD_GAP_X)),
        (float)(CARDS_Y + card / CARD_COLS * (CARD_HEIGHT + CARD_GAP_Y)),
        CARD_WIDTH, CARD_HEIGHT
    };
}

static Button page_button(int step)
{
    bool enabled = group + step >= 1 && group + step <= stages->group_count;
    return (Button){{CANVAS_WIDTH / 2.0f + (float)step * 220.0f - 28.0f, 32.0f, 56.0f, 56.0f}, enabled, false};
}

static void turn_page(int step)
{
    Button button = page_button(step);

    if (button.enabled) {
        show_group(group + step);
    }
}

static void move_horizontally(int step)
{
    int row = cursor / CARD_COLS;
    int col = cursor % CARD_COLS + step;
    bool card_exists = row * CARD_COLS + col < stage_list_group_size(stages, group);

    if (cards_are_ready() && col >= 0 && col < CARD_COLS && card_exists) {
        set_cursor(row * CARD_COLS + col);
    } else if (page_button(step).enabled) {
        cursor = row * CARD_COLS + (step > 0 ? 0 : CARD_COLS - 1);
        turn_page(step);
    }
}

static void move_vertically(int step)
{
    int card = cursor + step * CARD_COLS;

    if (cards_are_ready() && card >= 0 && card < stage_list_group_size(stages, group)) {
        set_cursor(card);
    }
}

static bool update_cards(void)
{
    if (!cards_are_ready()) {
        return false;
    }
    for (int card = 0; card < stage_list_group_size(stages, group); card++) {
        if (ui_mouse_moved() && ui_area_hovered(card_area(card))) {
            set_cursor(card);
        }
        if (ui_area_clicked(card_area(card))) {
            set_cursor(card);
            return true;
        }
    }
    return ui_pressed_decide();
}

static void update_toast(void)
{
    if (toast_group == 0) {
        return;
    }
    toast_time += GetFrameTime();
    if (toast_time >= TURN_PAGE_TIME && group != toast_group) {
        cursor = 0;
        show_group(toast_group);
        opening_time = 0.0f;
    }
    if (toast_time >= TOAST_TIME) {
        toast_group = 0;
    }
}

SelectResult select_screen_update(int *chosen)
{
    Button left = page_button(-1);
    Button right = page_button(1);

    reveal_time += GetFrameTime();
    opening_time += GetFrameTime();
    update_toast();
    if (IsKeyPressed(KEY_ESCAPE)) {
        return SELECT_BACK;
    }
    if (toast_group != 0) {
        return SELECT_CONTINUE;
    }
    if (update_cards()) {
        *chosen = stage_list_index(stages, group, cursor + 1);
        return SELECT_PLAY;
    }
    if (ui_button_clicked(&left)) {
        turn_page(-1);
    } else if (ui_button_clicked(&right)) {
        turn_page(1);
    } else if (ui_pressed_left()) {
        move_horizontally(-1);
    } else if (ui_pressed_right()) {
        move_horizontally(1);
    } else if (ui_pressed_up()) {
        move_vertically(-1);
    } else if (ui_pressed_down()) {
        move_vertically(1);
    }
    return SELECT_CONTINUE;
}

static void draw_lock(Rectangle card, float time)
{
    float lift = fminf(time / 0.4f, 1.0f);
    float leave = fmaxf((time - 0.5f) / 0.7f, 0.0f);
    float size = LOCK_SIZE * (1.0f + 0.5f * leave);
    Color tint = Fade(WHITE, 1.0f - fminf(leave, 1.0f));
    Rectangle area = {
        card.x + (card.width - size) / 2.0f, card.y + (card.height - size) / 2.0f - 20.0f, size, size
    };
    Rectangle shackle = area;

    shackle.y -= 14.0f * lift;
    sprite_draw_rotated(SPRITE_LOCK_SHACKLE, shackle, 20.0f * lift, tint);
    sprite_draw_rotated(SPRITE_LOCK_BODY, area, 0.0f, tint);
}

static void draw_ribbon(Rectangle card)
{
    float right = card.x + card.width;
    float top = card.y;
    Vector2 center = {right - 38.0f, top + 38.0f};

    DrawTriangle((Vector2){right - 94.0f, top}, (Vector2){right, top + 94.0f}, (Vector2){right, top + 58.0f},
        COLOR_RIBBON);
    DrawTriangle((Vector2){right - 94.0f, top}, (Vector2){right, top + 58.0f}, (Vector2){right - 58.0f, top},
        COLOR_RIBBON);
    text_draw_rotated(text_get(TEXT_CLEARED), center, 24, 45.0f, WHITE);
}

static void draw_card_number(Rectangle card, int number, Color color)
{
    Rectangle label = {card.x, card.y + card.height - 46.0f, card.width, 36.0f};
    Rectangle shadow = {label.x + 2.0f, label.y + 2.0f, label.width, label.height};
    const char *text = TextFormat("%d-%d", group, number);

    text_draw_centered(text, shadow, 32, BLACK);
    text_draw_centered(text, label, 32, color);
}

static void draw_selected_card(Rectangle card, int index)
{
    Rectangle grown = {
        card.x - CARD_GROW, card.y - CARD_GROW, card.width + 2.0f * CARD_GROW, card.height + 2.0f * CARD_GROW
    };

    DrawRectangleRec(grown, COLOR_PANEL);
    if (preview_loaded[index]) {
        board_draw_preview(&previews[index], (Rectangle){card.x, card.y, card.width, card.height});
    }
    DrawRectangleRec(grown, Fade(COLOR_PANEL, 1.0f - fminf(reveal_time / REVEAL_TIME, 1.0f)));
    DrawRectangleRec((Rectangle){card.x + card.width / 2.0f - 40.0f, card.y + card.height - 46.0f, 80.0f, 40.0f},
        COLOR_PANEL);
    DrawRectangleLinesEx(grown, 6.0f, COLOR_ACCENT);
}

static void draw_card(int index)
{
    Rectangle card = card_area(index);
    float time = opening_time - 0.08f * (float)index;
    bool locked = !group_is_open();

    if (locked || group_is_opening()) {
        bool unlocked = !locked && time > 0.6f;
        DrawRectangleRec(card, unlocked ? COLOR_CARD : COLOR_CARD_LOCKED);
        if (unlocked && time < 1.1f) {
            DrawRectangleLinesEx(card, 8.0f, COLOR_ACCENT);
        }
        draw_lock(card, locked ? 0.0f : fmaxf(time, 0.0f));
        draw_card_number(card, index + 1, COLOR_TEXT);
        return;
    }
    if (index == cursor) {
        draw_selected_card(card, index);
    } else {
        DrawRectangleRec(card, COLOR_CARD);
        text_draw_centered("?", (Rectangle){card.x, card.y - 16.0f, card.width, card.height}, 128, COLOR_QUESTION);
    }
    draw_card_number(card, index + 1, WHITE);
    if (progress_is_cleared(progress, stages->entries[stage_list_index(stages, group, index + 1)].name)) {
        draw_ribbon(card);
    }
}

static void draw_page_buttons(void)
{
    for (int step = -1; step <= 1; step += 2) {
        Button button = page_button(step);
        Rectangle icon = {button.area.x + 8.0f, button.area.y + 8.0f, 40.0f, 40.0f};

        ui_draw_button(&button);
        sprite_draw_rotated(SPRITE_ARROW, icon, 90.0f * (float)step, Fade(COLOR_TEXT, button.enabled ? 1.0f : 0.25f));
    }
}

static void draw_page_dots(void)
{
    float x = (CANVAS_WIDTH - 28.0f * (float)stages->group_count + 12.0f) / 2.0f;

    for (int i = 1; i <= stages->group_count; i++) {
        Rectangle dot = {x + 28.0f * (float)(i - 1), 650.0f, 16.0f, 16.0f};
        if (progress_group_is_open(progress, stages, i)) {
            DrawRectangleRec(dot, i == group ? COLOR_TEXT : COLOR_LINE);
        } else {
            DrawRectangleLinesEx(dot, 3.0f, i == group ? COLOR_TEXT : COLOR_LINE);
        }
    }
}

static void draw_lock_message(void)
{
    int needed = progress_clears_to_open(stages, group);
    bool all = needed == stage_list_group_size(stages, group - 1);
    const char *text = all
        ? TextFormat(text_get(TEXT_CLEAR_ALL_TO_OPEN), group - 1)
        : TextFormat(text_get(TEXT_CLEAR_SOME_TO_OPEN), group - 1, needed);
    float width = (float)text_width(text, 24) + 48.0f;
    Rectangle box = {(CANVAS_WIDTH - width) / 2.0f, 598.0f, width, 40.0f};

    DrawRectangleRec(box, COLOR_BACKGROUND);
    DrawRectangleLinesEx(box, 4.0f, COLOR_LINE);
    text_draw_centered(text, box, 24, COLOR_TEXT);
}

static void draw_toast(void)
{
    const char *text = TextFormat(text_get(TEXT_STAGE_OPENED), toast_group);
    float width = (float)text_width(text, 48) + 80.0f;
    float grow = fminf(toast_time / 0.2f, 1.0f);
    Rectangle box = {
        (CANVAS_WIDTH - width * grow) / 2.0f, 300.0f - 44.0f * grow, width * grow, 88.0f * grow
    };

    DrawRectangleRec(box, COLOR_ACCENT);
    DrawRectangleLinesEx(box, 6.0f, WHITE);
    if (grow >= 1.0f) {
        text_draw_centered(text, box, 48, COLOR_BACKGROUND);
    }
}

void select_screen_draw(void)
{
    int size = stage_list_group_size(stages, group);
    Rectangle heading = {0.0f, 36.0f, CANVAS_WIDTH, 48.0f};
    Rectangle guide = {0.0f, CANVAS_HEIGHT - 44.0f, CANVAS_WIDTH, 24.0f};

    text_draw_centered(TextFormat("%s %d", text_get(TEXT_STAGE), group), heading, 48, COLOR_TEXT);
    draw_page_buttons();
    for (int card = 0; card < size; card++) {
        draw_card(card);
    }
    if (!group_is_open()) {
        draw_lock_message();
    }
    draw_page_dots();
    text_draw_centered(text_get(TEXT_GUIDE_SELECT), guide, 20, COLOR_TEXT_SUB);
    if (toast_group != 0) {
        draw_toast();
    }
}
