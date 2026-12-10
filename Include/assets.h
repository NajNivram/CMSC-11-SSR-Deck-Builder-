#ifndef ASSETS_H
#define ASSETS_H

#include <stdbool.h>
#include "structs.h"

#define ENEMY_SPRITE_COUNT ENEMY_COUNT

typedef struct {
    Font rarityStarFont;
    Texture2D background;
    Texture2D logo;
    Texture2D spIcon;
    Texture2D healthStatusBase;
    Texture2D activeStatus;
    Texture2D buffIcons;
    Texture2D debuffIcons;
    Texture2D battleCardBackgrounds[CARD_RARITY_COUNT];
    Texture2D cardDescriptionBackgrounds[CARD_RARITY_COUNT];
    Texture2D deckBackground;
    Texture2D battleArrowIcon;
    Texture2D hero;
    Texture2D enemySprites[ENEMY_SPRITE_COUNT];
    Texture2D forestFloor;
    Texture2D forestBackground;
    Texture2D shopBackground;
    Texture2D shopkeeper;
    Texture2D mapTiles;
    Texture2D grayscaleMapTiles;
    Texture2D icons;
    Texture2D grayscaleIcons;
} GameAssets;

bool load_game_assets(GameAssets *assets);
void unload_game_assets(GameAssets *assets);

#endif
