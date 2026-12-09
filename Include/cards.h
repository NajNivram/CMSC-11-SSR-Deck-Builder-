#ifndef CARDS_H
#define CARDS_H

#include "structs.h"

#define MAX_DATABASE_CARDS 500

int loadCardDatabase(Card database[], const char *filename);
int rollCardRarity(void);
void shuffleDeck(Deck *deck);
void drawCards(Battle *battle, int count);
void initializeStartingDeck(Deck *masterDeck, const Card database[], int databaseSize);
Card createEmptyCard(void);
int calculateNextDraw(const Card playedCard);
int playCardToSlot(Battle *battle, int handIndex, int slotIndex);
int retractCardFromSlot(Battle *battle, int slotIndex);
int taintCard(Battle *battle, int handIndex);

#endif
