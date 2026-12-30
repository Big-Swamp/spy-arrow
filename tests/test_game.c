#include "../src/game.h"

#include <stdio.h>
#include <stdlib.h>

static int failure_count = 0;

#define CHECK(condition) check((condition), #condition, __LINE__)

static void check(bool ok, const char *text, int line)
{
    if (!ok) {
        printf("NG line %d: %s\n", line, text);
        failure_count++;
    }
}

static bool load_text(Stage *stage, const char *text)
{
    const char *path = "build/test_stage.txt";
    FILE *file = fopen(path, "w");

    if (file == NULL) {
        return false;
    }
    fputs(text, file);
    fclose(file);
    return stage_load(stage, path);
}

static int count_solutions(Game *game)
{
    int count = 0;
    int distance = abs(game->spy.row - game->stage->door.row) + abs(game->spy.col - game->stage->door.col);

    if (game->status == GAME_CLEARED) {
        return 1;
    }
    if (game->status != GAME_PLAYING || distance > game->stage->turns - game->turn) {
        return 0;
    }
    for (int action = ACTION_UP; action <= ACTION_FLIP; action++) {
        Game next = *game;
        if (game_act(&next, (Action)action)) {
            count += count_solutions(&next);
        }
    }
    return count;
}

static void test_stage_file(const char *path)
{
    Stage stage;
    Game game;

    if (!stage_load(&stage, path)) {
        printf("NG %s: load\n", path);
        failure_count++;
        return;
    }
    game_start(&game, &stage);
    int solutions = count_solutions(&game);
    for (int i = 0; i < stage.answer_length; i++) {
        CHECK(game_next_answer(&game) == stage.answer[i]);
        CHECK(game_act(&game, stage.answer[i]));
    }
    CHECK(game.status == GAME_CLEARED);
    CHECK(game.turn == stage.turns);
    CHECK(game.flips_used == stage.flips);
    CHECK(solutions == 1);
    printf("%s: turns %d, flips %d, solutions %d\n", path, stage.turns, stage.flips, solutions);
}

static const char *SMALL_STAGE =
    "# memo\n"
    "turns 4\n"
    "flips 1\n"
    "board\n"
    "RDL\n"
    "RRL\n"
    "URU\n"
    "spy 0 0\n"
    "door 2 2\n"
    "answer RRDD\n";

static void test_undo_and_redo(void)
{
    Stage stage;
    Game game;

    CHECK(load_text(&stage, SMALL_STAGE));
    game_start(&game, &stage);
    CHECK(!game_can_undo(&game));
    CHECK(!game_act(&game, ACTION_UP));
    CHECK(game_act(&game, ACTION_RIGHT));
    CHECK(game_act(&game, ACTION_DOWN));
    CHECK(!game_is_on_answer(&game));
    game_undo(&game);
    CHECK(game.turn == 1 && game_is_on_answer(&game));
    game_redo(&game);
    CHECK(game.spy.row == 1 && game.spy.col == 1);
    game_reset(&game);
    CHECK(game.turn == 0 && game_can_redo(&game));
    CHECK(game_act(&game, ACTION_RIGHT) && game_can_redo(&game));
    CHECK(game_act(&game, ACTION_RIGHT) && !game_can_redo(&game));
}

static void test_flip(void)
{
    Stage stage;
    Game game;

    CHECK(load_text(&stage, SMALL_STAGE));
    game_start(&game, &stage);
    CHECK(!game_can_act(&game, ACTION_FLIP));
    game_act(&game, ACTION_DOWN);
    CHECK(!game_can_act(&game, ACTION_FLIP));
    game_act(&game, ACTION_RIGHT);
    CHECK(game_act(&game, ACTION_FLIP));
    CHECK(game.board[1][1] == DIR_LEFT);
    CHECK(game.turn == 2);
    CHECK(!game_can_act(&game, ACTION_FLIP));
}

static void test_out_of_turns(void)
{
    Stage stage;
    Game game;

    CHECK(load_text(&stage, SMALL_STAGE));
    game_start(&game, &stage);
    for (int i = 0; i < 4; i++) {
        game_act(&game, i % 2 == 0 ? ACTION_RIGHT : ACTION_LEFT);
    }
    CHECK(game.status == GAME_OUT_OF_TURNS);
    CHECK(!game_act(&game, ACTION_RIGHT));
}

static void test_robot_views(void)
{
    Stage stage;
    Game game;

    CHECK(load_text(&stage,
        "turns 5\nflips 0\nboard\nRRRD\nURRD\nURUD\nULLL\n"
        "spy 3 0\ndoor 0 0\nrobot lamp 1 1 R\nanswer U\n"));
    game_start(&game, &stage);
    CHECK(game.watched[1][1] && game.watched[1][2] && game.watched[1][3]);
    CHECK(!game.watched[1][0] && !game.watched[2][1]);
    game_act(&game, ACTION_UP);
    CHECK(game.watched[2][1] && game.watched[3][1] && !game.watched[1][2]);

    CHECK(load_text(&stage,
        "turns 5\nflips 0\nboard\nRRRD\nURRD\nURUD\nULLL\n"
        "spy 3 3\ndoor 0 0\nrobot diagonal 1 1\nanswer U\n"));
    game_start(&game, &stage);
    CHECK(game.watched[0][0] && game.watched[0][2] && game.watched[2][0] && game.watched[2][2]);
    CHECK(!game.watched[0][1] && !game.watched[1][0]);
    game_act(&game, ACTION_LEFT);
    CHECK(game.robots[0].cell.row == 1 && game.robots[0].cell.col == 2);
    CHECK(game.status == GAME_PLAYING);
    game_undo(&game);
    game_act(&game, ACTION_UP);
    CHECK(game.status == GAME_CAUGHT);
}

static void test_broken_files(void)
{
    Stage stage;

    CHECK(!stage_load(&stage, "build/no_such_file.txt"));
    CHECK(!load_text(&stage, ""));
    CHECK(!load_text(&stage, "turns 3\nflips 0\nboard\nRL\nspy 0 0\ndoor 0 5\n"));
    CHECK(!load_text(&stage, "turns 3\nflips 0\nboard\nRR\nspy 0 0\ndoor 0 1\n"));
    CHECK(!load_text(&stage, "turns 3\nflips 0\nboard\nRL\nR\nspy 0 0\ndoor 0 1\n"));
    CHECK(!load_text(&stage, "turns 3\nflips 0\nboard\nRL\nspy 0 0\ndoor 0 1\nrobot cat 0 0\n"));
    CHECK(!load_text(&stage, "turns 3\nflips 0\nboard\nRL\nspy 0 0\ndoor 0 1\nrobot lamp 0 0\n"));
    CHECK(load_text(&stage, "turns 3\r\nflips 0\r\nboard\r\nRL\r\nspy 0 0\r\ndoor 0 1\r\n"));
}

int main(int argc, char **argv)
{
    test_undo_and_redo();
    test_flip();
    test_out_of_turns();
    test_robot_views();
    test_broken_files();
    for (int i = 1; i < argc; i++) {
        test_stage_file(argv[i]);
    }
    if (failure_count > 0) {
        printf("%d checks failed\n", failure_count);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
