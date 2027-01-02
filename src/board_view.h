#ifndef BOARD_VIEW_H
#define BOARD_VIEW_H

#include "game.h"
#include "raylib.h"

int board_cell_size(const Stage *stage, int width, int height, int max_size);
Rectangle board_cell_area(const Stage *stage, Rectangle board, Cell cell);

void board_draw_floor(const Game *game, Rectangle board);
void board_draw_trail(const Game *game, const Game *previous, Rectangle board, float progress);
void board_draw_arrows(const Game *game, Rectangle board, bool arrows_only);
void board_draw_characters(const Game *game, const Game *previous, Rectangle board, float progress);
void board_draw_preview(const Stage *stage, Rectangle area);

#endif
