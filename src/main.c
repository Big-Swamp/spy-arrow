#include <stdio.h>

#include "play_screen.h"
#include "raylib.h"
#include "sprite.h"
#include "stage_list.h"
#include "text.h"
#include "ui.h"

static StageList stages;
static Stage stage;

static bool open_stage(int index)
{
    if (!stage_list_load(&stages, index, &stage)) {
        fprintf(stderr, "問題ファイルを読み込めません: stages/%s.txt\n", stages.names[index]);
        return false;
    }
    play_screen_start(&stage, stages.names[index], index > 0, index + 1 < stages.count);
    return true;
}

static bool run(int index)
{
    bool ok = open_stage(index);
    bool running = ok;

    while (running && !WindowShouldClose()) {
        PlayResult result = play_screen_update();

        if (result == PLAY_QUIT) {
            running = false;
        } else if (result != PLAY_CONTINUE) {
            index += result == PLAY_NEXT_STAGE ? 1 : -1;
            ok = open_stage(index);
            running = ok;
        }
        if (running) {
            ui_begin_frame();
            play_screen_draw();
            ui_end_frame();
        }
    }
    return ok;
}

int main(int argc, char **argv)
{
    int first = 0;

    ChangeDirectory(GetDirectoryPath(argv[0]));
    stage_list_scan(&stages);
    if (argc > 1) {
        first = stage_list_find(&stages, argv[1]);
    }
    if (stages.count == 0 || first < 0) {
        fprintf(stderr, "問題が見つかりません\n");
        return 1;
    }

    ui_open(text_get(TEXT_TITLE));
    text_load();
    sprite_load();
    bool ok = run(first);
    sprite_unload();
    text_unload();
    ui_close();
    return ok ? 0 : 1;
}
