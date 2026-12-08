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
                   int maxHealth, int shield, Color fillColor);
void DrawStatusIndicators(Rectangle healthBarBounds, const Fighter *fighter);
void DrawMapTile(Texture2D tileSheet, Texture2D grayscaleTileSheet, Texture2D iconSheet,
                 Rectangle tileSource, Rectangle iconSource, Rectangle bounds,
                 bool completed, bool selectable, const char *label);

#endif