#ifndef SPRITE_H
#define SPRITE_H

#include "raylib.h"

typedef enum {
    SPRITE_SPY,
    SPRITE_DOOR,
    SPRITE_ROBOT_PLUS,
    SPRITE_ROBOT_ARROW,
    SPRITE_ROBOT_DIAGONAL,
    SPRITE_ROBOT_LAMP,
    SPRITE_ARROW,
    SPRITE_FLOOR,
    SPRITE_FLOOR_WATCHED,
    SPRITE_LOCK_BODY,
    SPRITE_LOCK_SHACKLE,
    SPRITE_COUNT
} SpriteId;

void sprite_load(void);
void sprite_unload(void);
void sprite_draw(SpriteId id, Rectangle area);
void sprite_draw_rotated(SpriteId id, Rectangle area, float degrees, Color tint);

#endif
