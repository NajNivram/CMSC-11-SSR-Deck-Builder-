#include "raylib.h"
#include "../Include/assets.h"
#include "../Include/tween.h"
#include "../Include/UI.h"
#include "../Include/structs.h"
#include "../Include/database.h"
#include "../Include/deck.h"
#include "../Include/combat.h"
#include "../Include/map.h"
#include <time.h>

#define MAX_DATABASE_CARDS 500 // new safety limit for our card array CUZ CYAN HUMOROUSLY SAID 500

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
    Card cardDatabase[MAX_DATABASE_CARDS];
    loadCardDatabase(cardDatabase, "Assets/cards.csv");

    // for the deckkkkkkkkkkkkkkk of the player, we initialize it with the starting cards from the database/csv file heh
    Deck playerMasterDeck;
    initializeStartingDeck(&playerMasterDeck, cardDatabase, MAX_DATABASE_CARDS);

    //hero stuff
    MC mc = {0};
    strcpy(mc.player.name, "guy");
    mc.player.max_hp = 50;
    mc.player.current_hp = 40;

    // camp screen state
    const int CAMP_HEAL_SP_COST = 20;
    const int CAMP_HEAL_MIN = 10;
    const int CAMP_HEAL_MAX = 20;
    const int CAMP_AREA_DECK_LIMIT = 20;
    char campStatusMsg[128] = "Rest by the fire. Choose an action.";

    //buttons
    Rectangle PlayBtn = { 1000, 450, 200, 60 };
    Rectangle ExitBtn = { 1000, 550, 200, 60 };

    //drawing positions
    int rectWidth = screenWidth;
    int rectHeight = screenHeight / 2;
    int posX = (GetScreenWidth() - rectWidth) / 2;   // Horizontal center
    int posY = rectHeight;

    Vector2 HeroPosition = { 1.0f , 110.0f };
    
    GameAssets assets = {0};
    if (!LoadGameAssets(&assets)) {
        CloseWindow();
        return 1;
    }

    const Rectangle squareTileSource = {0.0f, 0.0f, 320.0f, 320.0f};
    const Rectangle panelTileSource = {0.0f, 330.0f, 320.0f, 710.0f};
    const Rectangle currentLocationIconSource = {3.0f, 13.0f, 253.0f, 252.0f};
    const Rectangle heroSource = {181.0f, 98.0f, 576.0f, 505.0f};
    const Rectangle enemySpriteSources[5] = {
        {29.0f, 119.0f, 695.0f, 422.0f},
        {153.0f, 147.0f, 624.0f, 510.0f},
        {135.0f, 206.0f, 1038.0f, 578.0f},
        {583.0f, 122.0f, 740.0f, 724.0f},
        {110.0f, 182.0f, 515.0f, 395.0f}
    };
    const char *enemyNames[5] = {"Scuttlebug", "Spirr", "Manti", "Gein", "Danger"};
    const int enemyMaxHealth[5] = {10, 15, 20, 30, 35};
    const char *battleCardNames[4] = {"Forward Slash", "Deep Cut", "Heal", "Block"};
    const BattleCardType battleCardTypes[4] = {
        BATTLE_CARD_FORWARD_SLASH, BATTLE_CARD_DEEP_CUT,
        BATTLE_CARD_HEAL, BATTLE_CARD_BLOCK
    };

    const float heroScale = 0.5f;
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
    int currentEnemyIndex = -1;
    Fighter enemy = {0};
    enemy.max_hp = 35;
    enemy.current_hp = enemy.max_hp;
    BattleCardType battleSlotCards[BOARD_SLOTS] = {
        BATTLE_CARD_EMPTY, BATTLE_CARD_EMPTY, BATTLE_CARD_EMPTY, BATTLE_CARD_EMPTY
    };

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
            currentScreen = SCREEN_MAP;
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
                    if (currentScreen == SCREEN_CAMP) {
                        TextCopy(campStatusMsg, "Rest by the fire. Choose an action.");
                    } else if (currentScreen == SCREEN_BATTLE) {
                        currentEnemyIndex = rand() % 5;
                        strcpy(enemy.name, enemyNames[currentEnemyIndex]);
                        enemy.max_hp = enemyMaxHealth[currentEnemyIndex];
                        enemy.current_hp = enemy.max_hp;
                        enemy.shield = 0;
                        enemy.active_buff = (BuffEffect){STATUS_NONE, BUFF_NONE, 0, 0};
                        enemy.active_debuff = (DebuffEffect){STATUS_NONE, DEBUFF_NONE, 0, 0};
                        mc.player.shield = 0;
                    }
                } else if (bottomSelectable && IsMouseButtonReleased(MOUSE_BUTTON_LEFT) &&
                           CheckCollisionPointRec(mousePosition, bottomBounds)) {
                    mapLane = 1;
                    currentMapLane = 1;
                    selectedMapTile = areaMap[i].bottom;
                    currentScreen = mapTileScreen(selectedMapTile);
                    if (currentScreen == SCREEN_CAMP) {
                        TextCopy(campStatusMsg, "Rest by the fire. Choose an action.");
                    } else if (currentScreen == SCREEN_BATTLE) {
                        currentEnemyIndex = rand() % 5;
                        strcpy(enemy.name, enemyNames[currentEnemyIndex]);
                        enemy.max_hp = enemyMaxHealth[currentEnemyIndex];
                        enemy.current_hp = enemy.max_hp;
                        enemy.shield = 0;
                        enemy.active_buff = (BuffEffect){STATUS_NONE, BUFF_NONE, 0, 0};
                        enemy.active_debuff = (DebuffEffect){STATUS_NONE, DEBUFF_NONE, 0, 0};
                        mc.player.shield = 0;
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
                    if (currentScreen == SCREEN_CAMP) {
                        TextCopy(campStatusMsg, "Rest by the fire. Choose an action.");
                    } else if (currentScreen == SCREEN_BATTLE) {
                        currentEnemyIndex = rand() % 5;
                        strcpy(enemy.name, enemyNames[currentEnemyIndex]);
                        enemy.max_hp = enemyMaxHealth[currentEnemyIndex];
                        enemy.current_hp = enemy.max_hp;
                        enemy.shield = 0;
                        enemy.active_buff = (BuffEffect){STATUS_NONE, BUFF_NONE, 0, 0};
                        enemy.active_debuff = (DebuffEffect){STATUS_NONE, DEBUFF_NONE, 0, 0};
                        mc.player.shield = 0;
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
        BeginDrawing();
        ClearBackground(BLANK);

        DrawRectangle(posX, posY, rectWidth, rectHeight, DARKBLUE);
        DrawTextureEx(assets.forestBackground, forestBackgroundPosition, 0.0f, 1.0f, WHITE);
        DrawTextureEx(assets.forestFloor, forestFloorPosition, 0.0f, 1.0f, WHITE);
        DrawTexturePro(assets.hero, heroSource, heroBounds, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);

        if (currentEnemyIndex >= 0) {
            const Rectangle enemySource = enemySpriteSources[currentEnemyIndex];
            float enemyScale = 270.0f / enemySource.height;
            if (currentEnemyIndex == 0) {
                enemyScale /= 3.0f;
            } else if (currentEnemyIndex == 2) {
                enemyScale /= 1.3f;
            } else {
                enemyScale /= 1.5f;
            }
            const float enemyWidth = enemySource.width * enemyScale;
            const float enemyHeight = enemySource.height * enemyScale;
            const float floorY = forestFloorPosition.y + forestFloorVisibleTop;
            const Rectangle enemyBounds = {
                screenWidth - enemyWidth - 70.0f,
                floorY - enemyHeight,
                enemyWidth,
                enemyHeight
            };
            DrawTexturePro(assets.enemySprites[currentEnemyIndex], enemySource, enemyBounds,
                           (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
            const Rectangle enemyHealthBar = {
                screenWidth - 400.0f, 24.0f, 360.0f, 32.0f
            };
            DrawHealthBar(enemyHealthBar, enemy.name, enemy.current_hp,
                          enemy.max_hp, enemy.shield, RED);
            DrawStatusIndicators(enemyHealthBar, &enemy);
        }

        const Rectangle playerHealthBar = {32.0f, 24.0f, 360.0f, 32.0f};
        DrawHealthBar(playerHealthBar, "Kurokami", mc.player.current_hp,
                      mc.player.max_hp, mc.player.shield, GREEN);
        DrawStatusIndicators(playerHealthBar, &mc.player);

        const int slotWidth = 92;
        const int slotHeight = 120;
        const int slotGap = 16;
        const int slotsWidth = BOARD_SLOTS * slotWidth + (BOARD_SLOTS - 1) * slotGap;
        const int slotStartX = posX + (rectWidth - slotsWidth) / 2;
        const int slotY = posY - slotHeight / 2;
        for (int i = 0; i < BOARD_SLOTS; i++) {
            const Rectangle slotBounds = {
                (float)(slotStartX + i * (slotWidth + slotGap)),
                (float)slotY,
                (float)slotWidth,
                (float)slotHeight
            };
            if (battleSlotCards[i] >= 0) {
                const Rectangle cardSource = {
                    0.0f, 0.0f, (float)assets.battleCardBackground.width,
                    (float)assets.battleCardBackground.height
                };
                DrawTexturePro(assets.battleCardBackground, cardSource, slotBounds,
                               (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
                DrawCenteredText(slotBounds, battleCardNames[battleSlotCards[i]], 11, WHITE);
            } else {
                DrawRectangleRec(slotBounds, Fade(DARKBLUE, 0.35f));
                DrawRectangleLinesEx(slotBounds, 2.0f, LIGHTGRAY);
            }
        }

        const int choiceCardHeight = 128;
        const int choiceCardGap = 12;
        const float choiceCardWidth = choiceCardHeight *
                                      (float)assets.battleCardBackground.width /
                                      (float)assets.battleCardBackground.height;
        const float choiceCardsWidth = 4 * choiceCardWidth + 3 * choiceCardGap;
        const float choiceCardsStartX = (screenWidth - choiceCardsWidth) / 2.0f;
        const float choiceCardsY = screenHeight - choiceCardHeight - 16.0f;
        const Rectangle cardSource = {
            0.0f, 0.0f, (float)assets.battleCardBackground.width,
            (float)assets.battleCardBackground.height
        };
        const Vector2 mousePosition = GetMousePosition();
        for (int cardIndex = 0; cardIndex < 4; cardIndex++) {
            const Rectangle cardBounds = {
                choiceCardsStartX + cardIndex * (choiceCardWidth + choiceCardGap),
                choiceCardsY,
                choiceCardWidth,
                (float)choiceCardHeight
            };
            const bool hovered = CheckCollisionPointRec(mousePosition, cardBounds);
            DrawTexturePro(assets.battleCardBackground, cardSource, cardBounds,
                           (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
            DrawCenteredText(cardBounds, battleCardNames[cardIndex], 11, WHITE);
            if (hovered) {
                DrawRectangleLinesEx(cardBounds, 2.0f, GOLD);
            }

            if (hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                for (int slot = 0; slot < BOARD_SLOTS; slot++) {
                    if (battleSlotCards[slot] == BATTLE_CARD_EMPTY) {
                        battleSlotCards[slot] = battleCardTypes[cardIndex];
                        break;
                    }
                }
            }
        }

        const int arrowButtonSize = 64;
        const Rectangle arrowButtonBounds = {
            (float)(slotStartX + slotsWidth + 18),
            (float)(slotY + (slotHeight - arrowButtonSize) / 2),
            (float)arrowButtonSize,
            (float)arrowButtonSize
        };
        const bool arrowHovered = CheckCollisionPointRec(mousePosition, arrowButtonBounds);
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
        if (arrowHovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            resolveQuickBattleTurn(&mc, &enemy, battleSlotCards);
            for (int slot = 0; slot < BOARD_SLOTS; slot++) {
                battleSlotCards[slot] = BATTLE_CARD_EMPTY;
            }
            if (enemy.current_hp <= 0) {
                completeCurrentTile(selectedMapTile, &mc, areaMap,
                                    &mapProgression, &mapLane);
                currentScreen = SCREEN_MAP;
            }
        }

        Rectangle nextTileButton = {screenWidth - 242.0f, screenHeight - 76.0f,
                                    210.0f, 56.0f};
        if (DrawButton(nextTileButton, "Continue", 22, DARKGRAY, GRAY,
                       LIGHTGRAY, WHITE)) {
            for (int slot = 0; slot < BOARD_SLOTS; slot++) {
                battleSlotCards[slot] = BATTLE_CARD_EMPTY;
            }
            completeCurrentTile(selectedMapTile, &mc, areaMap, &mapProgression, &mapLane);
            currentScreen = SCREEN_MAP;
        }

        DrawSoulPointCounter(assets.spIcon, mc.sp,
                             (Rectangle){(float)posX, (float)posY,
                                         (float)rectWidth, (float)rectHeight});
        EndDrawing();
    }

    // added by marvinn 12/10/26 3:00amish?
    // this is the camp screen where the player can heal or exile cards
    // basically, the player can spend SP to heal or exile cards, and the screen will display the current HP and deck count
    else if (currentScreen == SCREEN_CAMP) {
        BeginDrawing();
        ClearBackground(DARKBLUE);

        DrawCenteredText((Rectangle){0.0f, 40.0f, (float)screenWidth, 50.0f},
                         "CAMP", 38, WHITE);
        DrawCenteredText((Rectangle){0.0f, 100.0f, (float)screenWidth, 34.0f},
                         TextFormat("HP: %d/%d   |   Deck: %d/%d",
                                    mc.player.current_hp, mc.player.max_hp,
                                    playerMasterDeck.count, CAMP_AREA_DECK_LIMIT),
                         22, LIGHTGRAY);
        DrawCenteredText((Rectangle){0.0f, 145.0f, (float)screenWidth, 34.0f},
                         campStatusMsg, 20, GOLD);

        const float btnW = 340.0f;
        const float btnH = 56.0f;
        const float btnX = (screenWidth - btnW) * 0.5f;

        Rectangle exileBtn = {btnX, 220.0f, btnW, btnH};
        Rectangle healBtn  = {btnX, 295.0f, btnW, btnH};
        Rectangle leaveBtn = {btnX, 370.0f, btnW, btnH};

        // 1. Exile button (no-op placeholder as requested)
        if (DrawButton(exileBtn, "Exile Card", 24, DARKGRAY, GRAY, LIGHTGRAY, WHITE)) {
            // intentionally does nothing for now
        }

        // 2. Spend SP for random heal
        if (DrawButton(healBtn,
                       TextFormat("Heal (%d-%d HP, %d SP)", CAMP_HEAL_MIN, CAMP_HEAL_MAX, CAMP_HEAL_SP_COST),
                       22, DARKGRAY, GRAY, LIGHTGRAY, WHITE)) {
            if (mc.player.current_hp >= mc.player.max_hp) {
                TextCopy(campStatusMsg, "HP is already full.");
            } else if (mc.sp < CAMP_HEAL_SP_COST) {
                TextCopy(campStatusMsg, "Not enough Soul Points.");
            } else {
                int rolledHeal = CAMP_HEAL_MIN + (rand() % (CAMP_HEAL_MAX - CAMP_HEAL_MIN + 1));
                int prevHp = mc.player.current_hp;
                if (campHealWithSP(&mc, CAMP_HEAL_SP_COST, rolledHeal)) {
                    TextCopy(campStatusMsg, TextFormat("Healed +%d HP for %d SP.",
                                                       mc.player.current_hp - prevHp,
                                                       CAMP_HEAL_SP_COST));
                }
            }
        }

        // 3. Leave camp (only allowed within area deck limit)
        if (DrawButton(leaveBtn, "Leave Camp", 24, DARKGRAY, GRAY, LIGHTGRAY, WHITE)) {
            if (canLeaveCamp(&playerMasterDeck, CAMP_AREA_DECK_LIMIT)) {
                TextCopy(campStatusMsg, "Rest by the fire. Choose an action.");
                completeCurrentTile(MAP_TILE_CAMP, &mc, areaMap, &mapProgression, &mapLane);
                currentScreen = SCREEN_MAP;
            } else {
                TextCopy(campStatusMsg, TextFormat("Deck (%d) exceeds limit (%d)!",
                                                   playerMasterDeck.count, CAMP_AREA_DECK_LIMIT));
            }
        }

        DrawSoulPointCounter(assets.spIcon, mc.sp,
                             (Rectangle){0.0f, 0.0f,
                                         (float)screenWidth, (float)screenHeight});
        EndDrawing();
    }

    else if (currentScreen == SCREEN_GAMEPLAY || currentScreen == SCREEN_SHOP ||
             currentScreen == SCREEN_EVENT) {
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