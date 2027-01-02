#ifndef UI_H
#define UI_H

#include <stdbool.h>

#include "raylib.h"

#define CANVAS_WIDTH 1280
#define CANVAS_HEIGHT 720

#define COLOR_BACKGROUND CLITERAL(Color){20, 21, 40, 255}
#define COLOR_PANEL CLITERAL(Color){35, 33, 60, 255}
#define COLOR_LINE CLITERAL(Color){61, 58, 110, 255}
#define COLOR_BUTTON CLITERAL(Color){50, 48, 86, 255}
#define COLOR_BUTTON_HOVER CLITERAL(Color){70, 67, 118, 255}
#define COLOR_TEXT CLITERAL(Color){240, 240, 250, 255}
#define COLOR_TEXT_SUB CLITERAL(Color){154, 150, 208, 255}
#define COLOR_ACCENT CLITERAL(Color){255, 210, 63, 255}
#define COLOR_ARROW CLITERAL(Color){143, 178, 176, 255}
#define COLOR_TRAIL CLITERAL(Color){86, 180, 220, 255}
#define COLOR_ALERT CLITERAL(Color){255, 48, 48, 255}
#define COLOR_CLEAR CLITERAL(Color){42, 220, 120, 255}

typedef struct {
    Rectangle area;
    bool enabled;
    bool glowing;
} Button;

void ui_open(const char *title);
void ui_close(void);
void ui_begin_frame(void);
void ui_end_frame(void);

void ui_set_fullscreen(bool fullscreen);

Vector2 ui_mouse(void);
bool ui_mouse_moved(void);
bool ui_area_hovered(Rectangle area);
bool ui_area_clicked(Rectangle area);
bool ui_pressed_up(void);
bool ui_pressed_down(void);
bool ui_pressed_left(void);
bool ui_pressed_right(void);
bool ui_pressed_decide(void);

bool ui_button_clicked(const Button *button);
void ui_draw_button(const Button *button);
void ui_draw_text_button(const Button *button, const char *text, int size);
void ui_draw_edge_glow(Color color, float strength);
float ui_pulse(void);

#endif
