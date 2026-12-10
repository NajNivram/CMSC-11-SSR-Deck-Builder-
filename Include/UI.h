#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "raylib.h"
#include "map.h"
#include "structs.h"

void draw_centered_text(Rectangle, const char*, int, Color);
bool draw_clear_button(Rectangle, const char*, int, Color, Color);
bool draw_button(Rectangle, const char*, int, Color, Color, Color, Color);
Rectangle map_tile_icon_source(MapTileType tileType);
void draw_soul_point_counter(Texture2D icon, int soulPoints, Rectangle areaBounds);
void draw_health_bar(Rectangle bounds, const char *label, int currentHealth,
                   int maxHealth, int shield, Color fillColor, bool alignRight);
void draw_status_indicators(Texture2D baseTexture, Texture2D activeTexture,
                          Texture2D buffIcons, Texture2D debuffIcons,
                          Rectangle healthBarBounds, const Fighter *fighter,
                          bool alignRight);
void draw_status_tooltips(Rectangle healthBarBounds, const Fighter *fighter,
                        bool alignRight);
const char *card_description(const Card *card);
const char *enemy_card_description(const Card *card);
void draw_rarity_stars(Font font, Rectangle bounds, int rarity);
void draw_wrapped_centered_text(Rectangle bounds, const char *text,
                                int fontSize, Color color);
void draw_map_tile(Texture2D tileSheet, Texture2D grayscaleTileSheet, Texture2D iconSheet,
                 Rectangle tileSource, Rectangle iconSource, Rectangle bounds,
                 bool completed, bool selectable, const char *label);

#endif