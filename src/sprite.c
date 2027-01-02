#include "sprite.h"

static const char *SPRITE_PATHS[SPRITE_COUNT] = {
    [SPRITE_SPY] = "assets/images/spy.png",
    [SPRITE_DOOR] = "assets/images/door.png",
    [SPRITE_ROBOT_PLUS] = "assets/images/robot_plus.png",
    [SPRITE_ROBOT_ARROW] = "assets/images/robot_arrow.png",
    [SPRITE_ROBOT_DIAGONAL] = "assets/images/robot_diagonal.png",
    [SPRITE_ROBOT_LAMP] = "assets/images/robot_lamp.png",
    [SPRITE_ARROW] = "assets/images/arrow.png",
    [SPRITE_FLOOR] = "assets/images/floor.png",
    [SPRITE_FLOOR_WATCHED] = "assets/images/floor_watched.png",
    [SPRITE_LOCK_BODY] = "assets/images/lock_body.png",
    [SPRITE_LOCK_SHACKLE] = "assets/images/lock_shackle.png",
};

static Texture2D textures[SPRITE_COUNT];

void sprite_load(void)
{
    for (int i = 0; i < SPRITE_COUNT; i++) {
        textures[i] = LoadTexture(SPRITE_PATHS[i]);
        SetTextureFilter(textures[i], TEXTURE_FILTER_POINT);
    }
}

void sprite_unload(void)
{
    for (int i = 0; i < SPRITE_COUNT; i++) {
        UnloadTexture(textures[i]);
    }
}

void sprite_draw(SpriteId id, Rectangle area)
{
    sprite_draw_rotated(id, area, 0.0f, WHITE);
}

void sprite_draw_rotated(SpriteId id, Rectangle area, float degrees, Color tint)
{
    Texture2D texture = textures[id];
    Rectangle source = {0.0f, 0.0f, (float)texture.width, (float)texture.height};
    Vector2 origin = {area.width / 2.0f, area.height / 2.0f};
    Rectangle target = {area.x + origin.x, area.y + origin.y, area.width, area.height};

    DrawTexturePro(texture, source, target, origin, degrees, tint);
}
