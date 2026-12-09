#include "../Include/structs.h"
#include "../Include/cards.h"
#include "map.h"
#include <stdlib.h>
#include <time.h>

// starting here this handles map generation and navigation(like player movement and many more)

static MapTileType generateRandomTile(void) {
    const int roll = rand() % 100;
    if (roll < 60) return MAP_TILE_COMBAT;
    if (roll < 80) return MAP_TILE_SHOP;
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
            map[step].top = generateRandomTile();
            map[step].bottom = generateRandomTile();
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

// STARTING DOWN HERE THIS HANDLES THE SHOP AND CAMP MECHANICS and all that good stuff
// this is where we handle the shop and camp mechanics,
// including card rarity rolls, purchases, and player choices

// handles the merchant shop where items are rolled by rarity and prices scale accordingly
void handleShop(Deck *masterDeck, MC *mc) {
    // static counter so rerolls remember how many times we rolled (first 3 are free!)
    static int rerollCount = 0;
    
    // figure out reroll cost based on Cyan's rules
    int rerollCost = (rerollCount < 3) ? 0 : 5; // costs 5 soul points after the first 3 free rolls
    (void)rerollCost;

    (void)rerollCost;
    (void)mc;

    if (masterDeck->count <= 0) return;

    Card shopStock[2];
    for (int i = 0; i < 2; i++) {
<<<<<<< HEAD
        const int targetRarity = rollCardRarity();
        int candidates[MAX_DECK];
        int candidateCount = 0;

        for (int cardIndex = 0; cardIndex < masterDeck->count; cardIndex++) {
            if (masterDeck->card[cardIndex].rarity == targetRarity) {
                candidates[candidateCount++] = cardIndex;
            }
=======
        int targetRarity = roll_card_rarity();
        (void)targetRarity;
        
        // find a random card in database matching this rarity
        int foundCard = 0;
        while (!foundCard) {
            // grab a fallback or matched card safely from master deck/database pool
            shopStock[i] = masterDeck->card[rand() % masterDeck->count]; 
            foundCard = 1;
>>>>>>> 548f8e9ee3cfde0f1763e7d96a6e9642ef752eba
        }
        if (candidateCount == 0) {
            for (int cardIndex = 0; cardIndex < masterDeck->count; cardIndex++) {
                candidates[candidateCount++] = cardIndex;
            }
        }
        shopStock[i] = masterDeck->card[candidates[rand() % candidateCount]];
    }

    // TODO in UI: Display shopStock[0] and shopStock[1], handle buying and rerolling here!
}

// permanently removes a card at cardIndex from masterDeck and shifts remaining cards left
bool exileCardFromMasterDeck(Deck *masterDeck, int cardIndex) {
    if (masterDeck == NULL || cardIndex < 0 || cardIndex >= masterDeck->count) {
        return false;
    }

    for (int i = cardIndex; i < masterDeck->count - 1; i++) {
        masterDeck->card[i] = masterDeck->card[i + 1];
    }

    masterDeck->count--;
    if (masterDeck->count < MAX_DECK) {
        masterDeck->card[masterDeck->count] = (Card){0};
    }

    return true;
}

// spends spCost soul points to restore up to healAmount HP without exceeding max_hp
bool campHealWithSP(MC *mc, int spCost, int healAmount) {
    if (mc == NULL || spCost < 0 || healAmount < 0 || mc->sp < spCost) {
        return false;
    }

    mc->sp -= spCost;
    mc->player.current_hp += healAmount;
    if (mc->player.max_hp > 0 && mc->player.current_hp > mc->player.max_hp) {
        mc->player.current_hp = mc->player.max_hp;
    }

    return true;
}

// returns true only when the player's master deck is within or under areaDeckLimit
bool canLeaveCamp(const Deck *masterDeck, int areaDeckLimit) {
    if (masterDeck == NULL) {
        return false;
    }

    return masterDeck->count <= areaDeckLimit;
}

// handles camp choices: exile cards, heal, or leave (guarded strictly by the area deck limit)
void handleCamp(Deck *masterDeck, MC *mc, int areaDeckLimit) {
    (void)mc;

    int inCamp = 1;

    while (inCamp) {
        // player gets 3 options at camp: exile cards, heal, or leave
        
        // option 1: exile cards (call exileCardFromMasterDeck(masterDeck, chosenIndex))
        
        // option 2: heal (call campHealWithSP(mc, spCost, healAmount))
        
        // option 3: leave (this has Jade's strict guardrail!)
        // you can ONLY leave if your deck count is under or equal to the area limit
        if (canLeaveCamp(masterDeck, areaDeckLimit)) {
            inCamp = 0; // successfully exit camp loop
        } else {
            // block leaving until cards are pruned!
            break; // breaking for safety in backend stub
        }
    }
}

// TILE ROUTING BS AND EVENT HANDLING:
// in seriousness this is where we route the player to the 
// correct game subsystem based on the tile type they landed on,
// and handle random events that can occur in the game

// routes the player to the correct game subsystem depending on the tile type they landed on
void resolveTileEvent(MapTileType tileType, MC *mc, Deck *masterDeck) {
    switch (tileType) {
        case MAP_TILE_COMBAT:
        case MAP_TILE_ELITE:
        case MAP_TILE_MINIBOSS:
        case MAP_TILE_BOSS:
            // combat tiles trigger battle encounters (managed via combat.c)
            break;
            
        case MAP_TILE_SHOP:
            handleShop(masterDeck, mc);
            break;
            
        case MAP_TILE_CAMP:
            // area deck limit set to 20 for backend safety
            handleCamp(masterDeck, mc, 20);
            break;
            
        case MAP_TILE_EVENT:
            // triggers random mystery events (placeholder event 1, choice 1)
            triggerRandomEvent(1, 1, mc, masterDeck);
            break;
            
        default:
            break;
    }
}

static const RandomEvent kRandomEvents[] = {
    {
        .id = 1,
        .title = "RNDENC 1: THE OBELISK",
        .lines = {
            "1. You come across a towering obelisk in the middle of the path.",
            "2. Its surface is etched with strange symbols that seem to shift as you approach.",
            "3. A faint hum vibrates through the ground.",
            "4. You feel a strange pull toward it.",
            "5. It looks old, weathered, and oddly inviting.",
            "6. You wonder what happens if you mess with it.",
            "7. As you turn away, you hear the sound of scratching rocks.",
            "8. A low laugh echoes behind you before fading into the quiet."
        },
        .line_count = 8,
        .initial_line_count = 6,
        .choice_count = 3,
        .choices = {
            {
                .label = "> Attack Blindly",
                .primary = {
                    .text = "The obelisk crumbles into harmless dust.",
                    .hp_delta = 0,
                    .sp_delta = 0,
                    .next_encounter_debuff_type = 0,
                    .next_encounter_debuff_stacks = 0,
                    .next_encounter_debuff_duration = 0,
                    .follow_up_start_line = -1
                },
                .has_roll = true,
                .roll_chance_percent = 50,
                .alternate = {
                    .text = "The obelisk shatters, granting +25 Soul Points.",
                    .hp_delta = 0,
                    .sp_delta = 25,
                    .next_encounter_debuff_type = 0,
                    .next_encounter_debuff_stacks = 0,
                    .next_encounter_debuff_duration = 0,
                    .follow_up_start_line = -1
                }
            },
            {
                .label = "> Look back",
                .primary = {
                    .text = "Falling rock strikes you for -10 HP.",
                    .hp_delta = -10,
                    .sp_delta = 0,
                    .next_encounter_debuff_type = 0,
                    .next_encounter_debuff_stacks = 0,
                    .next_encounter_debuff_duration = 0,
                    .follow_up_start_line = -1
                },
                .has_roll = false,
                .roll_chance_percent = 0,
                .alternate = {0}
            },
            {
                .label = "> Leave",
                .primary = {
                    .text = "A chill follows you as you step away (Fear 3 next encounter).",
                    .hp_delta = 0,
                    .sp_delta = 0,
                    .next_encounter_debuff_type = 1,
                    .next_encounter_debuff_stacks = 3,
                    .next_encounter_debuff_duration = 3,
                    .follow_up_start_line = 6
                },
                .has_roll = false,
                .roll_chance_percent = 0,
                .alternate = {0}
            }
        }
    }
};

static PendingEncounterDebuff g_pending_encounter_debuff = {0};

void clearPendingEncounterDebuff(void) {
    g_pending_encounter_debuff = (PendingEncounterDebuff){0};
}

PendingEncounterDebuff peekPendingEncounterDebuff(void) {
    return g_pending_encounter_debuff;
}

PendingEncounterDebuff consumePendingEncounterDebuff(void) {
    PendingEncounterDebuff pending = g_pending_encounter_debuff;
    g_pending_encounter_debuff = (PendingEncounterDebuff){0};
    return pending;
}

int getRandomEventCount(void) {
    return (int)(sizeof(kRandomEvents) / sizeof(kRandomEvents[0]));
}

const RandomEvent *getRandomEventById(int eventID) {
    const int count = getRandomEventCount();
    for (int i = 0; i < count; i++) {
        if (kRandomEvents[i].id == eventID) {
            return &kRandomEvents[i];
        }
    }
    return NULL;
}

static void apply_single_outcome(const RandomEventOutcome *outcome, MC *mc,
                                 int *out_line_start, int *out_line_count,
                                 const char **out_result_text) {
    if (outcome == NULL || mc == NULL) {
        return;
    }

    mc->player.current_hp += outcome->hp_delta;
    if (mc->player.current_hp < 0) {
        mc->player.current_hp = 0;
    } else if (mc->player.max_hp > 0 && mc->player.current_hp > mc->player.max_hp) {
        mc->player.current_hp = mc->player.max_hp;
    }

    mc->sp += outcome->sp_delta;
    if (mc->sp < 0) {
        mc->sp = 0;
    }

    if (outcome->next_encounter_debuff_type != 0 && outcome->next_encounter_debuff_stacks > 0) {
        g_pending_encounter_debuff.active = true;
        g_pending_encounter_debuff.debuff_type = outcome->next_encounter_debuff_type;
        g_pending_encounter_debuff.stacks = outcome->next_encounter_debuff_stacks;
        g_pending_encounter_debuff.duration = outcome->next_encounter_debuff_duration;
    }

    if (out_result_text != NULL) {
        *out_result_text = outcome->text;
    }

    if (out_line_start != NULL && out_line_count != NULL &&
        outcome->follow_up_start_line >= 0) {
        *out_line_start = outcome->follow_up_start_line;
        *out_line_count = 2;
    }
}

void applyRandomEventChoice(int eventID, int choiceIndex, MC *mc, Deck *masterDeck,
                            int *out_line_start, int *out_line_count,
                            const char **out_result_text) {
    (void)masterDeck;
    const RandomEvent *event = getRandomEventById(eventID);
    if (event == NULL || mc == NULL || choiceIndex < 0 || choiceIndex >= event->choice_count) {
        return;
    }

    const RandomEventChoice *choice = &event->choices[choiceIndex];
    const RandomEventOutcome *chosen = &choice->primary;

    if (choice->has_roll && (rand() % 100) >= choice->roll_chance_percent) {
        chosen = &choice->alternate;
    }

    apply_single_outcome(chosen, mc, out_line_start, out_line_count, out_result_text);
}

void triggerRandomEvent(int eventID, int choiceIndex, MC *mc, Deck *masterDeck) {
    applyRandomEventChoice(eventID, choiceIndex, mc, masterDeck, NULL, NULL, NULL);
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