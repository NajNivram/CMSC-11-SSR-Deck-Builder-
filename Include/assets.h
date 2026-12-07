#ifndef ASSETS_H
#define ASSETS_H

#include <stdbool.h>
#include "raylib.h"

#define ENEMY_SPRITE_COUNT 5

typedef struct {
    Texture2D background;
    Texture2D logo;
    Texture2D spIcon;
    Texture2D battleCardBackground;
    Texture2D battleArrowIcon;
    Texture2D hero;
    Texture2D enemySprites[ENEMY_SPRITE_COUNT];
    Texture2D forestFloor;
    Texture2D forestBackground;
    Texture2D mapTiles;
    Texture2D grayscaleMapTiles;
    Texture2D icons;
    Texture2D grayscaleIcons;
} GameAssets;

bool LoadGameAssets(GameAssets *assets);
void UnloadGameAssets(GameAssets *assets);

#endif
