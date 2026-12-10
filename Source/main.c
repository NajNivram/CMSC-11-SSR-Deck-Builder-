#include "raylib.h"
#include "../Include/assets.h"
#include "../Include/tween.h"
#include "../Include/UI.h"
#include "../Include/structs.h"
#include "../Include/cards.h"
#include "../Include/combat.h"
#include "../Include/deck.h"
#include "../Include/map.h"
#include <time.h>

#define SHOP_OFFER_COUNT 3
#define SHOP_REFRESH_COST 5

// added by marvinn 12/09/26 20:00pm
// this function switches the music track to the next one, stopping the current track if it's playing
// what each line does:
// 1. check if the active track is the same as the next track, if so, return (do nothing)
// 2. if the active track is valid, stop it
// 3. set the active track to the next track
// 4. if the new active track is valid, play it
static void switch_music_track(Music tracks[], int *activeTrack, int nextTrack)
{
    if (*activeTrack == nextTrack) return;

    if (*activeTrack >= 0 && IsMusicValid(tracks[*activeTrack])) {
        StopMusicStream(tracks[*activeTrack]);
    }

    *activeTrack = nextTrack;

    if (*activeTrack >= 0 && IsMusicValid(tracks[*activeTrack])) {
        PlayMusicStream(tracks[*activeTrack]);
    }
}

static int randomizeShopOffers(int cardDatabaseCount,
                                const bool purchasedCards[MAX_DATABASE_CARDS],
                                int offerIndices[SHOP_OFFER_COUNT],
                                bool offerPurchased[SHOP_OFFER_COUNT])
{
    int availableIndices[MAX_DATABASE_CARDS];
    int databaseCount = cardDatabaseCount;
    if (databaseCount > MAX_DATABASE_CARDS) {
        databaseCount = MAX_DATABASE_CARDS;
    }
    if (databaseCount < 0) {
        databaseCount = 0;
    }
    int availableCount = 0;
    for (int i = 0; i < databaseCount; i++) {
        if (!purchasedCards[i]) {
            availableIndices[availableCount++] = i;
        }
    }
    int offerCount = 0;
    for (int i = 0; i < SHOP_OFFER_COUNT; i++) {
        offerIndices[i] = -1;
        offerPurchased[i] = false;
        if (availableCount == 0) {
            continue;
        }

        const int chosen = rand() % availableCount;
        offerIndices[i] = availableIndices[chosen];
        availableIndices[chosen] = availableIndices[availableCount - 1];
        availableCount--;
        offerCount++;
    }
    return offerCount;
}

// this is the main function that initializes the window and loads the card database
int main(void)
{
    const int screenWidth = 1280;
    const int screenHeight = 720;

    InitWindow(screenWidth, screenHeight, "SSR++ Deckbuilder");

    //added by marvinn 12/09/26 20:00pm
    // Initialize the audio device
    // wut each line does:
    // 1. Initialize the audio device
    // 2. Load the music tracks into an array of Music structs
    // 3. Set the looping and volume for each track
    // 4. Set the active track to the calm track for the main menu
    InitAudioDevice();

    Music tracks[4] = {
        LoadMusicStream("Assets/Audio/Climbing Cadenza.ogg"),
        LoadMusicStream("Assets/Audio/Moonlit Halls (Action).ogg"),
        LoadMusicStream("Assets/Audio/Moonlit Halls (Calm).ogg"),
        LoadMusicStream("Assets/Audio/miniboss.ogg")
    };

    for (int i = 0; i < 4; i++) {
        if (IsMusicValid(tracks[i])) {
            tracks[i].looping = true;
            SetMusicVolume(tracks[i], 0.5f);
        }
    }

    int activeTrack = 2; // plays moonlit halls (calm) on the main menu
    if (IsMusicValid(tracks[activeTrack])) {
        PlayMusicStream(tracks[activeTrack]);
    }

    SetTargetFPS(60);
    srand((unsigned int)time(NULL));

    // this is for loading the card database "cards.csv"
    Card cardDatabase[MAX_DATABASE_CARDS] = {0};
    const int cardDatabaseCount =
        loadCardDatabase(cardDatabase, "Assets/cards.csv");

    // for the deckkkkkkkkkkkkkkk of the player, we initialize it with the starting cards from the database/csv file heh
    Deck playerMasterDeck;
    initializeStartingDeck(&playerMasterDeck, cardDatabase, cardDatabaseCount);

    //hero stuff
    MC mc = {0};
    strcpy(mc.player.name, "guy");
    mc.player.max_hp = 65;
    mc.player.current_hp = 65;

    //buttons
    Rectangle PlayBtn = { 1000, 450, 200, 60 };
    Rectangle ExitBtn = { 1000, 550, 200, 60 };

    //drawing positions
    int rectWidth = screenWidth;
    int rectHeight = screenHeight / 2;
    int posX = (GetScreenWidth() - rectWidth) / 2;   // Horizontal center
    int posY = rectHeight;

    Vector2 HeroPosition = { 40.0f , 160.0f };
    
    GameAssets assets = {0};
    if (!LoadGameAssets(&assets)) {
        CloseWindow();
        return 1;
    }

    const Rectangle squareTileSource = {0.0f, 0.0f, 320.0f, 320.0f};
    const Rectangle panelTileSource = {0.0f, 330.0f, 320.0f, 710.0f};
    const Rectangle currentLocationIconSource = {3.0f, 13.0f, 253.0f, 252.0f};
    const Rectangle heroSource = {181.0f, 98.0f, 576.0f, 505.0f};
    int starterOfferIndices[3] = {-1, -1, -1};

    const float heroScale = 0.4f;
    const int heroBottomY = (int)(HeroPosition.y + heroSource.height * heroScale);
    const Rectangle heroBounds = {
        HeroPosition.x,
        HeroPosition.y,
        heroSource.width * heroScale,
        heroSource.height * heroScale
    };
    const int forestFloorVisibleTop = assets.forestFloor.height - 16;
    const Vector2 forestFloorPosition = {0.0f, (float)(heroBottomY - forestFloorVisibleTop - 2)};
    const Vector2 forestBackgroundPosition = {
        0.0f, (float)(heroBottomY - assets.forestBackground.height)
    };
    posY = heroBottomY;
    rectHeight = screenHeight - posY;

    MapStep areaMap[MAP_STEP_COUNT];
    generateAreaMap(areaMap, MAP_STEP_COUNT, 1);
    int mapProgression = 1;
    int mapLane = -1;
    int currentMapLane = -1;
    MapTileType selectedMapTile = MAP_TILE_START;
    EnemyID currentEnemy = ENEMY_COUNT;
    Fighter enemy = {0};
    Battle battle = {0};
    bool battleLost = false;
    bool isResolvingTurn = false;
    int nextBattleSlot = 0;
    int activeResolutionSlot = -1;
    double lastSlotActivationTime = 0.0;
    int rewardOfferIndices[2] = {-1, -1};
    int shopOfferIndices[SHOP_OFFER_COUNT] = {-1, -1, -1};
    bool shopOfferPurchased[SHOP_OFFER_COUNT] = {false, false, false};
    bool shopCardPurchased[MAX_DATABASE_CARDS] = {false};
    bool shopOffersInitialized = false;
    int shopRefreshCount = 0;
    int shopkeeperExpression = 0;
    char shopMessage[96] = "Choose a card to buy.";
    char shopDialogue[96] = "Hover over a card to view its description.";

    GameScreen currentScreen = SCREEN_MENU;
    
    // this is the main game loop that continues until the window is closed
    while (!WindowShouldClose())
    {
        //added by marvinn 12/09/26 20:00pm
        // Update the music stream for the active track
        // what each line does:
        // 1. Check if the active track is valid and playing
        // 2. Determine the desired track based on the current screen and selected map tile
        // 3. Switch to the desired track if it's different from the active track
        // 4. Update the music stream for the active track
     if (activeTrack >= 0 && IsMusicValid(tracks[activeTrack])) {
            UpdateMusicStream(tracks[activeTrack]);
        }

        int desiredTrack = 2; // Moonlit Halls (Calm) for Menu, Map, Shop, Camp, Event
        if (currentScreen == SCREEN_BATTLE) {
            if (selectedMapTile == MAP_TILE_BOSS) {
                desiredTrack = 0; // Climbing Cadenza for the final Boss tile
            } else if (selectedMapTile == MAP_TILE_MINIBOSS) {
                desiredTrack = 3; // Miniboss track for the miniboss tile
            } else {
                desiredTrack = 1; // Moonlit Halls (Action) for regular enemy tiles
            }
        }

        switch_music_track(tracks, &activeTrack, desiredTrack);
    
        if (currentScreen == SCREEN_MENU) {
        BeginDrawing();
        ClearBackground(BLUE);
        
        // start with the main menu or deck builder screen here

        Rectangle source = {
            0.0f, 0.0f, (float)assets.background.width, (float)assets.background.height
        };
        Rectangle dest   = { 0.0f, 0.0f, (float)screenWidth, (float)screenHeight };
        Vector2 origin   = { 0.0f, 0.0f };
        Vector2 left = {1.0f, 0.0f};

        DrawTexturePro(assets.background, source, dest, origin, 0.0f, WHITE);
        DrawTextureEx(assets.logo, left, 0.0f, 0.7f, WHITE);

        if (DrawClearButton(PlayBtn, "Play", 40, WHITE, LIGHTGRAY)) {
            if (cardDatabaseCount >= 3) {
                for (int i = 0; i < 3; i++) {
                    starterOfferIndices[i] =
                        choose_card_index(cardDatabase, cardDatabaseCount, 0,
                                          starterOfferIndices, i);
                }
                currentScreen = SCREEN_STARTER;
            } else {
                TraceLog(LOG_ERROR,
                         "Not enough cards in the database for starter choices.");
            }
        }
        // added by marvinn 12/09/26 20:00pm
        if (DrawClearButton(ExitBtn, "Exit", 40, WHITE, LIGHTGRAY)) {
            for (int i = 0; i < 4; i++) {
                if (IsMusicValid(tracks[i])) {
                    UnloadMusicStream(tracks[i]);
                }
            }
            CloseAudioDevice();
            UnloadGameAssets(&assets);
            CloseWindow();
            return 0;
        }

        
        EndDrawing();
    }

    else if (currentScreen == SCREEN_STARTER) {
        BeginDrawing();
        ClearBackground(DARKBLUE);
        DrawCenteredText((Rectangle){0.0f, 52.0f, (float)screenWidth, 44.0f},
                         "Choose one starter card", 32, WHITE);

        const float cardHeight = 280.0f;
        const float cardGap = 32.0f;
        const float cardWidth = cardHeight *
                                (float)assets.battleCardBackgrounds[0].width /
                                (float)assets.battleCardBackgrounds[0].height;
        const float cardsWidth = 3.0f * cardWidth + 2.0f * cardGap;
        const float cardsStartX = (screenWidth - cardsWidth) / 2.0f;
        const float cardsY = 178.0f;
        const Vector2 mousePosition = GetMousePosition();

        for (int i = 0; i < 3; i++) {
            const int databaseIndex = starterOfferIndices[i];
            if (databaseIndex < 0 || databaseIndex >= cardDatabaseCount) {
                TraceLog(LOG_ERROR, "Invalid starter card index: %d",
                         databaseIndex);
                continue;
            }
            const Card *card = &cardDatabase[databaseIndex];
            if (card->rarity < 1 || card->rarity > CARD_RARITY_COUNT) {
                TraceLog(LOG_ERROR, "Invalid rarity %d for starter card: %s",
                         card->rarity, card->name);
                continue;
            }

            const int rarityIndex = card->rarity - 1;
            const Texture2D cardBackground =
                assets.battleCardBackgrounds[rarityIndex];
            const Rectangle cardSource = {
                0.0f, 0.0f, (float)cardBackground.width,
                (float)cardBackground.height
            };
            const Rectangle cardBounds = {
                cardsStartX + i * (cardWidth + cardGap),
                cardsY,
                cardWidth,
                cardHeight
            };
            const bool hovered = CheckCollisionPointRec(mousePosition, cardBounds);
            DrawTexturePro(cardBackground, cardSource, cardBounds,
                           (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
            DrawCenteredText((Rectangle){cardBounds.x + 8.0f,
                                         cardBounds.y + cardBounds.height - 58.0f,
                                         cardBounds.width - 16.0f, 26.0f},
                             card->name, 18, WHITE);
            draw_rarity_stars(assets.rarityStarFont,
                              (Rectangle){cardBounds.x + 8.0f,
                                          cardBounds.y + cardBounds.height - 31.0f,
                                          cardBounds.width - 16.0f, 24.0f},
                              card->rarity);
            draw_wrapped_centered_text(
                (Rectangle){cardBounds.x - 8.0f,
                            cardBounds.y + cardBounds.height + 8.0f,
                            cardBounds.width + 16.0f, 48.0f},
                card_description(card), 14, LIGHTGRAY);
            if (hovered) {
                DrawRectangleLinesEx(cardBounds, 3.0f, GOLD);
            }
            if (hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                if (playerMasterDeck.count >= MAX_DECK) {
                    TraceLog(LOG_ERROR, "Cannot add starter card: deck is full.");
                } else {
                    playerMasterDeck.card[playerMasterDeck.count++] = *card;
                    currentScreen = SCREEN_MAP;
                }
            }
        }

        EndDrawing();
    }

    else if (currentScreen == SCREEN_REWARD) {
        BeginDrawing();
        ClearBackground(DARKBLUE);
        DrawCenteredText((Rectangle){0.0f, 48.0f, (float)screenWidth, 46.0f},
                         "Choose one reward card", 32, WHITE);
        DrawCenteredText((Rectangle){0.0f, 96.0f, (float)screenWidth, 30.0f},
                         "Click a card to add it to your deck.", 18, LIGHTGRAY);

        const float cardHeight = 320.0f;
        const float cardGap = 60.0f;
        const float cardWidth = cardHeight *
                                (float)assets.battleCardBackgrounds[0].width /
                                (float)assets.battleCardBackgrounds[0].height;
        const float cardsWidth = 2.0f * cardWidth + cardGap;
        const float cardsStartX = (screenWidth - cardsWidth) / 2.0f;
        const float cardsY = 165.0f;
        const Vector2 mousePosition = GetMousePosition();

        for (int i = 0; i < 2; i++) {
            const int databaseIndex = rewardOfferIndices[i];
            if (databaseIndex < 0 || databaseIndex >= cardDatabaseCount) {
                TraceLog(LOG_ERROR, "Invalid reward card index: %d",
                         databaseIndex);
                continue;
            }

            const Card *card = &cardDatabase[databaseIndex];
            if (card->rarity < 1 || card->rarity > CARD_RARITY_COUNT) {
                TraceLog(LOG_ERROR, "Invalid reward rarity %d for card: %s",
                         card->rarity, card->name);
                continue;
            }
            const Texture2D background =
                assets.battleCardBackgrounds[card->rarity - 1];
            const Rectangle source = {
                0.0f, 0.0f, (float)background.width, (float)background.height
            };
            const Rectangle bounds = {
                cardsStartX + i * (cardWidth + cardGap),
                cardsY, cardWidth, cardHeight
            };
            const bool hovered = CheckCollisionPointRec(mousePosition, bounds);

            DrawTexturePro(background, source, bounds, (Vector2){0.0f, 0.0f},
                           0.0f, WHITE);
            DrawCenteredText((Rectangle){bounds.x + 8.0f,
                                         bounds.y + bounds.height - 70.0f,
                                         bounds.width - 16.0f, 30.0f},
                             card->name, 18, WHITE);
            draw_rarity_stars(assets.rarityStarFont,
                              (Rectangle){bounds.x + 8.0f,
                                          bounds.y + bounds.height - 38.0f,
                                          bounds.width - 16.0f, 26.0f},
                              card->rarity);
            DrawCenteredText((Rectangle){bounds.x - 24.0f,
                                         bounds.y + bounds.height + 16.0f,
                                         bounds.width + 48.0f, 72.0f},
                             card_description(card), 14, LIGHTGRAY);
            if (hovered) {
                DrawRectangleLinesEx(bounds, 3.0f, GOLD);
            }
            if (hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                if (playerMasterDeck.count >= MAX_DECK) {
                    TraceLog(LOG_ERROR,
                             "Cannot add reward card: deck is full.");
                } else {
                    playerMasterDeck.card[playerMasterDeck.count++] = *card;
                    rewardOfferIndices[0] = -1;
                    rewardOfferIndices[1] = -1;
                    currentScreen = SCREEN_MAP;
                }
            }
        }
        EndDrawing();
    }

    else if (currentScreen == SCREEN_MAP) {
        
        BeginDrawing();
        ClearBackground(BLANK);

        DrawRectangle(posX, posY, rectWidth, rectHeight, DARKBLUE);
        DrawTextureEx(assets.forestBackground, forestBackgroundPosition, 0.0f, 1.0f, WHITE);
        DrawTextureEx(assets.forestFloor, forestFloorPosition, 0.0f, 1.0f, WHITE);
        DrawTexturePro(assets.hero, heroSource, heroBounds, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);

        const int panelCount = MAP_STEP_COUNT;
        const int panelWidth = 64;
        const int panelHeight = 160;
        const int panelGap = 10;
        const int panelRowWidth = panelCount * panelWidth + (panelCount - 1) * panelGap;
        const int panelStride = panelWidth + panelGap;
        const int panelStartX = posX + (rectWidth - panelRowWidth) / 2;
        const int panelY = posY + (rectHeight - panelHeight) / 2;
        const int squareStackY = panelY + (panelHeight - 2 * panelWidth - panelGap) / 2;
        const Vector2 mousePosition = GetMousePosition();

        for (int i = 0; i < panelCount; i++) {
            const int panelX = panelStartX + i * panelStride;

            if (mapStepHasBranches(i)) {
                Rectangle topBounds = {(float)panelX, (float)squareStackY,
                                       (float)panelWidth, (float)panelWidth};
                Rectangle bottomBounds = {(float)panelX,
                                          (float)(squareStackY + panelWidth + panelGap),
                                          (float)panelWidth, (float)panelWidth};
                bool topSelectable = i == mapProgression && (mapLane == -1 || mapLane == 0);
                bool bottomSelectable = i == mapProgression && (mapLane == -1 || mapLane == 1);
                bool topCurrentLocation = i == mapProgression - 1 && currentMapLane == 0;
                bool bottomCurrentLocation = i == mapProgression - 1 && currentMapLane == 1;
                bool completed = i < mapProgression;
                Rectangle topIconSource = topCurrentLocation
                                              ? currentLocationIconSource
                                              : MapTileIconSource(areaMap[i].top);
                Rectangle bottomIconSource = bottomCurrentLocation
                                                 ? currentLocationIconSource
                                                 : MapTileIconSource(areaMap[i].bottom);

                DrawMapTile(assets.mapTiles, assets.grayscaleMapTiles,
                            completed && !topCurrentLocation
                                ? assets.grayscaleIcons : assets.icons,
                            squareTileSource, topIconSource, topBounds, completed,
                            topSelectable, NULL);

                DrawMapTile(assets.mapTiles, assets.grayscaleMapTiles,
                            completed && !bottomCurrentLocation
                                ? assets.grayscaleIcons : assets.icons,
                            squareTileSource, bottomIconSource, bottomBounds,
                            completed, bottomSelectable, NULL);

                if (topSelectable && IsMouseButtonReleased(MOUSE_BUTTON_LEFT) &&
                    CheckCollisionPointRec(mousePosition, topBounds)) {
                    mapLane = 0;
                    currentMapLane = 0;
                    selectedMapTile = areaMap[i].top;
                    currentScreen = mapTileScreen(selectedMapTile);
                    if (currentScreen == SCREEN_BATTLE) {
                        currentEnemy = choose_enemy_for_tile(selectedMapTile);
                        initialize_enemy(&enemy, currentEnemy);
                        initializeBattle(&battle, &mc, &playerMasterDeck,
                                         enemy, currentEnemy);
                        battleLost = false;
                        isResolvingTurn = false;
                        nextBattleSlot = 0;
                        activeResolutionSlot = -1;
                    }
                } else if (bottomSelectable && IsMouseButtonReleased(MOUSE_BUTTON_LEFT) &&
                           CheckCollisionPointRec(mousePosition, bottomBounds)) {
                    mapLane = 1;
                    currentMapLane = 1;
                    selectedMapTile = areaMap[i].bottom;
                    currentScreen = mapTileScreen(selectedMapTile);
                    if (currentScreen == SCREEN_BATTLE) {
                        currentEnemy = choose_enemy_for_tile(selectedMapTile);
                        initialize_enemy(&enemy, currentEnemy);
                        initializeBattle(&battle, &mc, &playerMasterDeck,
                                         enemy, currentEnemy);
                        battleLost = false;
                        isResolvingTurn = false;
                        nextBattleSlot = 0;
                        activeResolutionSlot = -1;
                    }
                }
            } else {
                Rectangle panelBounds = {(float)panelX, (float)panelY,
                                         (float)panelWidth, (float)panelHeight};
                const bool selectable = i == mapProgression;
                const bool currentLocation = i == mapProgression - 1;
                const bool completed = i < mapProgression;
                const Rectangle iconSource = currentLocation
                                          ? currentLocationIconSource
                                          : MapTileIconSource(areaMap[i].top);

                DrawMapTile(assets.mapTiles, assets.grayscaleMapTiles,
                     completed && !currentLocation
                         ? assets.grayscaleIcons : assets.icons,
                     panelTileSource, iconSource, panelBounds, completed, selectable,
                     areaMap[i].top == MAP_TILE_START ? "START" : NULL);

                if (selectable && IsMouseButtonReleased(MOUSE_BUTTON_LEFT) &&
                    CheckCollisionPointRec(mousePosition, panelBounds)) {
                    currentMapLane = -1;
                    selectedMapTile = areaMap[i].top;
                    currentScreen = mapTileScreen(selectedMapTile);
                    if (currentScreen == SCREEN_BATTLE) {
                        currentEnemy = choose_enemy_for_tile(selectedMapTile);
                        initialize_enemy(&enemy, currentEnemy);
                        initializeBattle(&battle, &mc, &playerMasterDeck,
                                         enemy, currentEnemy);
                        battleLost = false;
                        isResolvingTurn = false;
                        nextBattleSlot = 0;
                        activeResolutionSlot = -1;
                    }
                }
            }
        }

        if (mapProgression >= panelCount) {
            DrawCenteredText((Rectangle){0.0f, 20.0f, (float)screenWidth, 40.0f},
                             "AREA COMPLETE", 28, GREEN);
        }

        DrawSoulPointCounter(assets.spIcon, mc.sp,
                             (Rectangle){(float)posX, (float)posY,
                                         (float)rectWidth, (float)rectHeight});
        EndDrawing();
    }

    else if (currentScreen == SCREEN_BATTLE) {
        const double currentTime = GetTime();
        if (isResolvingTurn &&
            currentTime - lastSlotActivationTime >= 0.5) {
            lastSlotActivationTime = currentTime;
            if (nextBattleSlot < BOARD_SLOTS) {
                activeResolutionSlot = nextBattleSlot;
                resolvePlayerCardSlot(&battle, nextBattleSlot);
                resolveEnemyCardSlot(&battle, nextBattleSlot);
                nextBattleSlot++;
            } else {
                advanceRound(&battle);
                isResolvingTurn = false;
                activeResolutionSlot = -1;
            }

            handle_battle_result(checkBattleEnd(&battle), selectedMapTile, &mc,
                                 areaMap, &mapProgression, &mapLane,
                                 &currentScreen, &battleLost,
                                 &isResolvingTurn, &activeResolutionSlot,
                                 cardDatabase, cardDatabaseCount,
                                 rewardOfferIndices);
        }

        BeginDrawing();
        ClearBackground(BLANK);

        DrawRectangle(posX, posY, rectWidth, rectHeight, DARKBLUE);
        DrawTextureEx(assets.forestBackground, forestBackgroundPosition, 0.0f, 1.0f, WHITE);
        DrawTextureEx(assets.forestFloor, forestFloorPosition, 0.0f, 1.0f, WHITE);
        DrawRectangle(0, posY + 8, screenWidth, screenHeight - posY - 8,
                      Fade(BLACK, 0.92f));
        const Rectangle skipBattleButton = {
            16.0f, (float)(posY + 20), 140.0f, 48.0f
        };
        if (!battleLost &&
            DrawButton(skipBattleButton, "Skip Battle", 18, DARKGRAY, GRAY,
                       LIGHTGRAY, WHITE)) {
            battle.enemy.current_hp = 0;
            handle_battle_result(1, selectedMapTile, &mc, areaMap,
                                 &mapProgression, &mapLane, &currentScreen,
                                 &battleLost, &isResolvingTurn,
                                 &activeResolutionSlot, cardDatabase,
                                 cardDatabaseCount, rewardOfferIndices);
        }
        DrawCenteredText((Rectangle){480.0f, 8.0f, 320.0f, 34.0f},
                         TextFormat("TURN %d", battle.round_number), 24, WHITE);
        const Rectangle playerHealthBar = {16.0f, 24.0f, 400.0f, 44.0f};
        const Rectangle enemyHealthBar = {864.0f, 24.0f, 400.0f, 44.0f};
        Rectangle battleHeroBounds = heroBounds;
        battleHeroBounds.x = playerHealthBar.x +
                            (playerHealthBar.width - battleHeroBounds.width) / 2.0f;
        DrawTexturePro(assets.hero, heroSource, battleHeroBounds,
                       (Vector2){0.0f, 0.0f}, 0.0f, WHITE);

        if (currentEnemy < ENEMY_COUNT) {
            const EnemyDefinition *definition = &enemyDefinitions[currentEnemy];
            const Rectangle enemySource = definition->sprite_source;
            const float enemyScale = definition->display_height / enemySource.height;
            const float enemyWidth = enemySource.width * enemyScale;
            const float enemyHeight = enemySource.height * enemyScale;
            const float floorY = forestFloorPosition.y + forestFloorVisibleTop;
            const Rectangle enemyBounds = {
                enemyHealthBar.x + (enemyHealthBar.width - enemyWidth) / 2.0f,
                floorY - enemyHeight,
                enemyWidth,
                enemyHeight
            };
            DrawTexturePro(assets.enemySprites[currentEnemy], enemySource, enemyBounds,
                           (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
            DrawHealthBar(enemyHealthBar, battle.enemy.name,
                          battle.enemy.current_hp, battle.enemy.max_hp,
                          battle.enemy.shield, RED, true);
            DrawStatusIndicators(assets.healthStatusBase, assets.activeStatus,
                                 assets.buffIcons, assets.debuffIcons,
                                 enemyHealthBar, &battle.enemy, true);
        }

        DrawHealthBar(playerHealthBar, "Kurokami", mc.player.current_hp,
                      mc.player.max_hp, mc.player.shield, RED, false);
        DrawStatusIndicators(assets.healthStatusBase, assets.activeStatus,
                             assets.buffIcons, assets.debuffIcons,
                             playerHealthBar, &mc.player, false);

        const int slotWidth = 92;
        const int slotHeight = 120;
        const int slotGap = 16;
        const int slotsWidth = BOARD_SLOTS * slotWidth + (BOARD_SLOTS - 1) * slotGap;
        const int actionControlsGap = 18;
        const int arrowButtonSize = 64;
        const int actionControlsWidth =
            slotsWidth + actionControlsGap + arrowButtonSize;
        const int slotStartX =
            posX + (rectWidth - actionControlsWidth) / 2;
        const int slotY = posY - slotHeight - 8;
        const Vector2 mousePosition = GetMousePosition();
        Card detailCard = createEmptyCard();
        bool hasDetailCard = false;
        bool detailIsEnemyAction = false;
        for (int i = 0; i < BOARD_SLOTS; i++) {
            const Rectangle slotBounds = {
                (float)(slotStartX + i * (slotWidth + slotGap)),
                (float)slotY,
                (float)slotWidth,
                (float)slotHeight
            };
            const bool enemyAction = battle.enemy_slots[i].is_active;
            const Card *slotCard = enemyAction
                                       ? &battle.enemy_slots[i]
                                       : &battle.player_slots[i];
            const bool slotActive = slotCard->is_active;
            const bool slotHovered =
                CheckCollisionPointRec(mousePosition, slotBounds);
            if (slotActive && slotHovered) {
                detailCard = *slotCard;
                hasDetailCard = true;
                detailIsEnemyAction = enemyAction;
            }
            const int rarityIndex =
                slotActive && slotCard->rarity >= 1 &&
                        slotCard->rarity <= CARD_RARITY_COUNT
                    ? slotCard->rarity - 1
                    : 0;
            const Texture2D cardBackground =
                assets.battleCardBackgrounds[rarityIndex];
            const Rectangle cardSource = {
                0.0f, 0.0f, (float)cardBackground.width,
                (float)cardBackground.height
            };
            DrawTexturePro(cardBackground, cardSource, slotBounds,
                           (Vector2){0.0f, 0.0f}, 0.0f,
                           !slotActive ? Fade(WHITE, 0.45f)
                                       : enemyAction ? Fade(RED, 0.72f) : WHITE);
            if (slotActive) {
                DrawCenteredText((Rectangle){slotBounds.x + 4.0f,
                                             slotBounds.y + slotBounds.height - 34.0f,
                                             slotBounds.width - 8.0f, 24.0f},
                                 slotCard->name, 11,
                                 enemyAction ? LIGHTGRAY : WHITE);
                if (enemyAction) {
                    DrawCenteredText((Rectangle){slotBounds.x + 3.0f,
                                                 slotBounds.y + 5.0f,
                                                 slotBounds.width - 6.0f, 18.0f},
                                     "ENEMY", 10, RED);
                } else if (battle.negated_player_slots[i]) {
                    DrawCenteredText((Rectangle){slotBounds.x + 3.0f,
                                                 slotBounds.y + 5.0f,
                                                 slotBounds.width - 6.0f, 18.0f},
                                     "NEGATED", 10, RED);
                }
            }
            if (isResolvingTurn && activeResolutionSlot == i) {
                DrawRectangleLinesEx(slotBounds, 4.0f, GOLD);
            } else if (slotHovered) {
                DrawRectangleLinesEx(slotBounds, 2.0f, GOLD);
            }
        }

        const float deckHeight = 166.0f;
        const float deckWidth = deckHeight * (float)assets.deckBackground.width /
                                (float)assets.deckBackground.height;
        const Rectangle deckBounds = {
            16.0f, screenHeight - deckHeight - 14.0f, deckWidth, deckHeight
        };
        const Rectangle deckSource = {
            0.0f, 0.0f, (float)assets.deckBackground.width,
            (float)assets.deckBackground.height
        };
        DrawTexturePro(assets.deckBackground, deckSource, deckBounds,
                       (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
        DrawCenteredText((Rectangle){deckBounds.x + 8.0f, deckBounds.y + 62.0f,
                                     deckBounds.width - 16.0f, 34.0f},
                         TextFormat("%d", battle.draw_pile.count), 24, WHITE);
        DrawCenteredText((Rectangle){deckBounds.x + 8.0f, deckBounds.y + 101.0f,
                                     deckBounds.width - 16.0f, 22.0f},
                         "DRAW PILE", 10, LIGHTGRAY);
        DrawCenteredText((Rectangle){deckBounds.x + 8.0f, deckBounds.y + 123.0f,
                                     deckBounds.width - 16.0f, 20.0f},
                         TextFormat("GRAVE %d", battle.discard_pile.count),
                         10, LIGHTGRAY);

        const int descriptionHeight = 196;
        const Texture2D defaultDescriptionBackground =
            assets.cardDescriptionBackgrounds[0];
        const float descriptionWidth = descriptionHeight *
                                       (float)defaultDescriptionBackground.width /
                                       (float)defaultDescriptionBackground.height;
        const Rectangle descriptionBounds = {
            screenWidth - descriptionWidth - 16.0f,
            screenHeight - descriptionHeight - 14.0f,
            descriptionWidth,
            (float)descriptionHeight
        };
        const float handStartX = deckBounds.x + deckBounds.width + 20.0f;
        const float handAvailableWidth =
            descriptionBounds.x - handStartX - 14.0f;
        const int handCardGap = battle.hand_count <= 5 ? 14 : 8;
        const Texture2D defaultCardBackground = assets.battleCardBackgrounds[0];
        const float cardAspect = (float)defaultCardBackground.width /
                                 (float)defaultCardBackground.height;
        float handCardHeight = 156.0f;
        if (battle.hand_count > 0) {
            const float availableCardHeight =
                (handAvailableWidth -
                 (battle.hand_count - 1) * handCardGap) /
                (battle.hand_count * cardAspect);
            if (availableCardHeight < handCardHeight) {
                handCardHeight = availableCardHeight;
            }
        }
        const float handCardWidth = handCardHeight * cardAspect;
        const float handCardsWidth =
            battle.hand_count * handCardWidth +
            (battle.hand_count > 0 ? battle.hand_count - 1 : 0) * handCardGap;
        const float handCardStartX =
            handStartX + (handAvailableWidth - handCardsWidth) / 2.0f;
        const float handCardsY = screenHeight - handCardHeight - 16.0f;
        for (int cardIndex = 0; cardIndex < battle.hand_count; cardIndex++) {
            const Card *card = &battle.hand[cardIndex];
            if (card->rarity < 1 || card->rarity > CARD_RARITY_COUNT) {
                TraceLog(LOG_ERROR, "Invalid rarity %d for card: %s",
                         card->rarity, card->name);
                continue;
            }
            const Texture2D cardBackground =
                assets.battleCardBackgrounds[card->rarity - 1];
            const Rectangle cardSource = {
                0.0f, 0.0f, (float)cardBackground.width,
                (float)cardBackground.height
            };
            const Rectangle cardBounds = {
                handCardStartX + cardIndex * (handCardWidth + handCardGap),
                handCardsY,
                handCardWidth,
                handCardHeight
            };
            const bool hovered = CheckCollisionPointRec(mousePosition, cardBounds);
            DrawTexturePro(cardBackground, cardSource, cardBounds,
                           (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
            DrawCenteredText((Rectangle){cardBounds.x + 4.0f,
                                         cardBounds.y + cardBounds.height - 34.0f,
                                         cardBounds.width - 8.0f, 24.0f},
                             card->name, 12, WHITE);
            if (hovered) {
                detailCard = *card;
                hasDetailCard = true;
                detailIsEnemyAction = false;
                DrawRectangleLinesEx(cardBounds, 2.0f, GOLD);
            }

            if (!battleLost && !isResolvingTurn && hovered &&
                IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                for (int slot = 0; slot < BOARD_SLOTS; slot++) {
                    if (!battle.player_slots[slot].is_active &&
                        playCardToSlot(&battle, cardIndex, slot)) {
                        break;
                    }
                }
                break;
            }
        }

        const int descriptionRarityIndex =
            hasDetailCard && detailCard.rarity >= 1 &&
                    detailCard.rarity <= CARD_RARITY_COUNT
                ? detailCard.rarity - 1
                : 0;
        const Texture2D descriptionBackground =
            assets.cardDescriptionBackgrounds[descriptionRarityIndex];
        const Rectangle descriptionSource = {
            0.0f, 0.0f, (float)descriptionBackground.width,
            (float)descriptionBackground.height
        };
        DrawTexturePro(descriptionBackground, descriptionSource,
                       descriptionBounds, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);

        const Rectangle descriptionNameBounds = {
            descriptionBounds.x + descriptionBounds.width * 0.04f,
            descriptionBounds.y + descriptionBounds.height * 0.12f,
            descriptionBounds.width * 0.28f,
            descriptionBounds.height * 0.76f
        };
        const Rectangle descriptionTextBounds = {
            descriptionBounds.x + descriptionBounds.width * 0.37f,
            descriptionBounds.y + descriptionBounds.height * 0.12f,
            descriptionBounds.width * 0.59f,
            descriptionBounds.height * 0.76f
        };
        if (hasDetailCard) {
            draw_wrapped_centered_text(descriptionNameBounds, detailCard.name,
                                       16, WHITE);
            draw_wrapped_centered_text(descriptionTextBounds,
                                       detailIsEnemyAction
                                           ? enemy_card_description(&detailCard)
                                           : card_description(&detailCard),
                                       13,
                                       LIGHTGRAY);
        } else {
            draw_wrapped_centered_text(
                descriptionTextBounds,
                battleLost ? "You were defeated."
                           : "Hover over a card or action slot to view its effect.",
                14, LIGHTGRAY);
        }

        const Rectangle arrowButtonBounds = {
            (float)(slotStartX + slotsWidth + actionControlsGap),
            (float)(slotY + (slotHeight - arrowButtonSize) / 2),
            (float)arrowButtonSize,
            (float)arrowButtonSize
        };
        const bool actionSlotsFilled = areActionSlotsFilled(&battle);
        const bool arrowHovered = !isResolvingTurn && actionSlotsFilled &&
                                  CheckCollisionPointRec(mousePosition,
                                                        arrowButtonBounds);
        DrawRectangleRec(arrowButtonBounds, arrowHovered ? GRAY : DARKGRAY);
        DrawRectangleLinesEx(arrowButtonBounds, 2.0f, WHITE);
        const float arrowScale = 48.0f /
                                 (float)(assets.battleArrowIcon.width >
                                                 assets.battleArrowIcon.height
                                             ? assets.battleArrowIcon.width
                                             : assets.battleArrowIcon.height);
        const float arrowWidth = assets.battleArrowIcon.width * arrowScale;
        const float arrowHeight = assets.battleArrowIcon.height * arrowScale;
        const Rectangle arrowSource = {
            0.0f, 0.0f, (float)assets.battleArrowIcon.width,
            (float)assets.battleArrowIcon.height
        };
        const Rectangle arrowBounds = {
            arrowButtonBounds.x + (arrowButtonSize - arrowWidth) / 2.0f,
            arrowButtonBounds.y + (arrowButtonSize - arrowHeight) / 2.0f,
            arrowWidth,
            arrowHeight
        };
        DrawTexturePro(assets.battleArrowIcon, arrowSource, arrowBounds,
                       (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
        DrawCenteredText((Rectangle){arrowButtonBounds.x - 8.0f,
                                     arrowButtonBounds.y + arrowButtonBounds.height + 5.0f,
                                     arrowButtonBounds.width + 16.0f, 22.0f},
                         isResolvingTurn ? "RESOLVING"
                                         : actionSlotsFilled ? "END TURN"
                                                             : "FILL SLOTS",
                         12, WHITE);
        if (!battleLost && actionSlotsFilled && arrowHovered &&
            IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            battle.next_round_draw = 0;
            nextBattleSlot = 0;
            activeResolutionSlot = -1;
            lastSlotActivationTime = GetTime();
            isResolvingTurn = true;
        }

        if (battleLost) {
            const Rectangle retryButton = {
                screenWidth / 2.0f - 115.0f, screenHeight / 2.0f - 30.0f,
                230.0f, 60.0f
            };
            if (DrawButton(retryButton, "Retry Battle", 24, DARKGRAY, GRAY,
                           LIGHTGRAY, WHITE)) {
                mc.player.current_hp = mc.player.max_hp;
                initializeBattle(&battle, &mc, &playerMasterDeck,
                                 enemy, currentEnemy);
                battleLost = false;
                isResolvingTurn = false;
                nextBattleSlot = 0;
                activeResolutionSlot = -1;
            }
        }

        DrawSoulPointCounter(assets.spIcon, mc.sp,
                             (Rectangle){(float)posX, (float)posY,
                                         (float)rectWidth, (float)rectHeight});
        EndDrawing();
    }

    else if (currentScreen == SCREEN_SHOP) {
        if (!shopOffersInitialized) {
            for (int i = 0; i < MAX_DATABASE_CARDS; i++) {
                shopCardPurchased[i] = false;
            }
            const int offerCount =
                randomizeShopOffers(cardDatabaseCount, shopCardPurchased,
                                    shopOfferIndices, shopOfferPurchased);
            shopOffersInitialized = true;
            shopRefreshCount = 0;
            shopkeeperExpression = 0;
            snprintf(shopDialogue, sizeof(shopDialogue),
                     "Hover over a card to view its description.");
            snprintf(shopMessage, sizeof(shopMessage), "%s",
                     offerCount > 0 ? "Choose a card to buy."
                                    : "No cards available for sale.");
        }

        BeginDrawing();
        ClearBackground(DARKBLUE);
        DrawTexture(assets.shopBackground, 0, 0, WHITE);

        DrawSoulPointCounter(assets.spIcon, mc.sp,
                             (Rectangle){0.0f, 0.0f,
                                         (float)screenWidth, (float)screenHeight});
        DrawCenteredText((Rectangle){570.0f, 54.0f, 660.0f, 44.0f},
                         "DAO-CHI'S SHOP", 34, WHITE);

        const float shopCardWidth = 180.0f;
        const float shopCardHeight =
            shopCardWidth * (float)assets.battleCardBackgrounds[0].height /
            (float)assets.battleCardBackgrounds[0].width;
        const float shopCardGap = 18.0f;
        const float shopCardsWidth =
            SHOP_OFFER_COUNT * shopCardWidth +
            (SHOP_OFFER_COUNT - 1) * shopCardGap;
        const float shopCardStartX = screenWidth - 24.0f - shopCardsWidth;
        const float shopCardY = 142.0f;
        const Vector2 mousePosition = GetMousePosition();
        const Card *hoveredShopCard = NULL;

        for (int i = 0; i < SHOP_OFFER_COUNT; i++) {
            const Rectangle cardBounds = {
                shopCardStartX + i * (shopCardWidth + shopCardGap),
                shopCardY, shopCardWidth, shopCardHeight
            };
            const int databaseIndex = shopOfferIndices[i];
            if (databaseIndex < 0 || databaseIndex >= cardDatabaseCount) {
                DrawRectangleRec(cardBounds, Fade(DARKGRAY, 0.8f));
                DrawCenteredText(cardBounds, "No card available", 16, WHITE);
                continue;
            }

            const Card *card = &cardDatabase[databaseIndex];
            if (CheckCollisionPointRec(mousePosition, cardBounds)) {
                hoveredShopCard = card;
            }
            const int rarityIndex =
                card->rarity >= 1 && card->rarity <= CARD_RARITY_COUNT
                    ? card->rarity - 1
                    : 0;
            const Texture2D cardBackground =
                assets.battleCardBackgrounds[rarityIndex];
            const Rectangle cardSource = {
                0.0f, 0.0f, (float)cardBackground.width,
                (float)cardBackground.height
            };
            DrawTexturePro(cardBackground, cardSource, cardBounds,
                           (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
            draw_wrapped_centered_text(
                (Rectangle){cardBounds.x + 10.0f, cardBounds.y + 148.0f,
                            cardBounds.width - 20.0f, 48.0f},
                card->name, 17, WHITE);
            draw_rarity_stars(
                assets.rarityStarFont,
                (Rectangle){cardBounds.x + 12.0f, cardBounds.y + 198.0f,
                            cardBounds.width - 24.0f, 24.0f},
                card->rarity);

            const Rectangle buyButton = {
                cardBounds.x, cardBounds.y + cardBounds.height + 8.0f,
                cardBounds.width, 44.0f
            };
            if (shopOfferPurchased[i]) {
                DrawButton(buyButton, "SOLD", 18, DARKGRAY, DARKGRAY,
                           DARKGRAY, LIGHTGRAY);
            } else if (DrawButton(
                           buyButton, TextFormat("BUY - %d SP", card->price),
                           17, DARKGRAY, GRAY, LIGHTGRAY, WHITE)) {
                if (card->price < 0) {
                    snprintf(shopMessage, sizeof(shopMessage),
                             "This card has an invalid price.");
                } else if (mc.sp < card->price) {
                    snprintf(shopMessage, sizeof(shopMessage),
                             "Not enough SP for %s.", card->name);
                } else if (playerMasterDeck.count >= MAX_DECK) {
                    snprintf(shopMessage, sizeof(shopMessage),
                             "Your deck is full.");
                } else {
                    mc.sp -= card->price;
                    playerMasterDeck.card[playerMasterDeck.count++] = *card;
                    shopOfferPurchased[i] = true;
                    shopCardPurchased[databaseIndex] = true;
                    shopkeeperExpression = rand() % 4 == 0 ? 5 : 1;
                    snprintf(shopDialogue, sizeof(shopDialogue),
                             "Thank you for your patronage! UwU");
                    snprintf(shopMessage, sizeof(shopMessage),
                             "Purchased %s.", card->name);
                }
            }
        }

        const int shopkeeperFrame =
            hoveredShopCard != NULL ? 2 : shopkeeperExpression;
        const Rectangle shopkeeperSource = {
            (shopkeeperFrame % 2) * (assets.shopkeeper.width / 2.0f),
            (shopkeeperFrame / 2) * (assets.shopkeeper.height / 3.0f),
            assets.shopkeeper.width / 2.0f,
            assets.shopkeeper.height / 3.0f
        };
        const float shopkeeperHeight = screenHeight * 0.82f;
        const Rectangle shopkeeperBounds = {
            16.0f, screenHeight - shopkeeperHeight - 4.0f,
            shopkeeperHeight * shopkeeperSource.width /
                shopkeeperSource.height,
            shopkeeperHeight
        };
        DrawTexturePro(assets.shopkeeper, shopkeeperSource, shopkeeperBounds,
                       (Vector2){0.0f, 0.0f}, 0.0f, WHITE);

        const Rectangle descriptionBounds = {
            635.0f, 448.0f, 610.0f, 64.0f
        };
        DrawRectangleRec(descriptionBounds, Fade(BLACK, 0.72f));
        DrawRectangleLinesEx(descriptionBounds, 2.0f, LIGHTGRAY);
        if (hoveredShopCard != NULL) {
            draw_wrapped_centered_text(
                (Rectangle){descriptionBounds.x + 12.0f,
                            descriptionBounds.y + 6.0f,
                            descriptionBounds.width - 24.0f,
                            descriptionBounds.height - 12.0f},
                card_description(hoveredShopCard), 14, WHITE);
        } else {
            DrawCenteredText(descriptionBounds, shopDialogue, 14, LIGHTGRAY);
        }

        const int refreshCost = SHOP_REFRESH_COST * (shopRefreshCount + 1);
        const Rectangle refreshButton = {
            840.0f, 530.0f, 260.0f, 48.0f
        };
        if (DrawButton(refreshButton,
                       TextFormat("Refresh - %d SP", refreshCost),
                       20, DARKGRAY, GRAY, LIGHTGRAY, WHITE)) {
            if (mc.sp < refreshCost) {
                snprintf(shopMessage, sizeof(shopMessage),
                         "Not enough SP to refresh.");
            } else {
                const int offerCount =
                    randomizeShopOffers(cardDatabaseCount, shopCardPurchased,
                                        shopOfferIndices, shopOfferPurchased);
                if (offerCount == 0) {
                    snprintf(shopMessage, sizeof(shopMessage),
                             "No unpurchased cards remain.");
                } else {
                    mc.sp -= refreshCost;
                    shopRefreshCount++;
                    snprintf(shopDialogue, sizeof(shopDialogue),
                             "Hover over a card to view its description.");
                    snprintf(shopMessage, sizeof(shopMessage),
                             "Stock refreshed for %d SP.", refreshCost);
                }
            }
        }
        DrawCenteredText((Rectangle){610.0f, 584.0f, 650.0f, 32.0f},
                         shopMessage, 16, WHITE);

        const Rectangle leaveShopButton = {
            screenWidth - 190.0f, screenHeight - 66.0f, 170.0f, 48.0f
        };
        if (DrawButton(leaveShopButton, "Leave Shop", 20, DARKGRAY, GRAY,
                       LIGHTGRAY, WHITE)) {
            completeCurrentTile(selectedMapTile, &mc, areaMap,
                                &mapProgression, &mapLane);
            shopOffersInitialized = false;
            shopRefreshCount = 0;
            currentScreen = SCREEN_MAP;
        }
        EndDrawing();
    }

    else if (currentScreen == SCREEN_GAMEPLAY ||
             currentScreen == SCREEN_CAMP || currentScreen == SCREEN_EVENT) {
        BeginDrawing();
        ClearBackground(DARKBLUE);

        DrawCenteredText((Rectangle){0.0f, 220.0f, (float)screenWidth, 60.0f},
                         mapTileLabel(selectedMapTile), 40, WHITE);

        Rectangle continueButton = {screenWidth / 2.0f - 120.0f,
                                    screenHeight - 110.0f, 240.0f, 64.0f};
        if (DrawButton(continueButton, "Continue", 28, DARKGRAY, GRAY, LIGHTGRAY, WHITE)) {
            completeCurrentTile(selectedMapTile, &mc, areaMap, &mapProgression, &mapLane);
            currentScreen = SCREEN_MAP;
        }

        DrawSoulPointCounter(assets.spIcon, mc.sp,
                             (Rectangle){0.0f, 0.0f,
                                         (float)screenWidth, (float)screenHeight});
        EndDrawing();
    }
    
    
    
    }
    //added by marvinn 12/09/26 20:00pm
    // this is the cleanup code that unloads the music tracks and closes the audio device and window
    // what each line does:
    // 1. Loops through the music tracks and unload them if they are valid
    // 2. Closes the audio device
    // 3. Unloads the game assets
    // 4. Closes the window
    for (int i = 0; i < 4; i++) {
         if (IsMusicValid(tracks[i])) {
            UnloadMusicStream(tracks[i]);
         }
     }
     CloseAudioDevice();
     UnloadGameAssets(&assets);
     CloseWindow();

    return 0;
}
