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
void generateAreaMap(MapStep map[], int floorSize, int areaNumber);

/* prompts the player to select and move to the next connected tile */
int selectNextTile(const MapStep map[], int currentPosition, int floorSize);
void completeCurrentTile(MapTileType tileType, MC *mc, const MapStep areaMap[],
                         int *mapProgression, int *mapLane);

bool mapStepHasBranches(int step);
const char *mapTileLabel(MapTileType tileType);
GameScreen mapTileScreen(MapTileType tileType);

/* transitions to the next area after defeating a boss */
void advanceToNextArea(int *currentArea, int *currentFloor, MapStep map[], int floorSize);

#endif