#include "../Include/assets.h"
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

bool LoadGameAssets(GameAssets *assets)
{
    memset(assets, 0, sizeof(*assets));

    const char *enemySpritePaths[ENEMY_SPRITE_COUNT] = {
        "Assets/Sprites/spritesheets/scuttlebug.png",
        "Assets/Sprites/spritesheets/spirr.png",
        "Assets/Sprites/spritesheets/manti.png",
        "Assets/Sprites/spritesheets/gein_mb.png",
        "Assets/Sprites/spritesheets/danger.png"
    };

    bool loaded = load_texture(&assets->background,
                               "Assets/Sprites/ui elements/StartScreen.png") &&
                  load_texture(&assets->logo,
                               "Assets/Sprites/ui elements/StartScreenLogo.png") &&
                  load_texture(&assets->spIcon,
                               "Assets/Sprites/ui elements/SPicon.png") &&
                  load_texture(&assets->battleCardBackground,
                               "Assets/Sprites/ui elements/CardBG1.png") &&
                  load_texture(&assets->battleArrowIcon,
                               "Assets/Sprites/ui elements/Arrowicon.png") &&
                  load_texture(&assets->hero,
                               "Assets/Sprites/spritesheets/kurokami.png") &&
                  load_texture(&assets->forestFloor,
                               "Assets/Sprites/bg elements/bg_forest1_floor.png") &&
                  load_texture(&assets->forestBackground,
                               "Assets/Sprites/bg elements/bg_forest1.png") &&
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
        UnloadGameAssets(assets);
    }

    return loaded;
}

void UnloadGameAssets(GameAssets *assets)
{
    unload_texture(&assets->background);
    unload_texture(&assets->logo);
    unload_texture(&assets->spIcon);
    unload_texture(&assets->battleCardBackground);
    unload_texture(&assets->battleArrowIcon);
    unload_texture(&assets->hero);
    for (int i = 0; i < ENEMY_SPRITE_COUNT; i++) {
        unload_texture(&assets->enemySprites[i]);
    }
    unload_texture(&assets->forestFloor);
    unload_texture(&assets->forestBackground);
    unload_texture(&assets->mapTiles);
    unload_texture(&assets->grayscaleMapTiles);
    unload_texture(&assets->icons);
    unload_texture(&assets->grayscaleIcons);
}
