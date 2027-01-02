#include "../src/progress.h"
#include "../src/settings.h"

#include <string.h>

#define TEST_PATH "build/test_save.txt"

static int failure_count = 0;

#define CHECK(condition) check((condition), #condition, __LINE__)

static void check(bool ok, const char *text, int line)
{
    if (!ok) {
        printf("NG line %d: %s\n", line, text);
        failure_count++;
    }
}

static void write_text(const char *text)
{
    FILE *file = fopen(TEST_PATH, "w");

    if (file != NULL) {
        fputs(text, file);
        fclose(file);
    }
}

static StageList make_list(int groups, int size)
{
    StageList list = {0};

    list.group_count = groups;
    for (int group = 1; group <= groups; group++) {
        for (int number = 1; number <= size; number++) {
            StageEntry *entry = &list.entries[list.count++];
            entry->group = group;
            entry->number = number;
            snprintf(entry->name, sizeof(entry->name), "%d-%d", group, number);
        }
    }
    return list;
}

static void test_progress_file(void)
{
    Progress progress;
    Progress loaded;

    remove(TEST_PATH);
    progress_load(&progress, TEST_PATH);
    CHECK(progress.cleared_count == 0 && progress.last[0] == '\0');
    progress_mark_cleared(&progress, "1-1");
    progress_mark_cleared(&progress, "1-1");
    progress_mark_cleared(&progress, "2-3");
    progress_set_last(&progress, "2-4");
    CHECK(progress_save(&progress, TEST_PATH));
    progress_load(&loaded, TEST_PATH);
    CHECK(loaded.cleared_count == 2);
    CHECK(progress_is_cleared(&loaded, "1-1") && progress_is_cleared(&loaded, "2-3"));
    CHECK(strcmp(loaded.last, "2-4") == 0);
    write_text("version 1\nclear 1-1 xyz\n");
    progress_load(&loaded, TEST_PATH);
    CHECK(loaded.cleared_count == 0);
    write_text("version 9\nclear 1-1\n");
    progress_load(&loaded, TEST_PATH);
    CHECK(loaded.cleared_count == 0);
}

static void test_open_groups(void)
{
    StageList list = make_list(3, 6);
    Progress progress = {0};

    CHECK(progress_group_is_open(&progress, &list, 1));
    for (int number = 1; number <= 6; number++) {
        CHECK(!progress_group_is_open(&progress, &list, 2));
        progress_mark_cleared(&progress, list.entries[stage_list_index(&list, 1, number)].name);
    }
    CHECK(progress_group_is_open(&progress, &list, 2));
    progress_mark_cleared(&progress, "2-1");
    progress_mark_cleared(&progress, "2-5");
    CHECK(!progress_group_is_open(&progress, &list, 3));
    progress_mark_cleared(&progress, "2-6");
    CHECK(progress_group_is_open(&progress, &list, 3));
}

static void test_settings_file(void)
{
    Settings settings;
    Settings loaded;

    remove(TEST_PATH);
    settings_load(&settings, TEST_PATH);
    CHECK(settings.bgm_volume == 7 && settings.se_volume == 7);
    CHECK(!settings.fullscreen && settings.language == LANGUAGE_JAPANESE);
    settings = (Settings){0, 10, true, LANGUAGE_ENGLISH};
    CHECK(settings_save(&settings, TEST_PATH));
    settings_load(&loaded, TEST_PATH);
    CHECK(loaded.bgm_volume == 0 && loaded.se_volume == 10);
    CHECK(loaded.fullscreen && loaded.language == LANGUAGE_ENGLISH);
    write_text("version 1\nbgm 99\n");
    settings_load(&loaded, TEST_PATH);
    CHECK(loaded.bgm_volume == 7);
}

int main(void)
{
    test_progress_file();
    test_open_groups();
    test_settings_file();
    if (failure_count > 0) {
        printf("%d checks failed\n", failure_count);
        return 1;
    }
    printf("save tests passed\n");
    return 0;
}
