#include "../Include/structs.h"
#include "map.h"
#include <stdlib.h>

// starting here this handles map generation and navigation(like player movement and many more)

static MapTileType generateRandomTile(bool beforeMiniboss) {
    const int roll = rand() % 100;
    if (beforeMiniboss) {
        if (roll < 70) return MAP_TILE_COMBAT;
        if (roll < 80) return MAP_TILE_SHOP;
    } else {
        if (roll < 60) return MAP_TILE_COMBAT;
        if (roll < 80) return MAP_TILE_SHOP;
    }
    return MAP_TILE_EVENT;
}

bool mapStepHasBranches(int step) {
    return (step >= 1 && step <= 5) || (step >= 8 && step <= 12);
}

void generateAreaMap(MapStep map[], int floorSize, int areaNumber) {
    (void)areaNumber;

    for (int step = 0; step < floorSize; step++) {
        if (step == 0) {
            map[step].top = MAP_TILE_START;
            map[step].bottom = MAP_TILE_START;
        } else if (step == 6 || step == 13) {
            map[step].top = MAP_TILE_CAMP;
            map[step].bottom = MAP_TILE_CAMP;
        } else if (step == 7) {
            map[step].top = MAP_TILE_MINIBOSS;
            map[step].bottom = MAP_TILE_MINIBOSS;
        } else if (step == 14) {
            map[step].top = MAP_TILE_BOSS;
            map[step].bottom = MAP_TILE_BOSS;
        } else {
            map[step].top = generateRandomTile(step < 7);
            map[step].bottom = generateRandomTile(step < 7);
        }
    }
}

// handles the players movement through the map,
// returning the next tile index based on the current
// position and ensuring it doesn't exceed the bounds of the map array
int selectNextTile(const MapStep map[], int currentPosition, int floorSize) {
    if (map == NULL || currentPosition < 0 || currentPosition >= floorSize) {
        return -1;
    }

    return currentPosition + 1;
}

void completeCurrentTile(MapTileType tileType, MC *mc, const MapStep areaMap[],
                         int *mapProgression, int *mapLane) {
    switch (tileType) {
        case MAP_TILE_COMBAT:
        case MAP_TILE_ELITE:
            mc->sp += 100;
            break;
        case MAP_TILE_MINIBOSS:
            mc->sp += 300;
            break;
        case MAP_TILE_BOSS:
            mc->sp += 500;
            break;
        default:
            break;
    }

    const int previousProgression = *mapProgression;
    const int nextProgression = selectNextTile(areaMap, *mapProgression, MAP_STEP_COUNT);
    if (nextProgression >= 0) {
        *mapProgression = nextProgression;
    }

    if (!mapStepHasBranches(previousProgression) ||
        !mapStepHasBranches(*mapProgression)) {
        *mapLane = -1;
    }
}

const char *mapTileLabel(MapTileType tileType) {
    switch (tileType) {
        case MAP_TILE_START: return "START";
        case MAP_TILE_COMBAT: return "COMBAT";
        case MAP_TILE_ELITE: return "ELITE";
        case MAP_TILE_SHOP: return "SHOP";
        case MAP_TILE_CAMP: return "CAMP";
        case MAP_TILE_EVENT: return "EVENT";
        case MAP_TILE_MINIBOSS: return "MINIBOSS";
        case MAP_TILE_BOSS: return "BOSS";
        default: return "UNKNOWN";
    }
}

GameScreen mapTileScreen(MapTileType tileType) {
    switch (tileType) {
        case MAP_TILE_START: return SCREEN_GAMEPLAY;
        case MAP_TILE_COMBAT:
        case MAP_TILE_ELITE:
        case MAP_TILE_MINIBOSS:
        case MAP_TILE_BOSS:
            return SCREEN_BATTLE;
        case MAP_TILE_SHOP:
            return SCREEN_SHOP;
        case MAP_TILE_CAMP:
            return SCREEN_CAMP;
        case MAP_TILE_EVENT:
            return SCREEN_EVENT;
        default:
            return SCREEN_MAP;
    }
}

// handles moving from one completed area to the next after defeating the area boss
void advanceToNextArea(int *currentArea, int *currentFloor, MapStep map[], int floorSize) {
    // bump up the area difficulty counter
    (*currentArea)++;
    
    // reset current floor back to the beginning
    *currentFloor = 0;
    
    // generate a brand new map layout for the new area
    generateAreaMap(map, floorSize, *currentArea);
}