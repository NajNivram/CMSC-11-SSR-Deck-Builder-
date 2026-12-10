#include "../Include/special_tiles.h"
#include "../Include/UI.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static bool special_tiles_context_is_valid(const SpecialTilesContext *context)
{
    if (context == NULL || context->assets == NULL ||
        context->cardDatabase == NULL || context->mc == NULL ||
        context->playerMasterDeck == NULL || context->state == NULL ||
        context->areaMap == NULL || context->selectedMapTile == NULL ||
        context->mapProgression == NULL || context->mapLane == NULL ||
        context->currentScreen == NULL) {
        TraceLog(LOG_ERROR, "Special tile screen received an invalid context.");
        return false;
    }

    return true;
}

static int randomize_shop_offers(int cardDatabaseCount,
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

static void lose_player_health(MC *mc, int amount)
{
    if (amount <= 0) return;
    mc->player.current_hp =
        mc->player.current_hp > amount ? mc->player.current_hp - amount : 0;
}

void draw_shop_screen(SpecialTilesContext *context)
{
    if (!special_tiles_context_is_valid(context)) return;

    GameAssets *assets = context->assets;
    MC *mc = context->mc;
    Deck *playerMasterDeck = context->playerMasterDeck;
    SpecialTilesState *state = context->state;
    const int screenWidth = context->screenWidth;
    const int screenHeight = context->screenHeight;
    const int cardDatabaseCount = context->cardDatabaseCount;

    if (!state->shopOffersInitialized) {
        for (int i = 0; i < MAX_DATABASE_CARDS; i++) {
            state->shopCardPurchased[i] = false;
        }
        const int offerCount =
            randomize_shop_offers(cardDatabaseCount, state->shopCardPurchased,
                                state->shopOfferIndices,
                                state->shopOfferPurchased);
        state->shopOffersInitialized = true;
        state->shopRefreshCount = 0;
        state->shopkeeperExpression = 0;
        snprintf(state->shopDialogue, sizeof(state->shopDialogue),
                 "Hover over a card to view its description.");
        snprintf(state->shopMessage, sizeof(state->shopMessage), "%s",
                 offerCount > 0 ? "Choose a card to buy."
                                : "No cards available for sale.");
    }

    BeginDrawing();
    ClearBackground(DARKBLUE);
    DrawTexture(assets->shopBackground, 0, 0, WHITE);
    draw_soul_point_counter(assets->spIcon, mc->sp,
                         (Rectangle){0.0f, 0.0f, (float)screenWidth,
                                     (float)screenHeight});
    draw_centered_text((Rectangle){570.0f, 54.0f, 660.0f, 44.0f},
                     "DAO-CHI'S SHOP", 34, WHITE);

    const float shopCardWidth = 180.0f;
    const float shopCardHeight =
        shopCardWidth * (float)assets->battleCardBackgrounds[0].height /
        (float)assets->battleCardBackgrounds[0].width;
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
        const int databaseIndex = state->shopOfferIndices[i];
        if (databaseIndex < 0 || databaseIndex >= cardDatabaseCount) {
            DrawRectangleRec(cardBounds, Fade(DARKGRAY, 0.8f));
            draw_centered_text(cardBounds, "No card available", 16, WHITE);
            continue;
        }

        const Card *card = &context->cardDatabase[databaseIndex];
        if (CheckCollisionPointRec(mousePosition, cardBounds)) {
            hoveredShopCard = card;
        }
        const int rarityIndex =
            card->rarity >= 1 && card->rarity <= CARD_RARITY_COUNT
                ? card->rarity - 1
                : 0;
        const Texture2D cardBackground =
            assets->battleCardBackgrounds[rarityIndex];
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
            assets->rarityStarFont,
            (Rectangle){cardBounds.x + 12.0f, cardBounds.y + 198.0f,
                        cardBounds.width - 24.0f, 24.0f},
            card->rarity);

        const Rectangle buyButton = {
            cardBounds.x, cardBounds.y + cardBounds.height + 8.0f,
            cardBounds.width, 44.0f
        };
        if (state->shopOfferPurchased[i]) {
            draw_button(buyButton, "SOLD", 18, DARKGRAY, DARKGRAY,
                       DARKGRAY, LIGHTGRAY);
        } else if (draw_button(
                       buyButton, TextFormat("BUY - %d SP", card->price),
                       17, DARKGRAY, GRAY, LIGHTGRAY, WHITE)) {
            if (card->price < 0) {
                snprintf(state->shopMessage, sizeof(state->shopMessage),
                         "This card has an invalid price.");
            } else if (mc->sp < card->price) {
                snprintf(state->shopMessage, sizeof(state->shopMessage),
                         "Not enough SP for %s.", card->name);
            } else if (playerMasterDeck->count >= MAX_DECK) {
                snprintf(state->shopMessage, sizeof(state->shopMessage),
                         "Your deck is full.");
            } else {
                mc->sp -= card->price;
                playerMasterDeck->card[playerMasterDeck->count++] = *card;
                state->shopOfferPurchased[i] = true;
                state->shopCardPurchased[databaseIndex] = true;
                state->shopkeeperExpression =
                    rand() % 4 == 0 ? 5 : 1;
                snprintf(state->shopDialogue, sizeof(state->shopDialogue),
                         "Thank you for your patronage! UwU");
                snprintf(state->shopMessage, sizeof(state->shopMessage),
                         "Purchased %s.", card->name);
            }
        }
    }

    const int shopkeeperFrame =
        hoveredShopCard != NULL ? 2 : state->shopkeeperExpression;
    const Rectangle shopkeeperSource = {
        (shopkeeperFrame % 2) * (assets->shopkeeper.width / 2.0f),
        (shopkeeperFrame / 2) * (assets->shopkeeper.height / 3.0f),
        assets->shopkeeper.width / 2.0f,
        assets->shopkeeper.height / 3.0f
    };
    const float shopkeeperHeight = screenHeight * 0.82f;
    const Rectangle shopkeeperBounds = {
        16.0f, screenHeight - shopkeeperHeight - 4.0f,
        shopkeeperHeight * shopkeeperSource.width /
            shopkeeperSource.height,
        shopkeeperHeight
    };
    DrawTexturePro(assets->shopkeeper, shopkeeperSource, shopkeeperBounds,
                   (Vector2){0.0f, 0.0f}, 0.0f, WHITE);

    const Rectangle descriptionBounds = {635.0f, 448.0f, 610.0f, 64.0f};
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
        draw_centered_text(descriptionBounds, state->shopDialogue, 14,
                         LIGHTGRAY);
    }

    const int refreshCost = SHOP_REFRESH_COST * (state->shopRefreshCount + 1);
    const Rectangle refreshButton = {840.0f, 530.0f, 260.0f, 48.0f};
    if (draw_button(refreshButton,
                   TextFormat("Refresh - %d SP", refreshCost),
                   20, DARKGRAY, GRAY, LIGHTGRAY, WHITE)) {
        if (mc->sp < refreshCost) {
            snprintf(state->shopMessage, sizeof(state->shopMessage),
                     "Not enough SP to refresh.");
        } else {
            const int offerCount =
                randomize_shop_offers(cardDatabaseCount,
                                    state->shopCardPurchased,
                                    state->shopOfferIndices,
                                    state->shopOfferPurchased);
            if (offerCount == 0) {
                snprintf(state->shopMessage, sizeof(state->shopMessage),
                         "No unpurchased cards remain.");
            } else {
                mc->sp -= refreshCost;
                state->shopRefreshCount++;
                snprintf(state->shopDialogue, sizeof(state->shopDialogue),
                         "Hover over a card to view its description.");
                snprintf(state->shopMessage, sizeof(state->shopMessage),
                         "Stock refreshed for %d SP.", refreshCost);
            }
        }
    }
    draw_centered_text((Rectangle){610.0f, 584.0f, 650.0f, 32.0f},
                     state->shopMessage, 16, WHITE);

    const Rectangle leaveShopButton = {
        screenWidth - 190.0f, screenHeight - 66.0f, 170.0f, 48.0f
    };
    if (draw_button(leaveShopButton, "Leave Shop", 20, DARKGRAY, GRAY,
                   LIGHTGRAY, WHITE)) {
        complete_current_tile(*context->selectedMapTile, mc,
                            context->areaMap, context->mapProgression,
                            context->mapLane);
        state->shopOffersInitialized = false;
        state->shopRefreshCount = 0;
        *context->currentScreen = SCREEN_MAP;
    }
    EndDrawing();
}

void draw_camp_screen(SpecialTilesContext *context)
{
    if (!special_tiles_context_is_valid(context)) return;

    const int screenWidth = context->screenWidth;
    const int screenHeight = context->screenHeight;
    MC *mc = context->mc;
    Deck *playerMasterDeck = context->playerMasterDeck;
    SpecialTilesState *state = context->state;
    int campSelectedCard = state->campSelectedCard;

    BeginDrawing();
    ClearBackground(DARKBLUE);
    draw_centered_text((Rectangle){0.0f, 35.0f, (float)screenWidth, 50.0f},
                     "CAMP", 38, WHITE);
    draw_centered_text((Rectangle){0.0f, 90.0f, (float)screenWidth, 34.0f},
                     TextFormat("HP: %d/%d   |   Deck: %d/%d",
                                mc->player.current_hp, mc->player.max_hp,
                                playerMasterDeck->count,
                                CAMP_AREA_DECK_LIMIT),
                     22, LIGHTGRAY);
    draw_centered_text((Rectangle){100.0f, 130.0f,
                                 (float)screenWidth - 200.0f, 36.0f},
                     state->campStatusMsg, 18, GOLD);

    const Rectangle cardBounds = {340.0f, 185.0f, 600.0f, 290.0f};
    const Card *selectedCampCard = NULL;
    if (playerMasterDeck->count > 0) {
        if (campSelectedCard >= playerMasterDeck->count) {
            campSelectedCard = playerMasterDeck->count - 1;
        }
        selectedCampCard = &playerMasterDeck->card[campSelectedCard];
    }
    const int campCardRarityIndex =
        selectedCampCard != NULL && selectedCampCard->rarity >= 1 &&
                selectedCampCard->rarity <= CARD_RARITY_COUNT
            ? selectedCampCard->rarity - 1
            : 0;
    const Texture2D campCardPanel =
        context->assets->cardDescriptionBackgrounds[campCardRarityIndex];
    const Rectangle campCardPanelSource = {
        0.0f, 0.0f, (float)campCardPanel.width,
        (float)campCardPanel.height
    };
    DrawTexturePro(campCardPanel, campCardPanelSource, cardBounds,
                   (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
    if (selectedCampCard != NULL) {
        draw_wrapped_centered_text(
            (Rectangle){cardBounds.x + 12.0f, cardBounds.y + 24.0f,
                        190.0f, cardBounds.height - 48.0f},
            selectedCampCard->name, 20, WHITE);
        draw_wrapped_centered_text(
            (Rectangle){cardBounds.x + 220.0f, cardBounds.y + 24.0f,
                        cardBounds.width - 238.0f,
                        cardBounds.height - 48.0f},
            card_description(selectedCampCard), 16, LIGHTGRAY);
        draw_centered_text((Rectangle){0.0f, 480.0f, (float)screenWidth, 24.0f},
                         TextFormat("Card %d of %d", campSelectedCard + 1,
                                    playerMasterDeck->count),
                         15, LIGHTGRAY);
    } else {
        draw_centered_text(cardBounds, "Your deck is empty.", 22, LIGHTGRAY);
    }

    const float buttonWidth = 180.0f;
    const float buttonHeight = 48.0f;
    const float buttonY = 515.0f;
    const float centerX = screenWidth * 0.5f;
    const Rectangle previousButton = {
        centerX - 285.0f, buttonY, buttonWidth, buttonHeight
    };
    const Rectangle nextButton = {
        centerX + 105.0f, buttonY, buttonWidth, buttonHeight
    };
    const Rectangle exileButton = {
        centerX - 90.0f, buttonY, buttonWidth, buttonHeight
    };
    if (draw_button(previousButton, "Previous Card", 18, DARKGRAY, GRAY,
                   LIGHTGRAY, WHITE) && playerMasterDeck->count > 0) {
        campSelectedCard =
            (campSelectedCard + playerMasterDeck->count - 1) %
            playerMasterDeck->count;
    }
    if (draw_button(nextButton, "Next Card", 18, DARKGRAY, GRAY,
                   LIGHTGRAY, WHITE) && playerMasterDeck->count > 0) {
        campSelectedCard = (campSelectedCard + 1) % playerMasterDeck->count;
    }
    if (draw_button(exileButton, "Exile Card", 18, DARKGRAY, GRAY,
                   LIGHTGRAY, WHITE)) {
        if (playerMasterDeck->count == 0) {
            snprintf(state->campStatusMsg, sizeof(state->campStatusMsg),
                     "There are no cards left to exile.");
        } else if (exile_card_from_master_deck(playerMasterDeck,
                                           campSelectedCard)) {
            if (campSelectedCard >= playerMasterDeck->count &&
                playerMasterDeck->count > 0) {
                campSelectedCard = playerMasterDeck->count - 1;
            }
            snprintf(state->campStatusMsg, sizeof(state->campStatusMsg),
                     "Card exiled from your deck.");
        }
    }

    const Rectangle healButton = {
        centerX - 300.0f, 590.0f, 280.0f, 52.0f
    };
    const Rectangle leaveButton = {
        centerX + 20.0f, 590.0f, 280.0f, 52.0f
    };
    if (draw_button(healButton,
                   TextFormat("Heal (%d-%d HP, %d SP)", CAMP_HEAL_MIN,
                              CAMP_HEAL_MAX, CAMP_HEAL_SP_COST),
                   18, DARKGRAY, GRAY, LIGHTGRAY, WHITE)) {
        if (mc->player.current_hp >= mc->player.max_hp) {
            snprintf(state->campStatusMsg, sizeof(state->campStatusMsg),
                     "HP is already full.");
        } else if (mc->sp < CAMP_HEAL_SP_COST) {
            snprintf(state->campStatusMsg, sizeof(state->campStatusMsg),
                     "Not enough Soul Points.");
        } else {
            const int rolledHeal =
                CAMP_HEAL_MIN + rand() % (CAMP_HEAL_MAX - CAMP_HEAL_MIN + 1);
            const int previousHp = mc->player.current_hp;
            if (camp_heal_with_sp(mc, CAMP_HEAL_SP_COST, rolledHeal)) {
                snprintf(state->campStatusMsg, sizeof(state->campStatusMsg),
                         "Healed +%d HP for %d SP.",
                         mc->player.current_hp - previousHp,
                         CAMP_HEAL_SP_COST);
            } else {
                snprintf(state->campStatusMsg, sizeof(state->campStatusMsg),
                         "Could not heal. Check your HP and SP.");
            }
        }
    }
    if (draw_button(leaveButton, "Leave Camp", 20, DARKGRAY, GRAY,
                   LIGHTGRAY, WHITE)) {
        if (can_leave_camp(playerMasterDeck, CAMP_AREA_DECK_LIMIT)) {
            snprintf(state->campStatusMsg, sizeof(state->campStatusMsg),
                     "Rest by the fire. Choose an action.");
            complete_current_tile(*context->selectedMapTile, mc,
                                context->areaMap, context->mapProgression,
                                context->mapLane);
            *context->currentScreen = SCREEN_MAP;
        } else {
            snprintf(state->campStatusMsg, sizeof(state->campStatusMsg),
                     "Deck (%d) exceeds limit (%d). Exile cards first.",
                     playerMasterDeck->count, CAMP_AREA_DECK_LIMIT);
        }
    }

    state->campSelectedCard = campSelectedCard;
    draw_soul_point_counter(context->assets->spIcon, mc->sp,
                         (Rectangle){0.0f, 0.0f, (float)screenWidth,
                                     (float)screenHeight});
    EndDrawing();
}

void draw_random_event_screen(SpecialTilesContext *context)
{
    if (!special_tiles_context_is_valid(context)) return;

    MC *mc = context->mc;
    RandomEventStage randomEventStage = context->state->randomEventStage;
    const int screenWidth = context->screenWidth;
    const int screenHeight = context->screenHeight;

    BeginDrawing();
    ClearBackground(DARKBLUE);
    const bool obeliskEvent =
        randomEventStage <= EVENT_OBELISK_LEAVE_FEAR;
    const char *eventTitle = obeliskEvent
                                 ? "THE OBELISK"
                                 : "THE FOREST FIGHTS BACK";
    const char *eventNarrative = "";
    switch (randomEventStage) {
        case EVENT_OBELISK_OPENING:
            eventNarrative =
                "As you walk through the primeval grass of the dense, eerie "
                "forest, faint glows from fireflies and flora catch your eye. "
                "Hacking through tangled grass and swampy mangrove roots, you "
                "find an obelisk in a clearing, decorated with recondite, "
                "rune-like scriptures. Though illegible, you can make out "
                "characters in the carvings. The structure has barely "
                "weathered despite the abundance of plants. Everything about "
                "it feels bizarre.";
            break;
        case EVENT_OBELISK_TURN_AWAY:
            eventNarrative =
                "Deciding not to investigate further, you shrug it off and "
                "continue on.";
            break;
        case EVENT_OBELISK_REVEAL:
            eventNarrative =
                "As you turn to leave, the same faint glow emits once more. "
                "You hear stone scraping behind you, then a laugh sends a "
                "chill down your spine.";
            break;
        case EVENT_OBELISK_ATTACK_DUST:
            eventNarrative =
                "Without another lapse of judgement, you swing behind you "
                "with a slash that should catch the stone structure. Nothing "
                "collides with your blade. As the wind subsides, a cloud of "
                "dust remains where the obelisk once stood.";
            break;
        case EVENT_OBELISK_ATTACK_SP:
            eventNarrative =
                "Your swing strikes stone and shatters the obelisk. Debris "
                "flies through the air as the glow scatters into colored "
                "trails whispering soft voices. Gained 25 Soul Points.";
            break;
        case EVENT_OBELISK_LOOK_BACK:
            eventNarrative =
                "The obelisk shatters into huge pieces of rock and stone. A "
                "chunk hits you in the chest. As you look up, a faint figure "
                "fades into the air. Lost 10 HP.";
            break;
        case EVENT_OBELISK_LEAVE_FEAR:
            eventNarrative =
                "A chill runs down your spine as you leave. You will start "
                "the next encounter with Fear 3.";
            break;
        case EVENT_VINES_OPENING:
            eventNarrative =
                "All of a sudden, the air feels thicker than usual. It seems "
                "dry, yet a thick fog forms. Your vision gets hazier as "
                "overgrown vines seize your arms. They wrap around your left "
                "arm tighter and tighter as you struggle to pull away.";
            break;
        case EVENT_VINES_CHOICES:
            eventNarrative =
                "The vines have a tight hold on your arm. How do you react?";
            break;
        case EVENT_VINES_POISONED:
            eventNarrative =
                "As you try to pull away, the vines shoot spikes and spew a "
                "poison that burns like acid. Your vision clouds as you "
                "stumble out of the mist. Lost 10 HP; start the next "
                "encounter with Poisoned 3.";
            break;
        case EVENT_VINES_FIRE:
            eventNarrative =
                "The vines will not come loose. With your vision hazy and "
                "your ears ringing, you light them with a fire striker. "
                "Embers flare and the vines recoil. You sling your arm back "
                "in shock. Lost 5 HP.";
            break;
        case EVENT_VINES_CUT:
            eventNarrative =
                "As you reach for your sword, more vines appear and some "
                "grow spikes. You slash through them but nick your arm. The "
                "vines fall and you scamper into the fog. Start the next "
                "encounter with Heavy Bleeding 2.";
            break;
    }

    draw_centered_text((Rectangle){0.0f, 58.0f, (float)screenWidth, 54.0f},
                     eventTitle, 32, WHITE);
    draw_wrapped_centered_text(
        (Rectangle){130.0f, 145.0f, (float)screenWidth - 260.0f, 330.0f},
        eventNarrative, 22, LIGHTGRAY);
    draw_centered_text((Rectangle){0.0f, 500.0f, (float)screenWidth, 30.0f},
                     TextFormat("HP: %d/%d   |   SP: %d",
                                mc->player.current_hp, mc->player.max_hp,
                                mc->sp),
                     18, GOLD);

    const float buttonY = 570.0f;
    if (randomEventStage == EVENT_OBELISK_OPENING) {
        const Rectangle continueButton = {
            screenWidth / 2.0f - 130.0f, buttonY, 260.0f, 58.0f
        };
        if (draw_button(continueButton, "Continue", 22, DARKGRAY, GRAY,
                       LIGHTGRAY, WHITE)) {
            randomEventStage = EVENT_OBELISK_TURN_AWAY;
        }
    } else if (randomEventStage == EVENT_OBELISK_TURN_AWAY) {
        const Rectangle leaveButton = {
            screenWidth / 2.0f - 130.0f, buttonY, 260.0f, 58.0f
        };
        if (draw_button(leaveButton, "Leave", 22, DARKGRAY, GRAY,
                       LIGHTGRAY, WHITE)) {
            randomEventStage = EVENT_OBELISK_REVEAL;
        }
    } else if (randomEventStage == EVENT_OBELISK_REVEAL) {
        const Rectangle attackButton = {220.0f, buttonY, 260.0f, 58.0f};
        const Rectangle lookBackButton = {510.0f, buttonY, 260.0f, 58.0f};
        const Rectangle leaveButton = {800.0f, buttonY, 260.0f, 58.0f};
        if (draw_button(attackButton, "Attack Blindly", 20, DARKGRAY, GRAY,
                       LIGHTGRAY, WHITE)) {
            if (rand() % 2 == 0) {
                randomEventStage = EVENT_OBELISK_ATTACK_DUST;
            } else {
                mc->sp += 25;
                randomEventStage = EVENT_OBELISK_ATTACK_SP;
            }
        }
        if (draw_button(lookBackButton, "Look Back", 20, DARKGRAY, GRAY,
                       LIGHTGRAY, WHITE)) {
            lose_player_health(mc, 10);
            randomEventStage = EVENT_OBELISK_LOOK_BACK;
        }
        if (draw_button(leaveButton, "Leave", 20, DARKGRAY, GRAY,
                       LIGHTGRAY, WHITE)) {
            mc->nextEncounterDebuff =
                (DebuffEffect){STATUS_DEBUFF, DEBUFF_FEAR, 3, 3};
            randomEventStage = EVENT_OBELISK_LEAVE_FEAR;
        }
    } else if (randomEventStage == EVENT_VINES_OPENING) {
        const Rectangle continueButton = {
            screenWidth / 2.0f - 130.0f, buttonY, 260.0f, 58.0f
        };
        if (draw_button(continueButton, "Continue", 22, DARKGRAY, GRAY,
                       LIGHTGRAY, WHITE)) {
            randomEventStage = EVENT_VINES_CHOICES;
        }
    } else if (randomEventStage == EVENT_VINES_CHOICES) {
        const Rectangle ripLooseButton = {320.0f, buttonY, 300.0f, 58.0f};
        const Rectangle cutButton = {660.0f, buttonY, 300.0f, 58.0f};
        if (draw_button(ripLooseButton, "Try to Rip It Loose", 20,
                       DARKGRAY, GRAY, LIGHTGRAY, WHITE)) {
            if (rand() % 2 == 0) {
                lose_player_health(mc, 10);
                mc->nextEncounterDebuff =
                    (DebuffEffect){STATUS_DEBUFF, DEBUFF_POISONED, 3, 3};
                randomEventStage = EVENT_VINES_POISONED;
            } else {
                lose_player_health(mc, 5);
                randomEventStage = EVENT_VINES_FIRE;
            }
        }
        if (draw_button(cutButton, "Cut Them Off", 20, DARKGRAY, GRAY,
                       LIGHTGRAY, WHITE)) {
            mc->nextEncounterDebuff =
                (DebuffEffect){STATUS_DEBUFF,
                               DEBUFF_HEAVY_BLEEDING, 2, 2};
            randomEventStage = EVENT_VINES_CUT;
        }
    } else {
        const Rectangle leaveButton = {
            screenWidth / 2.0f - 130.0f, buttonY, 260.0f, 58.0f
        };
        if (draw_button(leaveButton, "Leave", 22, DARKGRAY, GRAY,
                       LIGHTGRAY, WHITE)) {
            complete_current_tile(*context->selectedMapTile, mc,
                                context->areaMap, context->mapProgression,
                                context->mapLane);
            *context->currentScreen = SCREEN_MAP;
        }
    }

    context->state->randomEventStage = randomEventStage;
    draw_soul_point_counter(context->assets->spIcon, mc->sp,
                         (Rectangle){0.0f, 0.0f, (float)screenWidth,
                                     (float)screenHeight});
    EndDrawing();
}

void handle_shop(Deck *masterDeck, MC *mc)
{
    static int rerollCount = 0;
    const int rerollCost = rerollCount < 3 ? 0 : 5;
    (void)rerollCost;
    (void)mc;

    if (masterDeck == NULL || masterDeck->count <= 0 ||
        masterDeck->count > MAX_DECK) {
        return;
    }

    Card shopStock[2];
    for (int i = 0; i < 2; i++) {
        const int targetRarity = roll_card_rarity();
        int candidates[MAX_DECK];
        int candidateCount = 0;
        for (int cardIndex = 0; cardIndex < masterDeck->count; cardIndex++) {
            if (masterDeck->card[cardIndex].rarity == targetRarity) {
                candidates[candidateCount++] = cardIndex;
            }
        }
        if (candidateCount == 0) {
            for (int cardIndex = 0; cardIndex < masterDeck->count; cardIndex++) {
                candidates[candidateCount++] = cardIndex;
            }
        }
        shopStock[i] = masterDeck->card[candidates[rand() % candidateCount]];
    }
}

bool exile_card_from_master_deck(Deck *masterDeck, int cardIndex)
{
    if (masterDeck == NULL || masterDeck->count < 0 ||
        masterDeck->count > MAX_DECK || cardIndex < 0 ||
        cardIndex >= masterDeck->count) {
        return false;
    }

    for (int i = cardIndex; i < masterDeck->count - 1; i++) {
        masterDeck->card[i] = masterDeck->card[i + 1];
    }
    masterDeck->count--;
    masterDeck->card[masterDeck->count] = (Card){0};
    return true;
}

bool camp_heal_with_sp(MC *mc, int spCost, int healAmount)
{
    if (mc == NULL || spCost < 0 || healAmount <= 0 ||
        mc->player.max_hp <= 0 || mc->player.current_hp < 0 ||
        mc->player.current_hp >= mc->player.max_hp || mc->sp < spCost) {
        return false;
    }

    mc->sp -= spCost;
    const int missingHp = mc->player.max_hp - mc->player.current_hp;
    mc->player.current_hp += healAmount > missingHp ? missingHp : healAmount;
    return true;
}

bool can_leave_camp(const Deck *masterDeck, int areaDeckLimit)
{
    return masterDeck != NULL && masterDeck->count >= 0 &&
           masterDeck->count <= MAX_DECK && areaDeckLimit >= 0 &&
           masterDeck->count <= areaDeckLimit;
}

void handle_camp(Deck *masterDeck, MC *mc, int areaDeckLimit)
{
    (void)mc;
    if (masterDeck == NULL) return;

    if (!can_leave_camp(masterDeck, areaDeckLimit)) {
        TraceLog(LOG_WARNING,
                 "Camp exit blocked: deck exceeds the area's deck limit.");
    }
}

void resolve_tile_event(MapTileType tileType, MC *mc, Deck *masterDeck)
{
    switch (tileType) {
        case MAP_TILE_SHOP:
            handle_shop(masterDeck, mc);
            break;
        case MAP_TILE_CAMP:
            handle_camp(masterDeck, mc, CAMP_AREA_DECK_LIMIT);
            break;
        case MAP_TILE_EVENT:
            trigger_random_event(1, 1, mc, masterDeck);
            break;
        case MAP_TILE_START:
        case MAP_TILE_COMBAT:
        case MAP_TILE_ELITE:
        case MAP_TILE_MINIBOSS:
        case MAP_TILE_BOSS:
            break;
    }
}

void trigger_random_event(int eventID, int choiceIndex, MC *mc, Deck *masterDeck)
{
    (void)masterDeck;
    if (mc == NULL) return;

    if (eventID == 1 && choiceIndex == 1 &&
        mc->player.current_hp > 10) {
        mc->player.current_hp -= 10;
        mc->sp += 20;
    }
}
