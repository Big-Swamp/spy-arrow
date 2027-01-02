#include "text.h"

#include <stddef.h>
#include <string.h>

#define FONT_PATH "assets/fonts/dotgothic16.ttf"
#define FONT_SIZE 48
#define LARGE_FONT_SIZE 96
#define MAX_TEXT_BYTES 4096

static const char ASCII_TEXT[] =
    " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~";

static const char *TEXTS[TEXT_COUNT][LANGUAGE_COUNT] = {
    [TEXT_TITLE] = {"SPY ARROW", "SPY ARROW"},
    [TEXT_START] = {"はじめる", "Start"},
    [TEXT_SETTINGS] = {"設定", "Settings"},
    [TEXT_QUIT] = {"終わる", "Quit"},
    [TEXT_STAGE] = {"STAGE", "STAGE"},
    [TEXT_STAGE_OPENED] = {"STAGE %d 開放!", "STAGE %d unlocked!"},
    [TEXT_CLEAR_ALL_TO_OPEN] = {"STAGE %d の問題をすべてクリアすると開放", "Clear every puzzle in STAGE %d to unlock"},
    [TEXT_CLEAR_SOME_TO_OPEN] = {"STAGE %d の問題を%dつクリアすると開放", "In STAGE %d, clear %d puzzles to unlock"},
    [TEXT_CLEARED] = {"CLEAR", "CLEAR"},
    [TEXT_HINT] = {"ヒント", "Hint"},
    [TEXT_MENU] = {"メニュー", "Menu"},
    [TEXT_TURNS_LEFT] = {"残り手数", "Moves left"},
    [TEXT_TURNS_LIMIT] = {" / %d手", " / %d"},
    [TEXT_FLIPS_LEFT] = {"反転できる回数", "Flips left"},
    [TEXT_FLIP] = {"反転", "Flip"},
    [TEXT_UNDO] = {"戻す", "Undo"},
    [TEXT_REDO] = {"進む", "Redo"},
    [TEXT_RESET] = {"最初から", "Reset"},
    [TEXT_NEXT_STAGE] = {"次の問題へ", "Next puzzle"},
    [TEXT_TO_SELECT] = {"ステージ選択へ", "Stage select"},
    [TEXT_RESUME] = {"ゲームに戻る", "Resume"},
    [TEXT_RESTART] = {"最初からやり直す", "Restart"},
    [TEXT_BGM] = {"BGMの音量", "Music volume"},
    [TEXT_SE] = {"効果音の音量", "Sound volume"},
    [TEXT_SCREEN] = {"画面", "Screen"},
    [TEXT_WINDOW] = {"ウィンドウ", "Window"},
    [TEXT_FULLSCREEN] = {"全画面", "Fullscreen"},
    [TEXT_LANGUAGE] = {"言語", "Language"},
    [TEXT_LANGUAGE_NAME] = {"日本語", "English"},
    [TEXT_KEYS] = {"キー配置", "Keys"},
    [TEXT_BACK] = {"戻る", "Back"},
    [TEXT_GUIDE_MENU] = {"↑↓ 選ぶ   Enter 決定", "↑↓ Choose   Enter OK"},
    [TEXT_GUIDE_PLAY_MENU] = {"↑↓ 選ぶ   Enter 決定   Esc ゲームに戻る", "↑↓ Choose   Enter OK   Esc Resume"},
    [TEXT_GUIDE_SETTINGS] = {"↑↓ 項目を選ぶ   ←→ 値を変える   Esc 戻る", "↑↓ Choose   ←→ Change   Esc Back"},
    [TEXT_GUIDE_SELECT] = {"↑↓←→ 選ぶ   Enter 遊ぶ   Esc タイトルへ", "↑↓←→ Choose   Enter Play   Esc Title"},
    [TEXT_KEYS_MOVE] = {"矢印キー / WASD  移動", "Arrows / WASD  Move"},
    [TEXT_KEYS_FLIP] = {"F / Space  反転", "F / Space  Flip"},
    [TEXT_KEYS_UNDO] = {"Z 戻す  X 進む", "Z Undo  X Redo"},
    [TEXT_KEYS_RESET] = {"R 最初から  H ヒント", "R Reset  H Hint"},
    [TEXT_KEYS_PEEK] = {"Shift 矢印だけを表示", "Shift Arrows only"},
};

static Font font;
static Font large_font;
static Language language;

static int append_text(char *all, int length, const char *text)
{
    int added = (int)strlen(text);

    if (length + added >= MAX_TEXT_BYTES) {
        return length;
    }
    memcpy(all + length, text, (size_t)added + 1);
    return length + added;
}

static int remove_duplicates(int *codepoints, int count)
{
    int unique_count = 0;

    for (int i = 0; i < count; i++) {
        bool known = false;
        for (int j = 0; j < unique_count && !known; j++) {
            known = codepoints[j] == codepoints[i];
        }
        if (!known) {
            codepoints[unique_count++] = codepoints[i];
        }
    }
    return unique_count;
}

void text_load(void)
{
    char all[MAX_TEXT_BYTES];
    int length = append_text(all, 0, ASCII_TEXT);
    int count = 0;

    for (int i = 0; i < TEXT_COUNT; i++) {
        for (int j = 0; j < LANGUAGE_COUNT; j++) {
            length = append_text(all, length, TEXTS[i][j]);
        }
    }

    int *codepoints = LoadCodepoints(all, &count);
    count = remove_duplicates(codepoints, count);
    font = LoadFontEx(FONT_PATH, FONT_SIZE, codepoints, count);
    large_font = LoadFontEx(FONT_PATH, LARGE_FONT_SIZE, NULL, 0);
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(large_font.texture, TEXTURE_FILTER_BILINEAR);
    UnloadCodepoints(codepoints);
}

void text_unload(void)
{
    UnloadFont(font);
    UnloadFont(large_font);
}

void text_set_language(Language new_language)
{
    language = new_language;
}

const char *text_get(TextId id)
{
    return TEXTS[id][language];
}

static Font font_for_size(int size)
{
    return size > FONT_SIZE ? large_font : font;
}

void text_draw(const char *text, float x, float y, int size, Color color)
{
    Font used = font_for_size(size);
    float bold = (float)size / 24.0f;

    DrawTextEx(used, text, (Vector2){x, y}, (float)size, 0.0f, color);
    DrawTextEx(used, text, (Vector2){x + bold, y}, (float)size, 0.0f, color);
}

void text_draw_rotated(const char *text, Vector2 center, int size, float degrees, Color color)
{
    Vector2 origin = {(float)text_width(text, size) / 2.0f, (float)size / 2.0f};

    DrawTextPro(font_for_size(size), text, center, origin, degrees, (float)size, 0.0f, color);
    DrawTextPro(font_for_size(size), text, (Vector2){center.x + 1.0f, center.y}, origin, degrees,
        (float)size, 0.0f, color);
}

int text_width(const char *text, int size)
{
    return (int)MeasureTextEx(font_for_size(size), text, (float)size, 0.0f).x;
}

void text_draw_centered(const char *text, Rectangle area, int size, Color color)
{
    float x = area.x + (area.width - (float)text_width(text, size)) / 2.0f;
    float y = area.y + (area.height - (float)size) / 2.0f;

    text_draw(text, (float)(int)x, (float)(int)y, size, color);
}
