#ifndef SAVE_FILE_H
#define SAVE_FILE_H

#include <stdbool.h>
#include <stdio.h>

#define SAVE_DIRECTORY "save"
#define SAVE_VERSION 1

FILE *save_file_begin(const char *path);
bool save_file_commit(FILE *file, const char *path);

#endif
