#include <stdio.h>

#include "play_screen.h"
#include "progress.h"
#include "raylib.h"
#include "select_screen.h"
#include "settings.h"
#include "settings_screen.h"
#include "sprite.h"
#include "stage_list.h"
#include "text.h"
#include "title_screen.h"
#include "ui.h"

typedef enum {
    SCREEN_TITLE,
    SCREEN_SELECT,
    SCREEN_PLAY,
    SCREEN_SETTINGS,
    SCREEN_QUIT
} Screen;

static StageList stages;
static Progress progress;
static Settings settings;
static Stage stage;
static Screen screen = SCREEN_TITLE;
static Screen settings_return;
static int current_stage;
static int opened_group;

static void open_select(void)
{
    select_screen_start(&stages, &progress, opened_group);
    opened_group = 0;
    screen = SCREEN_SELECT;
}

static void open_settings(void)
{
    settings_return = screen;
    settings_screen_start();
    screen = SCREEN_SETTINGS;
}

static void open_stage(int index)
{
    const char *name = stages.entries[index].name;

    if (!stage_list_load(&stages, index, &stage)) {
        fprintf(stderr, "問題ファイルを読み込めません: stages/%s.txt\n", name);
        return;
    }
    current_stage = index;
    progress_set_last(&progress, name);
    progress_save(&progress, PROGRESS_PATH);
    play_screen_start(&stage, name);
    screen = SCREEN_PLAY;
}

static int next_in_group(void)
{
    const StageEntry *entry = &stages.entries[current_stage];
    return stage_list_index(&stages, entry->group, entry->number + 1);
}

static void record_clear(void)
{
    const StageEntry *entry = &stages.entries[current_stage];
    int next_group = entry->group + 1;
    bool has_next_group = next_group <= stages.group_count;
    bool was_open = has_next_group && progress_group_is_open(&progress, &stages, next_group);

    progress_mark_cleared(&progress, entry->name);
    progress_save(&progress, PROGRESS_PATH);
    if (has_next_group && !was_open && progress_group_is_open(&progress, &stages, next_group)) {
        opened_group = next_group;
    }
    play_screen_set_next(opened_group == 0 && next_in_group() >= 0);
}

static void update_title(void)
{
    switch (title_screen_update()) {
    case TITLE_START:
        open_select();
        break;
    case TITLE_SETTINGS:
        open_settings();
        break;
    case TITLE_QUIT:
        screen = SCREEN_QUIT;
        break;
    default:
        break;
    }
}

static void update_select(void)
{
    int chosen = 0;

    switch (select_screen_update(&chosen)) {
    case SELECT_PLAY:
        open_stage(chosen);
        break;
    case SELECT_BACK:
        screen = SCREEN_TITLE;
        break;
    default:
        break;
    }
}

static void update_play(void)
{
    switch (play_screen_update()) {
    case PLAY_CLEARED:
        record_clear();
        break;
    case PLAY_NEXT:
        open_stage(next_in_group());
        break;
    case PLAY_SELECT:
        open_select();
        break;
    case PLAY_SETTINGS:
        open_settings();
        break;
    default:
        break;
    }
}

static void update_settings(void)
{
    bool back = settings_screen_update(&settings);

    text_set_language(settings.language);
    ui_set_fullscreen(settings.fullscreen);
    if (back) {
        settings_save(&settings, SETTINGS_PATH);
        screen = settings_return;
    }
}

static void update(void)
{
    switch (screen) {
    case SCREEN_TITLE:
        update_title();
        break;
    case SCREEN_SELECT:
        update_select();
        break;
    case SCREEN_PLAY:
        update_play();
        break;
    case SCREEN_SETTINGS:
        update_settings();
        break;
    default:
        break;
    }
}

static void draw(void)
{
    switch (screen) {
    case SCREEN_TITLE:
        title_screen_draw();
        break;
    case SCREEN_SELECT:
        select_screen_draw();
        break;
    case SCREEN_PLAY:
        play_screen_draw();
        break;
    case SCREEN_SETTINGS:
        settings_screen_draw(&settings);
        break;
    default:
        break;
    }
}

int main(int argc, char **argv)
{
    int first = -1;

    ChangeDirectory(GetDirectoryPath(argv[0]));
    stage_list_scan(&stages);
    if (argc > 1) {
        first = stage_list_find(&stages, argv[1]);
    }
    if (stages.count == 0 || (argc > 1 && first < 0)) {
        fprintf(stderr, "問題が見つかりません\n");
        return 1;
    }
    progress_load(&progress, PROGRESS_PATH);
    settings_load(&settings, SETTINGS_PATH);

    ui_open(text_get(TEXT_TITLE));
    ui_set_fullscreen(settings.fullscreen);
    text_load();
    text_set_language(settings.language);
    sprite_load();
    if (first >= 0) {
        open_stage(first);
    }
    while (screen != SCREEN_QUIT && !WindowShouldClose()) {
        update();
        ui_begin_frame();
        draw();
        ui_end_frame();
    }
    sprite_unload();
    text_unload();
    ui_close();
    return 0;
}
