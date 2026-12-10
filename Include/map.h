#ifndef MAP_H
#define MAP_H

#include "structs.h"

#define MAP_STEP_COUNT 15

typedef enum {
    MAP_TILE_START,
    MAP_TILE_COMBAT,
    MAP_TILE_ELITE,
    MAP_TILE_SHOP,
    MAP_TILE_CAMP,
    MAP_TILE_EVENT,
    MAP_TILE_MINIBOSS,
    MAP_TILE_BOSS
} MapTileType;

typedef struct {
    MapTileType top;
    MapTileType bottom;
} MapStep;

/* handles generating or presetting the mystery tiles for the current area */
void generate_area_map(MapStep map[], int floorSize, int areaNumber);

/* prompts the player to select and move to the next connected tile */
int select_next_tile(const MapStep map[], int currentPosition, int floorSize);
void complete_current_tile(MapTileType tileType, MC *mc, const MapStep areaMap[],
                         int *mapProgression, int *mapLane);

bool map_step_has_branches(int step);
const char *map_tile_label(MapTileType tileType);
GameScreen map_tile_screen(MapTileType tileType);

/* transitions to the next area after defeating a boss */
void advance_to_next_area(int *currentArea, int *currentFloor, MapStep map[], int floorSize);

#endif