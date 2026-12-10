#include "../Include/assets.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool load_texture(Texture2D *texture, const char *path)
{
    *texture = LoadTexture(path);
    if (!IsTextureValid(*texture)) {
        TraceLog(LOG_ERROR, "Failed to load texture: %s", path);
        return false;
    }

    return true;
}

static bool load_color_and_grayscale(const char *path, Texture2D *colorTexture,
                                     Texture2D *grayscaleTexture)
{
    Image image = LoadImage(path);
    if (!IsImageValid(image)) {
        TraceLog(LOG_ERROR, "Failed to load image: %s", path);
        return false;
    }

    *colorTexture = LoadTextureFromImage(image);
    ImageColorGrayscale(&image);
    *grayscaleTexture = LoadTextureFromImage(image);
    UnloadImage(image);

    if (!IsTextureValid(*colorTexture) || !IsTextureValid(*grayscaleTexture)) {
        TraceLog(LOG_ERROR, "Failed to create color and grayscale textures: %s", path);
        return false;
    }

    return true;
}

static void unload_texture(Texture2D *texture)
{
    if (IsTextureValid(*texture)) {
        UnloadTexture(*texture);
    }
    *texture = (Texture2D){0};
}

bool load_game_assets(GameAssets *assets)
{
    memset(assets, 0, sizeof(*assets));

    const char *enemySpritePaths[ENEMY_SPRITE_COUNT] = {
        "Assets/Sprites/spritesheets/scuttlebug.png",
        "Assets/Sprites/spritesheets/spirr.png",
        "Assets/Sprites/spritesheets/manti.png",
        "Assets/Sprites/spritesheets/gein_mb.png",
        "Assets/Sprites/spritesheets/danger.png",
        "Assets/Sprites/spritesheets/bubonicplant_b.png"
    };

    bool loaded = load_texture(&assets->background,
                               "Assets/Sprites/ui elements/StartScreen.png") &&
                  load_texture(&assets->logo,
                               "Assets/Sprites/ui elements/StartScreenLogo.png") &&
                  load_texture(&assets->spIcon,
                               "Assets/Sprites/ui elements/SPicon.png") &&
                  load_texture(&assets->healthStatusBase,
                               "Assets/Sprites/ui elements/base.png") &&
                  load_texture(&assets->activeStatus,
                               "Assets/Sprites/ui elements/active_status.png") &&
                  load_texture(&assets->buffIcons,
                               "Assets/Sprites/ui elements/buffs.png") &&
                  load_texture(&assets->debuffIcons,
                               "Assets/Sprites/ui elements/debuffs.png");

    if (loaded) {
        const char *windowsDirectory = getenv("WINDIR");
        if (windowsDirectory == NULL) windowsDirectory = "C:\\Windows";
        char fontPath[260];
        snprintf(fontPath, sizeof(fontPath), "%s\\Fonts\\seguisym.ttf",
                 windowsDirectory);
        const int starCodepoint = 0x2605;
        assets->rarityStarFont =
            LoadFontEx(fontPath, 24, &starCodepoint, 1);
        if (!IsFontValid(assets->rarityStarFont)) {
            TraceLog(LOG_ERROR, "Failed to load star text font: %s", fontPath);
            loaded = false;
        }
    }

    for (int rarity = 1; loaded && rarity <= CARD_RARITY_COUNT; rarity++) {
        char backgroundPath[128];
        char descriptionPath[128];
        snprintf(backgroundPath, sizeof(backgroundPath),
                 "Assets/Sprites/ui elements/CardBG%d.png", rarity);
        snprintf(descriptionPath, sizeof(descriptionPath),
                 "Assets/Sprites/ui elements/CardDS%d.png", rarity);
        loaded = load_texture(&assets->battleCardBackgrounds[rarity - 1],
                             backgroundPath) &&
                 load_texture(&assets->cardDescriptionBackgrounds[rarity - 1],
                             descriptionPath);
    }

    loaded = loaded &&
                  load_texture(&assets->deckBackground,
                               "Assets/Sprites/ui elements/DeckBG.png") &&
                  load_texture(&assets->battleArrowIcon,
                               "Assets/Sprites/ui elements/Arrowicon.png") &&
                  load_texture(&assets->hero,
                               "Assets/Sprites/spritesheets/kurokami.png") &&
                  load_texture(&assets->forestFloor,
                               "Assets/Sprites/bg elements/bg_forest1_floor.png") &&
                  load_texture(&assets->forestBackground,
                               "Assets/Sprites/bg elements/bg_forest1.png") &&
                  load_texture(&assets->shopBackground,
                               "Assets/Sprites/bg elements/bg_forest_shop.png") &&
                  load_texture(&assets->shopkeeper,
                               "Assets/Sprites/spritesheets/dao_chi.png") &&
                  load_color_and_grayscale("Assets/Sprites/ui elements/tiles.png",
                                           &assets->mapTiles,
                                           &assets->grayscaleMapTiles) &&
                  load_color_and_grayscale("Assets/Sprites/ui elements/icons.png",
                                           &assets->icons,
                                           &assets->grayscaleIcons);

    for (int i = 0; loaded && i < ENEMY_SPRITE_COUNT; i++) {
        loaded = load_texture(&assets->enemySprites[i], enemySpritePaths[i]);
    }

    if (!loaded) {
        unload_game_assets(assets);
    }

    return loaded;
}

void unload_game_assets(GameAssets *assets)
{
    if (IsFontValid(assets->rarityStarFont)) {
        UnloadFont(assets->rarityStarFont);
    }
    assets->rarityStarFont = (Font){0};
    unload_texture(&assets->background);
    unload_texture(&assets->logo);
    unload_texture(&assets->spIcon);
    unload_texture(&assets->healthStatusBase);
    unload_texture(&assets->activeStatus);
    unload_texture(&assets->buffIcons);
    unload_texture(&assets->debuffIcons);
    for (int rarity = 0; rarity < CARD_RARITY_COUNT; rarity++) {
        unload_texture(&assets->battleCardBackgrounds[rarity]);
        unload_texture(&assets->cardDescriptionBackgrounds[rarity]);
    }
    unload_texture(&assets->deckBackground);
    unload_texture(&assets->battleArrowIcon);
    unload_texture(&assets->hero);
    for (int i = 0; i < ENEMY_SPRITE_COUNT; i++) {
        unload_texture(&assets->enemySprites[i]);
    }
    unload_texture(&assets->forestFloor);
    unload_texture(&assets->forestBackground);
    unload_texture(&assets->shopBackground);
    unload_texture(&assets->shopkeeper);
    unload_texture(&assets->mapTiles);
    unload_texture(&assets->grayscaleMapTiles);
    unload_texture(&assets->icons);
    unload_texture(&assets->grayscaleIcons);
}
