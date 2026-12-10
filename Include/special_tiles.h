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

void drawShopScreen(SpecialTilesContext *context);
void drawCampScreen(SpecialTilesContext *context);
void drawRandomEventScreen(SpecialTilesContext *context);

void resolveTileEvent(MapTileType tileType, MC *mc, Deck *masterDeck);
void handleShop(Deck *masterDeck, MC *mc);
void handleCamp(Deck *masterDeck, MC *mc, int areaDeckLimit);
bool exileCardFromMasterDeck(Deck *masterDeck, int cardIndex);
bool campHealWithSP(MC *mc, int spCost, int healAmount);
bool canLeaveCamp(const Deck *masterDeck, int areaDeckLimit);
void triggerRandomEvent(int eventID, int choiceIndex, MC *mc, Deck *masterDeck);

#endif
