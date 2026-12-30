#include "text.h"

#include <stddef.h>
#include <string.h>

#define FONT_PATH "assets/fonts/dotgothic16.ttf"
#define FONT_SIZE 48
#define MAX_TEXT_BYTES 2048

static const char ASCII_TEXT[] =
    " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~";

static const char *TEXTS[TEXT_COUNT] = {
    [TEXT_TITLE] = "SPY ARROW",
    [TEXT_STAGE] = "STAGE",
    [TEXT_HINT] = "ヒント",
    [TEXT_MENU] = "メニュー",
    [TEXT_TURNS_LEFT] = "残り手数",
    [TEXT_TURNS_UNIT] = "手",
    [TEXT_FLIPS_LEFT] = "反転できる回数",
    [TEXT_FLIP] = "反転",
    [TEXT_UNDO] = "戻す",
    [TEXT_REDO] = "進む",
    [TEXT_RESET] = "最初から",
    [TEXT_NEXT_STAGE] = "次の問題へ",
    [TEXT_PREVIOUS_STAGE] = "前の問題へ",
    [TEXT_RESUME] = "ゲームに戻る",
    [TEXT_RESTART] = "最初からやり直す",
    [TEXT_QUIT] = "ゲームを終わる",
    [TEXT_KEYS_MOVE] = "矢印キー / WASD  移動",
    [TEXT_KEYS_FLIP] = "F / Space  反転",
    [TEXT_KEYS_UNDO] = "Z 戻す  X 進む",
    [TEXT_KEYS_RESET] = "R 最初から  H ヒント",
    [TEXT_KEYS_PEEK] = "Shift 矢印だけを表示",
};

static Font font;

void text_load(void)
{
    char all[MAX_TEXT_BYTES];
    size_t length = strlen(ASCII_TEXT);
    int codepoint_count = 0;

    memcpy(all, ASCII_TEXT, length + 1);
    for (int i = 0; i < TEXT_COUNT; i++) {
        size_t added = strlen(TEXTS[i]);
        if (length + added < sizeof(all)) {
            memcpy(all + length, TEXTS[i], added + 1);
            length += added;
        }
    }

    int *codepoints = LoadCodepoints(all, &codepoint_count);
    int unique_count = 0;
    for (int i = 0; i < codepoint_count; i++) {
        bool known = false;
        for (int j = 0; j < unique_count && !known; j++) {
            known = codepoints[j] == codepoints[i];
        }
        if (!known) {
            codepoints[unique_count++] = codepoints[i];
        }
    }
    font = LoadFontEx(FONT_PATH, FONT_SIZE, codepoints, unique_count);
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    UnloadCodepoints(codepoints);
}

void text_unload(void)
{
    UnloadFont(font);
}

const char *text_get(TextId id)
{
    return TEXTS[id];
}

void text_draw(const char *text, float x, float y, int size, Color color)
{
    float bold = (float)size / 24.0f;

    DrawTextEx(font, text, (Vector2){x, y}, (float)size, 0.0f, color);
    DrawTextEx(font, text, (Vector2){x + bold, y}, (float)size, 0.0f, color);
}

int text_width(const char *text, int size)
{
    return (int)MeasureTextEx(font, text, (float)size, 0.0f).x;
}

void text_draw_centered(const char *text, Rectangle area, int size, Color color)
{
    float x = area.x + (area.width - (float)text_width(text, size)) / 2.0f;
    float y = area.y + (area.height - (float)size) / 2.0f;

    text_draw(text, (float)(int)x, (float)(int)y, size, color);
}
