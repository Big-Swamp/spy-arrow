#include "save_file.h"

#include <sys/stat.h>

#define PATH_SIZE 128

static void make_temporary_path(char *temporary, const char *path)
{
    snprintf(temporary, PATH_SIZE, "%s.tmp", path);
}

FILE *save_file_begin(const char *path)
{
    char temporary[PATH_SIZE];

    mkdir(SAVE_DIRECTORY, 0755);
    make_temporary_path(temporary, path);
    return fopen(temporary, "w");
}

bool save_file_commit(FILE *file, const char *path)
{
    char temporary[PATH_SIZE];
    bool written = !ferror(file);

    make_temporary_path(temporary, path);
    written = fclose(file) == 0 && written;
    return written && rename(temporary, path) == 0;
}
