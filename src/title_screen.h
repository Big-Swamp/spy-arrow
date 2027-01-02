#ifndef TITLE_SCREEN_H
#define TITLE_SCREEN_H

typedef enum {
    TITLE_CONTINUE,
    TITLE_START,
    TITLE_SETTINGS,
    TITLE_QUIT
} TitleResult;

TitleResult title_screen_update(void);
void title_screen_draw(void);

#endif
