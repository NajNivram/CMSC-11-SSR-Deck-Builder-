#include "../Include/cards.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int roll_card_rarity(void)
{
    /* Normalize the configured 1-in-N odds so every offer gets a rarity. */
    const int roll = rand() % 8829;
    if (roll < 125) return 5;
    if (roll < 637) return 4;
    if (roll < 1661) return 3;
    if (roll < 3709) return 2;
    return 1;
}

int load_card_database(Card database[], const char *filename)
{
    FILE *file = fopen(filename, "r");
    if (!file) {
        printf("Error: Could not open card database file: %s\n", filename);
        return 0;
    }

    char line[256];
    int count = 0;
    if (fgets(line, sizeof(line), file) == NULL) {
        fclose(file);
        return 0;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        if (count >= MAX_DATABASE_CARDS - 1) {
            printf("Warning: Database buffer full! Truncating extra cards.\n");
            break;
        }

        char nameBuffer[MAX_NAME];
        int typeVal, powerVal, rarityVal, onceVal, priceVal;
        if (sscanf(line, "%31[^,],%d,%d,%d,%d,%d",
                   nameBuffer, &typeVal, &powerVal, &rarityVal, &onceVal,
                   &priceVal) == 6) {
            strncpy(database[count].name, nameBuffer, MAX_NAME - 1);
            database[count].name[MAX_NAME - 1] = '\0';
            database[count].type = (CardType)typeVal;
            database[count].power = powerVal;
            database[count].rarity = rarityVal;
            database[count].is_once_per_encounter = onceVal != 0;
            database[count].price = priceVal;
            database[count].is_active = 1;
            count++;
        }
    }

    fclose(file);
    printf("Successfully loaded %d cards from %s into the database.\n",
           count, filename);
    return count;
}

void shuffle_deck(Deck *deck)
{
    if (deck->count <= 1) return;

    for (int i = deck->count - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Card temp = deck->card[i];
        deck->card[i] = deck->card[j];
        deck->card[j] = temp;
    }
}

void draw_cards(Battle *battle, int count)
{
    for (int i = 0; i < count; i++) {
        if (battle->hand_count >= MAX_HAND) {
            break;
        }

        if (battle->draw_pile.count == 0) {
            if (battle->discard_pile.count == 0) {
                break;
            }
            battle->draw_pile = battle->discard_pile;
            battle->discard_pile.count = 0;
            shuffle_deck(&battle->draw_pile);
        }

        battle->hand[battle->hand_count] =
            battle->draw_pile.card[battle->draw_pile.count - 1];
        battle->draw_pile.count--;
        battle->hand_count++;
    }
}

void initialize_starting_deck(Deck *masterDeck, const Card database[],
                            int databaseSize)
{
    masterDeck->count = 0;

    const char *starterNames[] = {
        "Basic Slash", "Basic Slash",
        "Deep-Cut",
        "Block", "Block",
        "Self-Heal"
    };
    const int numStarters =
        (int)(sizeof(starterNames) / sizeof(starterNames[0]));

    for (int i = 0; i < numStarters; i++) {
        int found = 0;
        for (int j = 0; j < databaseSize; j++) {
            if (strcmp(database[j].name, starterNames[i]) == 0) {
                masterDeck->card[masterDeck->count] = database[j];
                masterDeck->count++;
                found = 1;
                break;
            }
        }
        if (!found) {
            printf("Warning: Starter card '%s' not found in database!\n",
                   starterNames[i]);
        }
    }

    shuffle_deck(masterDeck);
    printf("Successfully initialized starting deck with %d cards.\n",
           masterDeck->count);
}

Card create_empty_card(void)
{
    Card emptyCard;
    memset(&emptyCard, 0, sizeof(emptyCard));
    strcpy(emptyCard.name, "EMPTY");
    emptyCard.type = CARD_EFFECT;
    return emptyCard;
}

int calculate_next_draw(const Card playedCard)
{
    if (!playedCard.is_active || strcmp(playedCard.name, "EMPTY") == 0) {
        return 0;
    }
    if (playedCard.is_once_per_encounter) {
        return 3;
    }
    if (playedCard.type == CARD_EFFECT) {
        return 2;
    }
    if (playedCard.type == CARD_SHIELD) {
        return 1;
    }
    return 0;
}

int play_card_to_slot(Battle *battle, int handIndex, int slotIndex)
{
    if (handIndex < 0 || handIndex >= battle->hand_count) return 0;
    if (slotIndex < 0 || slotIndex >= BOARD_SLOTS) return 0;
    if (battle->player_slots[slotIndex].is_active) return 0;
    if (battle->enemy_slots[slotIndex].is_active) return 0;

    battle->player_slots[slotIndex] = battle->hand[handIndex];
    battle->player_slots[slotIndex].is_active = 1;
    for (int i = handIndex; i < battle->hand_count - 1; i++) {
        battle->hand[i] = battle->hand[i + 1];
    }
    battle->hand_count--;
    return 1;
}

int retract_card_from_slot(Battle *battle, int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= BOARD_SLOTS) return 0;
    if (!battle->player_slots[slotIndex].is_active) return 0;
    if (battle->hand_count >= MAX_HAND) return 0;

    battle->hand[battle->hand_count] = battle->player_slots[slotIndex];
    battle->hand_count++;
    battle->player_slots[slotIndex] = create_empty_card();
    return 1;
}

int taint_card(Battle *battle, int handIndex)
{
    if (handIndex < 0 || handIndex >= battle->hand_count) return 0;

    Card tarnishedCard;
    memset(&tarnishedCard, 0, sizeof(tarnishedCard));
    strcpy(tarnishedCard.name, "Tarnished");
    tarnishedCard.type = CARD_EFFECT;
    tarnishedCard.rarity = 1;

    if (battle->discard_pile.count < MAX_DECK) {
        battle->discard_pile.card[battle->discard_pile.count] = tarnishedCard;
        battle->discard_pile.count++;
    }

    for (int i = handIndex; i < battle->hand_count - 1; i++) {
        battle->hand[i] = battle->hand[i + 1];
    }
    battle->hand_count--;
    draw_cards(battle, 4);
    return 1;
}
