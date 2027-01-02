#include "ui.h"

#include <math.h>

#include "text.h"

#define BORDER 4.0f
#define GLOW_DEPTH 72

static RenderTexture2D canvas;

static Rectangle canvas_area_on_window(void)
{
    float width = (float)GetScreenWidth();
    float height = (float)GetScreenHeight();
    float scale = fminf(width / CANVAS_WIDTH, height / CANVAS_HEIGHT);
    Rectangle area = {0.0f, 0.0f, CANVAS_WIDTH * scale, CANVAS_HEIGHT * scale};

    area.x = (width - area.width) / 2.0f;
    area.y = (height - area.height) / 2.0f;
    return area;
}

void ui_open(const char *title)
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(CANVAS_WIDTH, CANVAS_HEIGHT, title);
    SetWindowMinSize(CANVAS_WIDTH / 2, CANVAS_HEIGHT / 2);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    canvas = LoadRenderTexture(CANVAS_WIDTH, CANVAS_HEIGHT);
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_BILINEAR);
}

void ui_close(void)
{
    UnloadRenderTexture(canvas);
    CloseWindow();
}

void ui_begin_frame(void)
{
    BeginTextureMode(canvas);
    ClearBackground(COLOR_BACKGROUND);
}

void ui_end_frame(void)
{
    Rectangle source = {0.0f, 0.0f, CANVAS_WIDTH, -CANVAS_HEIGHT};

    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(canvas.texture, source, canvas_area_on_window(), (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
    EndDrawing();
}

Vector2 ui_mouse(void)
{
    Rectangle area = canvas_area_on_window();
    Vector2 mouse = GetMousePosition();

    mouse.x = (mouse.x - area.x) * CANVAS_WIDTH / area.width;
    mouse.y = (mouse.y - area.y) * CANVAS_HEIGHT / area.height;
    return mouse;
}

void ui_set_fullscreen(bool fullscreen)
{
    int monitor = GetCurrentMonitor();

    if (IsWindowFullscreen() == fullscreen) {
        return;
    }
    if (fullscreen) {
        SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
        ToggleFullscreen();
    } else {
        ToggleFullscreen();
        SetWindowSize(CANVAS_WIDTH, CANVAS_HEIGHT);
    }
}

bool ui_mouse_moved(void)
{
    Vector2 delta = GetMouseDelta();
    return delta.x != 0.0f || delta.y != 0.0f;
}

bool ui_area_hovered(Rectangle area)
{
    return CheckCollisionPointRec(ui_mouse(), area);
}

bool ui_area_clicked(Rectangle area)
{
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && ui_area_hovered(area);
}

bool ui_pressed_up(void)
{
    return IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
}

bool ui_pressed_down(void)
{
    return IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
}

bool ui_pressed_left(void)
{
    return IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A);
}

bool ui_pressed_right(void)
{
    return IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);
}

bool ui_pressed_decide(void)
{
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE);
}

bool ui_button_clicked(const Button *button)
{
    return button->enabled && ui_area_clicked(button->area);
}

float ui_pulse(void)
{
    return 0.5f + 0.5f * sinf((float)GetTime() * 6.0f);
}

void ui_draw_button(const Button *button)
{
    bool hovered = button->enabled && ui_area_hovered(button->area);

    DrawRectangleRec(button->area, hovered ? COLOR_BUTTON_HOVER : COLOR_BUTTON);
    DrawRectangleLinesEx(button->area, BORDER, COLOR_LINE);
    if (button->glowing) {
        DrawRectangleLinesEx(button->area, BORDER, Fade(COLOR_ACCENT, 0.3f + 0.7f * ui_pulse()));
    }
}

void ui_draw_text_button(const Button *button, const char *text, int size)
{
    ui_draw_button(button);
    text_draw_centered(text, button->area, size, Fade(COLOR_TEXT, button->enabled ? 1.0f : 0.35f));
}

void ui_draw_edge_glow(Color color, float strength)
{
    Color edge = Fade(color, 0.7f * strength);
    Color clear = Fade(color, 0.0f);
    Rectangle screen = {0.0f, 0.0f, CANVAS_WIDTH, CANVAS_HEIGHT};

    DrawRectangleGradientV(0, 0, CANVAS_WIDTH, GLOW_DEPTH, edge, clear);
    DrawRectangleGradientV(0, CANVAS_HEIGHT - GLOW_DEPTH, CANVAS_WIDTH, GLOW_DEPTH, clear, edge);
    DrawRectangleGradientH(0, 0, GLOW_DEPTH, CANVAS_HEIGHT, edge, clear);
    DrawRectangleGradientH(CANVAS_WIDTH - GLOW_DEPTH, 0, GLOW_DEPTH, CANVAS_HEIGHT, clear, edge);
    DrawRectangleLinesEx(screen, 6.0f, Fade(color, strength));
}
