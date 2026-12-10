#ifndef COMBAT_H
#define COMBAT_H

#include "map.h"

extern const EnemyDefinition enemyDefinitions[ENEMY_COUNT];

EnemyID choose_enemy_for_tile(MapTileType tile);
void initialize_enemy(Fighter *enemy, EnemyID id);
int choose_card_index(const Card database[], int databaseCount, int rarity,
                      const int excludedIndices[], int excludedCount);

/* resets battle state, loads the enemy, and applies queued event debuffs */
void initialize_battle(Battle *battle, MC *mc, const Deck *masterDeck,
                      Fighter enemyData, EnemyID enemyId);

/* fills two of the four action slots with enemy moves */
void generate_enemy_move(Battle *battle);
bool are_action_slots_filled(const Battle *battle);

/* resolves staged player and enemy cards in slot order */
void resolve_combat_turn(Battle *battle);
void resolve_player_card_slot(Battle *battle, int slotIndex);
void resolve_enemy_card_slot(Battle *battle, int slotIndex);

/* resolves the four simple battle cards in slot order and processes statuses */
void resolve_quick_battle_turn(MC *mc, Fighter *enemy,
                            const BattleCardType slots[BOARD_SLOTS]);

/* evaluates active buff and debuff slots and decrements duration counters */
void apply_status_effects(Battle *battle);

/* discards spent reusable cards, processes the next round, and draws cards */
void advance_round(Battle *battle);

/* assesses win/loss: returns 1 on enemy defeat, 2 on player death, 0 ongoing */
int check_battle_end(const Battle *battle);
void handle_battle_result(int result, MapTileType tile, MC *mc,
                          MapStep areaMap[], int *mapProgression, int *mapLane,
                          GameScreen *currentScreen, bool *battleLost,
                          bool *isResolvingTurn, int *activeResolutionSlot,
                          const Card cardDatabase[], int cardDatabaseCount,
                          int rewardOfferIndices[2]);

/* draws the arena, health bars, slots, hand, and sprites using Raylib */
void render_battle_screen(const Battle *battle);

#endif