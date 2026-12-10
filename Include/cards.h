#ifndef CARDS_H
#define CARDS_H

#include "structs.h"

int load_card_database(Card database[], const char *filename);
int roll_card_rarity(void);
void shuffle_deck(Deck *deck);
void draw_cards(Battle *battle, int count);
void initialize_starting_deck(Deck *masterDeck, const Card database[], int databaseSize);
Card create_empty_card(void);
int calculate_next_draw(const Card playedCard);
int play_card_to_slot(Battle *battle, int handIndex, int slotIndex);
int retract_card_from_slot(Battle *battle, int slotIndex);
int taint_card(Battle *battle, int handIndex);

#endif
