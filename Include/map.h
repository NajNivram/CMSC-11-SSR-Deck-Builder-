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

/* uncovers/reveals the mystery tile type and branches to combat, shop, camp, or event */
void resolveTileEvent(MapTileType tileType, MC *mc, Deck *masterDeck);

/* handles merchant transactions (purchasing new cards or purging cards) */
void handleShop(Deck *masterDeck, MC *mc);

/* camp backend helpers: exile a card permanently, spend SP to heal, or check deck-limit exit */
bool exileCardFromMasterDeck(Deck *masterDeck, int cardIndex);
bool campHealWithSP(MC *mc, int spCost, int healAmount);
bool canLeaveCamp(const Deck *masterDeck, int areaDeckLimit);

/* handles camp choices: delete card, heal, or leave */
void handleCamp(Deck *masterDeck, MC *mc, int areaDeckLimit);

// for random events, which are text-based encounters with choices and consequences
// what each line does:
// 1. Defines the maximum number of lines and choices for random events
// 2. Defines the RandomEventOutcome struct, which represents the outcome of a choice in a random event
// 3. Defines the RandomEventChoice struct, which represents a choice in a random event
// 4. Defines the RandomEvent struct, which represents a random event with its title, lines, and choices
// 5. Declares functions to get random event count, get a random event by ID, apply a random event choice, manage pending next-encounter debuffs, trigger a random event, and advance to the next area after defeating a boss
#define RANDOM_EVENT_MAX_LINES 10
#define RANDOM_EVENT_MAX_CHOICES 4

typedef struct {
    const char *text;
    int hp_delta;
    int sp_delta;
    int next_encounter_debuff_type;
    int next_encounter_debuff_stacks;
    int next_encounter_debuff_duration;
    int follow_up_start_line;
} RandomEventOutcome;

typedef struct {
    const char *label;
    RandomEventOutcome primary;
    bool has_roll;
    int roll_chance_percent;
    RandomEventOutcome alternate;
} RandomEventChoice;

typedef struct {
    int id;
    const char *title;
    const char *lines[RANDOM_EVENT_MAX_LINES];
    int line_count;
    int initial_line_count;
    RandomEventChoice choices[RANDOM_EVENT_MAX_CHOICES];
    int choice_count;
} RandomEvent;

typedef struct {
    bool active;
    int debuff_type;
    int stacks;
    int duration;
} PendingEncounterDebuff;

int getRandomEventCount(void);
const RandomEvent *getRandomEventById(int eventID);
void applyRandomEventChoice(int eventID, int choiceIndex, MC *mc, Deck *masterDeck,
                            int *out_line_start, int *out_line_count,
                            const char **out_result_text);

void clearPendingEncounterDebuff(void);
PendingEncounterDebuff peekPendingEncounterDebuff(void);
PendingEncounterDebuff consumePendingEncounterDebuff(void);

/* resolves random text/quiz events and applies outcome rewards/penalties */
void triggerRandomEvent(int eventID, int choiceIndex, MC *mc, Deck *masterDeck);

/* transitions to the next area after defeating a boss */
void advanceToNextArea(int *currentArea, int *currentFloor, MapStep map[], int floorSize);

#endif