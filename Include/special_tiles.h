#ifndef SPECIAL_TILES_H
#define SPECIAL_TILES_H

#include "assets.h"
#include "cards.h"
#include "map.h"
#include "structs.h"

#define SHOP_REFRESH_COST 5
#define CAMP_HEAL_SP_COST 50
#define CAMP_HEAL_MIN 10
#define CAMP_HEAL_MAX 20
#define CAMP_AREA_DECK_LIMIT 20

typedef struct {
    GameAssets *assets;
    int screenWidth;
    int screenHeight;
    const Card *cardDatabase;
    int cardDatabaseCount;
    MC *mc;
    Deck *playerMasterDeck;
    SpecialTilesState *state;
    const MapStep *areaMap;
    MapTileType *selectedMapTile;
    int *mapProgression;
    int *mapLane;
    GameScreen *currentScreen;
} SpecialTilesContext;

void draw_shop_screen(SpecialTilesContext *context);
void draw_camp_screen(SpecialTilesContext *context);
void draw_random_event_screen(SpecialTilesContext *context);

void resolve_tile_event(MapTileType tileType, MC *mc, Deck *masterDeck);
void handle_shop(Deck *masterDeck, MC *mc);
void handle_camp(Deck *masterDeck, MC *mc, int areaDeckLimit);
bool exile_card_from_master_deck(Deck *masterDeck, int cardIndex);
bool camp_heal_with_sp(MC *mc, int spCost, int healAmount);
bool can_leave_camp(const Deck *masterDeck, int areaDeckLimit);
void trigger_random_event(int eventID, int choiceIndex, MC *mc, Deck *masterDeck);

#endif
