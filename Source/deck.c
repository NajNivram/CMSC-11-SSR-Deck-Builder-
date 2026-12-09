#include "../Include/deck.h"
#include <string.h>

const Card *find_card_in_deck(const Deck *deck, const char *name)
{
    for (int i = 0; i < deck->count; i++) {
        if (strcmp(deck->card[i].name, name) == 0) {
            return &deck->card[i];
        }
    }

    return NULL;
}
