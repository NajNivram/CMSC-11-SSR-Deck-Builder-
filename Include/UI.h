#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "raylib.h"
#include "map.h"
#include "structs.h"

void DrawCenteredText(Rectangle, const char*, int, Color);
bool DrawClearButton(Rectangle, const char*, int, Color, Color);
bool DrawButton(Rectangle, const char*, int, Color, Color, Color, Color);
Rectangle MapTileIconSource(MapTileType tileType);
void DrawSoulPointCounter(Texture2D icon, int soulPoints, Rectangle areaBounds);
void DrawHealthBar(Rectangle bounds, const char *label, int currentHealth,
                   int maxHealth, int shield, Color fillColor, bool alignRight);
void DrawStatusIndicators(Texture2D baseTexture, Texture2D activeTexture,
                          Texture2D buffIcons, Texture2D debuffIcons,
                          Rectangle healthBarBounds, const Fighter *fighter,
                          bool alignRight);
void DrawStatusTooltips(Rectangle healthBarBounds, const Fighter *fighter,
                        bool alignRight);
const char *card_description(const Card *card);
const char *enemy_card_description(const Card *card);
void draw_rarity_stars(Font font, Rectangle bounds, int rarity);
void draw_wrapped_centered_text(Rectangle bounds, const char *text,
                                int fontSize, Color color);
void DrawMapTile(Texture2D tileSheet, Texture2D grayscaleTileSheet, Texture2D iconSheet,
                 Rectangle tileSource, Rectangle iconSource, Rectangle bounds,
                 bool completed, bool selectable, const char *label);

#endif