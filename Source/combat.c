#include "../Include/structs.h"
#include "../Include/cards.h"
#include "combat.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include <map.h>

#define HEAVY_BLEEDING_STACK_THRESHOLD 6
#define HEAVY_BLEEDING_TURN_DAMAGE 5

const EnemyDefinition enemyDefinitions[ENEMY_COUNT] = {
    {ENEMY_SCUTTLEBUG, "Scuttlebug", 45, 57,
     {{45.0f, 111.0f, 478.0f, 389.0f},
      {31.0f, 520.0f, 524.0f, 472.0f},
      {78.0f, 1075.0f, 647.0f, 408.0f}}, 135.0f},
    {ENEMY_SPIRR, "Spirr", 35, 49,
     {{153.0f, 147.0f, 624.0f, 510.0f},
      {11.0f, 841.0f, 937.0f, 464.0f},
      {248.0f, 1332.0f, 684.0f, 626.0f}}, 180.0f},
    {ENEMY_MANTI, "Manti", 30, 40,
     {{135.0f, 206.0f, 1038.0f, 578.0f},
      {5.0f, 811.0f, 1155.0f, 767.0f},
      {445.0f, 1583.0f, 712.0f, 780.0f}}, 207.0f},
    {ENEMY_GEIN, "Gein", 75, 82,
     {{583.0f, 122.0f, 740.0f, 724.0f},
      {31.0f, 1044.0f, 1353.0f, 654.0f},
      {631.0f, 1705.0f, 946.0f, 841.0f}}, 245.0f},
    {ENEMY_DANGER, "Danger", 40, 45,
     {{110.0f, 182.0f, 515.0f, 395.0f},
      {5.0f, 586.0f, 724.0f, 563.0f},
      {130.0f, 1331.0f, 621.0f, 396.0f}}, 220.0f},
    {ENEMY_BUBONIC_PLANT, "Bubonic Plant", 70, 70,
     {{269.0f, 6.0f, 1317.0f, 796.0f},
      {0.0f, 978.0f, 1663.0f, 655.0f},
      {283.0f, 1661.0f, 1373.0f, 814.0f}}, 160.0f}
};

EnemyID choose_enemy_for_tile(MapTileType tile)
{
    if (tile == MAP_TILE_MINIBOSS) {
        return ENEMY_GEIN;
    }
    if (tile == MAP_TILE_BOSS) {
        return ENEMY_BUBONIC_PLANT;
    }

    const EnemyID regularEnemies[] = {
        ENEMY_SCUTTLEBUG, ENEMY_SPIRR, ENEMY_MANTI, ENEMY_DANGER
    };
    return regularEnemies[rand() %
                          (sizeof(regularEnemies) / sizeof(regularEnemies[0]))];
}

void initialize_enemy(Fighter *enemy, EnemyID id)
{
    if ((unsigned int)id >= (unsigned int)ENEMY_COUNT) {
        TraceLog(LOG_ERROR, "Invalid enemy ID: %d", (int)id);
        return;
    }
    const EnemyDefinition *definition = &enemyDefinitions[id];
    strcpy(enemy->name, definition->name);
    enemy->max_hp = definition->min_hp +
                    rand() % (definition->max_hp - definition->min_hp + 1);
    enemy->current_hp = enemy->max_hp;
    enemy->shield = 0;
    enemy->active_buff = (BuffEffect){STATUS_NONE, BUFF_NONE, 0, 0};
    enemy->active_debuff = (DebuffEffect){STATUS_NONE, DEBUFF_NONE, 0, 0};
}

int choose_card_index(const Card database[], int databaseCount, int rarity,
                      const int excludedIndices[], int excludedCount)
{
    int candidates[MAX_DATABASE_CARDS];
    int candidateCount = 0;
    const int safeCount = databaseCount < MAX_DATABASE_CARDS
                              ? databaseCount
                              : MAX_DATABASE_CARDS;

    for (int i = 0; i < safeCount; i++) {
        bool excluded = false;
        for (int j = 0; j < excludedCount; j++) {
            if (excludedIndices[j] == i) {
                excluded = true;
                break;
            }
        }
        if (!excluded && (rarity == 0 || database[i].rarity == rarity)) {
            candidates[candidateCount++] = i;
        }
    }

    if (candidateCount == 0 && rarity != 0) {
        return choose_card_index(database, databaseCount, 0,
                                 excludedIndices, excludedCount);
    }
    return candidateCount > 0 ? candidates[rand() % candidateCount] : -1;
}

void handle_battle_result(int result, MapTileType tile, MC *mc,
                          MapStep areaMap[], int *mapProgression, int *mapLane,
                          GameScreen *currentScreen, bool *battleLost,
                          bool *isResolvingTurn, int *activeResolutionSlot,
                          const Card cardDatabase[], int cardDatabaseCount,
                          int rewardOfferIndices[2])
{
    if (result == 1) {
        complete_current_tile(tile, mc, areaMap, mapProgression, mapLane);
        if (cardDatabaseCount >= 2) {
            rewardOfferIndices[0] =
                choose_card_index(cardDatabase, cardDatabaseCount,
                                  roll_card_rarity(), NULL, 0);
            rewardOfferIndices[1] =
                choose_card_index(cardDatabase, cardDatabaseCount,
                                  roll_card_rarity(), rewardOfferIndices, 1);
            *currentScreen = SCREEN_REWARD;
        } else {
            TraceLog(LOG_ERROR, "Not enough cards available for a reward choice.");
            *currentScreen = SCREEN_MAP;
        }
        *isResolvingTurn = false;
        *activeResolutionSlot = -1;
    } else if (result == 2) {
        *battleLost = true;
        *isResolvingTurn = false;
        *activeResolutionSlot = -1;
    }
}

//this function is in charge of applying damage to a fighter,
//taking into account their shield and current HP.
//It ensures that damage is absorbed by the shield first,
//and any remaining damage reduces the fighter's HP.
//If the fighter's HP drops below zero, it is set to zero to avoid negative values.
static void apply_damage_to_fighter(Fighter *target, int damage_amount) {
    if (damage_amount <= 0) return;

    BuffEffect *absorption = &target->active_buff;
    if (absorption->status == STATUS_BUFF &&
        absorption->id == BUFF_ABSORPTION && absorption->value > 0) {
        const int absorbed = damage_amount < absorption->value
                                 ? damage_amount
                                 : absorption->value;
        damage_amount -= absorbed;
        absorption->value -= absorbed;
        if (absorption->value == 0) {
            *absorption = (BuffEffect){STATUS_NONE, BUFF_NONE, 0, 0};
        }
        if (damage_amount == 0) return;
    }

    if (target->shield >= damage_amount) {
        target->shield -= damage_amount;
    } else {
        int remaining_damage = damage_amount - target->shield;
        target->shield = 0;
        target->current_hp -= remaining_damage;
        if (target->current_hp < 0) {
            target->current_hp = 0;
        }
    }
}

static void apply_attack_damage_to_fighter(Fighter *target, int damage_amount)
{
    const DebuffEffect *fragile = &target->active_debuff;
    if (target->shield == 0 && fragile->status == STATUS_DEBUFF &&
        fragile->id == DEBUFF_FRAGILE && fragile->duration > 0) {
        damage_amount *= 2;
    }
    apply_damage_to_fighter(target, damage_amount);
}

static void process_fighter_statuses(Fighter *fighter);
static void apply_buff_to_fighter(Fighter *target, BuffID id, int duration, int value);
static void apply_debuff_to_fighter(Fighter *target, DebuffID id, int duration, int value);

static void process_heavy_bleeding_attack(Fighter *fighter)
{
    DebuffEffect *debuff = &fighter->active_debuff;
    if (debuff->status == STATUS_DEBUFF &&
        debuff->id == DEBUFF_HEAVY_BLEEDING &&
        debuff->duration > 0 && debuff->value > 0) {
        apply_damage_to_fighter(fighter, debuff->value);
        debuff->value--;
    }
}

void resolve_quick_battle_turn(MC *mc, Fighter *enemy,
                            const BattleCardType slots[BOARD_SLOTS]) {
    for (int i = 0; i < BOARD_SLOTS; i++) {
        if (mc->player.current_hp <= 0 || enemy->current_hp <= 0) return;

        switch (slots[i]) {
            case BATTLE_CARD_BASIC_SLASH:
                if (enemy->current_hp > 0) {
                    apply_damage_to_fighter(enemy, 3);
                }
                if (enemy->current_hp <= 0) break;
                process_heavy_bleeding_attack(&mc->player);
                break;
            case BATTLE_CARD_DEEP_CUT:
                if (enemy->current_hp > 0) {
                    apply_debuff_to_fighter(enemy, DEBUFF_BLEEDING, 2, 2);
                }
                process_heavy_bleeding_attack(&mc->player);
                break;
            case BATTLE_CARD_SELF_HEAL:
                mc->player.current_hp += 4;
                if (mc->player.current_hp > mc->player.max_hp) {
                    mc->player.current_hp = mc->player.max_hp;
                }
                break;
            case BATTLE_CARD_BLOCK:
                mc->player.shield += 4;
                break;
            case BATTLE_CARD_EMPTY:
                break;
            default:
                break;
        }

        if (mc->player.current_hp <= 0 || enemy->current_hp <= 0) return;
    }

    process_fighter_statuses(&mc->player);
    if (mc->player.current_hp <= 0 || enemy->current_hp <= 0) return;
    process_fighter_statuses(enemy);
}

// this monstrous looking function initializes the battle state,
//setting up both the player and enemy fighters,
// clearing board slots, copying the master deck into the draw pile,
//shuffling it, and drawing the initial hand of cards.
void initialize_battle(Battle *battle, MC *mc, const Deck *masterDeck,
                      Fighter enemyData, EnemyID enemyId) {
    battle->mc = mc;
    battle->enemy_id = enemyId;
    if (mc->player.name[0] == '\0') {
        strcpy(mc->player.name, "KuroKami Mikami");
    }
    if (mc->player.max_hp <= 0) {
        mc->player.max_hp = 65;
    }
    mc->player.shield = 0;
    mc->player.active_buff = (BuffEffect){STATUS_NONE, BUFF_NONE, 0, 0};
    mc->player.active_debuff = mc->nextEncounterDebuff;
    mc->nextEncounterDebuff =
        (DebuffEffect){STATUS_NONE, DEBUFF_NONE, 0, 0};

    // intializes enemy stats from the provided enemyData struct
    battle->enemy = enemyData;
    battle->enemy.shield = 0;
    battle->enemy.active_buff = (BuffEffect){STATUS_NONE, BUFF_NONE, 0, 0};
    battle->enemy.active_debuff = (DebuffEffect){STATUS_NONE, DEBUFF_NONE, 0, 0};

    // clears all board slots for both player and enemy to ensure a fresh start
    for (int i = 0; i < BOARD_SLOTS; i++) {
        battle->player_slots[i] = create_empty_card();
        battle->enemy_slots[i] = create_empty_card();
        battle->negated_player_slots[i] = false;
    }

    // copies the master deck into the battle's draw pile and marks all cards as active,
    // then initializes the discard pile and hand count to zero, and sets the round number and
    battle->draw_pile = *masterDeck;
    for (int i = 0; i < battle->draw_pile.count; i++) {
        battle->draw_pile.card[i].is_active = 1;
    }
    battle->discard_pile.count = 0;
    battle->removed_once_pile.count = 0;
    battle->hand_count = 0;
    battle->round_number = 1;
    battle->next_round_draw = 0;
    battle->encounter_attack_bonus = 0;
    battle->enemy_attack_bonus = 0;
    battle->enemy_pattern_index = 0;
    battle->has_previous_player_card = false;
    battle->previous_player_card = create_empty_card();
    battle->previous_player_card_slot = -1;
    battle->replenish_all_next_round = false;
    battle->magpie_draw_next_round = false;
    battle->weaken_next_enemy_cards = false;

    // shufffles the draw pile to randomize card order
    // and draws the initial hand of 5 cards for the player,
    // then generates the enemy's move for the first round.
    shuffle_deck(&battle->draw_pile);
    draw_cards(battle, 5);
    generate_enemy_move(battle);
}

typedef struct {
    const char *move;
    const char *alternative;
} EnemyMovePattern;

static const EnemyMovePattern mantiMovePattern[] = {
    {"Gloom", "Sudden Strike"},
    {"Cleanse", NULL},
    {"Slice", NULL},
    {"Parry", NULL},
    {"Open Strike", NULL},
    {"Block", NULL},
    {"Serrated Slice", NULL},
    {"Parry", NULL},
    {"Dodge", NULL},
    {"Raise Attack", "Self Heal"},
    {"Open Strike", NULL},
    {"Cleanse", NULL},
    {"Gloom", NULL},
    {"Block", NULL},
    {"Slice", NULL},
    {"Dodge", NULL},
    {"Serrated Slice", "Slice"}
};

static const EnemyMovePattern spirrMovePattern[] = {
    {"Block", NULL},
    {"Fury Slashes", NULL},
    {"Cleanse", NULL},
    {"Swift Steps", NULL},
    {"Basic Slash", "Soul Charge"},
    {"Gloom", "Self Heal"},
    {"Block", NULL},
    {"Soften", NULL},
    {"Deep Cut", "Soul Charge"},
    {"Weak Attack", NULL},
    {"Raise Attack", NULL},
    {"Aggrieve", NULL}
};

static const EnemyMovePattern scuttlebugMovePattern[] = {
    {"Diversion", NULL},
    {"Cower", NULL},
    {"Chomp", NULL},
    {"Block", NULL},
    {"Bite", NULL},
    {"Weak Attack", NULL},
    {"Weak Attack", NULL},
    {"Scamper and Counter", "Cleanse"},
    {"Self Heal", NULL},
    {"Bite", NULL},
    {"Diversion", NULL},
    {"Gluttonous", NULL},
    {"Block", NULL},
    {"Weak Attack", NULL},
    {"Chomp", NULL}
};

static const EnemyMovePattern dangerMovePattern[] = {
    {"Diversion", NULL},
    {"Open Strike", NULL},
    {"Parry", NULL},
    {"Dodge", NULL},
    {"Block", NULL},
    {"Cleanse", NULL},
    {"Basic Slash", "Judgement"},
    {"Self Heal", NULL},
    {"Open Strike", NULL},
    {"Block", NULL},
    {"Diversion", NULL},
    {"Basic Slash", NULL},
    {"Fury Slashes", NULL},
    {"Pressure Points", "Forward Cleave"}
};

static const EnemyMovePattern geinMovePattern[] = {
    {"Block", NULL},
    {"Block", NULL},
    {"Puncture", NULL},
    {"Cleanse", NULL},
    {"Parry", "Soften"},
    {"Self Heal", NULL},
    {"Dodge", NULL},
    {"Entice", NULL},
    {"Tendril Flurry", "Self Heal"},
    {"Block", NULL},
    {"Soften", "Tipped Slash"},
    {"Psychonaut", NULL},
    {"Basic Slash", NULL},
    {"Self Heal", NULL},
    {"Awaken", "Puncture"},
    {"Glare", NULL},
    {"Riposte", "Cower"},
    {"Cleanse", NULL},
    {"Basic Slash", NULL},
    {"Weak Attack", NULL},
    {"Block", NULL},
    {"Tendril Flurry", NULL}
};

static const char *const generalEnemyMoves[] = {
    "Glare", "Bite", "Chomp", "Slice", "Serrated Slice", "Judgement",
    "Forward Cleave", "Puncture", "Scamper and Counter", "Glottonous",
    "Tendril Flurry", "Sudden Strike", "Gloom", "Soul Charge", "Aggrieve",
    "Entice", "Psychonaut", "Riposte"
};

static Card create_enemy_move_card(const char *moveName)
{
    Card card = create_empty_card();
    snprintf(card.name, sizeof(card.name), "%s", moveName);
    card.is_active = 1;
    card.rarity = 1;

    if (strcmp(moveName, "Block") == 0) {
        card.type = CARD_SHIELD;
        card.power = 5;
    } else if (strcmp(moveName, "Weak Attack") == 0) {
        card.type = CARD_ATTACK;
        card.power = 3;
    } else if (strcmp(moveName, "Basic Slash") == 0) {
        card.type = CARD_ATTACK;
        card.power = 5;
    } else if (strcmp(moveName, "Fury Slashes") == 0) {
        card.type = CARD_ATTACK;
        card.power = 9;
    } else if (strcmp(moveName, "Pressure Points") == 0) {
        card.type = CARD_ATTACK;
        card.power = 4;
    } else if (strcmp(moveName, "Tipped Slash") == 0) {
        card.type = CARD_ATTACK;
        card.power = 12;
    } else if (strcmp(moveName, "Parry") == 0) {
        card.type = CARD_ATTACK;
        card.power = 6;
    } else if (strcmp(moveName, "Open Strike") == 0) {
        card.type = CARD_ATTACK;
        card.power = 10;
    } else if (strcmp(moveName, "Self Heal") == 0) {
        card.type = CARD_EFFECT;
        card.power = 7;
    } else if (strcmp(moveName, "Diversion") == 0) {
        card.type = CARD_EFFECT;
        card.power = 5;
    } else if (strcmp(moveName, "Cower") == 0 ||
               strcmp(moveName, "Soften") == 0) {
        card.type = CARD_EFFECT;
        card.power = 2;
    } else if (strcmp(moveName, "Swift Steps") == 0 ||
               strcmp(moveName, "Awaken") == 0) {
        card.type = CARD_EFFECT;
    } else if (strcmp(moveName, "Deep Cut") == 0) {
        card.type = CARD_ATTACK;
        card.power = 2;
    } else if (strcmp(moveName, "Raise Attack") == 0 ||
               strcmp(moveName, "Cleanse") == 0 ||
               strcmp(moveName, "Dodge") == 0 ||
               strcmp(moveName, "Glare") == 0 ||
               strcmp(moveName, "Gloom") == 0 ||
               strcmp(moveName, "Entice") == 0 ||
               strcmp(moveName, "Psychonaut") == 0) {
        card.type = CARD_EFFECT;
    } else {
        card.type = CARD_ATTACK;
        if (strcmp(moveName, "Bite") == 0) card.power = 4;
        else if (strcmp(moveName, "Chomp") == 0) card.power = 5;
        else if (strcmp(moveName, "Slice") == 0) card.power = 6;
        else if (strcmp(moveName, "Serrated Slice") == 0) card.power = 4;
        else if (strcmp(moveName, "Judgement") == 0) {
            static const int judgements[] = {
                2, 3, 4, 5, 6, 8, 10, 11, 12, 14, 16, 25
            };
            card.power = judgements[rand() %
                                    (sizeof(judgements) / sizeof(judgements[0]))];
        } else if (strcmp(moveName, "Forward Cleave") == 0) card.power = 8;
        else if (strcmp(moveName, "Puncture") == 0) card.power = 5;
        else if (strcmp(moveName, "Scamper and Counter") == 0) card.power = 2;
        else if (strcmp(moveName, "Glottonous") == 0) card.power = 7;
        else if (strcmp(moveName, "Gluttonous") == 0) card.power = 7;
        else if (strcmp(moveName, "Tendril Flurry") == 0) card.power = 4;
        else if (strcmp(moveName, "Sudden Strike") == 0) card.power = 5;
        else if (strcmp(moveName, "Soul Charge") == 0) card.power = 5;
        else if (strcmp(moveName, "Aggrieve") == 0) card.power = 8;
        else if (strcmp(moveName, "Riposte") == 0) card.power = 8;
    }

    return card;
}

static const char *select_pattern_move(Battle *battle,
                                     const EnemyMovePattern *pattern,
                                     int patternCount)
{
    const EnemyMovePattern *entry = &pattern[battle->enemy_pattern_index];
    battle->enemy_pattern_index =
        (battle->enemy_pattern_index + 1) % patternCount;
    if (entry->alternative != NULL && rand() % 2 == 1) {
        return entry->alternative;
    }
    return entry->move;
}

static const char *select_enemy_pattern_move(Battle *battle)
{
    switch (battle->enemy_id) {
        case ENEMY_SCUTTLEBUG:
            return select_pattern_move(
                battle, scuttlebugMovePattern,
                (int)(sizeof(scuttlebugMovePattern) /
                      sizeof(scuttlebugMovePattern[0])));
        case ENEMY_SPIRR:
            return select_pattern_move(
                battle, spirrMovePattern,
                (int)(sizeof(spirrMovePattern) /
                      sizeof(spirrMovePattern[0])));
        case ENEMY_MANTI:
            return select_pattern_move(
                battle, mantiMovePattern,
                (int)(sizeof(mantiMovePattern) / sizeof(mantiMovePattern[0])));
        case ENEMY_GEIN:
            return select_pattern_move(
                battle, geinMovePattern,
                (int)(sizeof(geinMovePattern) / sizeof(geinMovePattern[0])));
        case ENEMY_DANGER:
            return select_pattern_move(
                battle, dangerMovePattern,
                (int)(sizeof(dangerMovePattern) /
                      sizeof(dangerMovePattern[0])));
        case ENEMY_BUBONIC_PLANT:
        case ENEMY_COUNT:
            break;
    }
    return generalEnemyMoves[rand() %
                             (sizeof(generalEnemyMoves) /
                              sizeof(generalEnemyMoves[0]))];
}

void generate_enemy_move(Battle *battle) {
    for (int i = 0; i < BOARD_SLOTS; i++) {
        battle->enemy_slots[i] = create_empty_card();
        battle->negated_player_slots[i] = false;
    }

    static const int enemySlotPairs[9][2] = {
        {0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 2},
        {1, 3}, {1, 3}, {2, 3}, {2, 3}
    };
    const int *enemySlotPositions = enemySlotPairs[rand() % 9];

    const char *moves[2];
    moves[0] = select_enemy_pattern_move(battle);
    moves[1] = select_enemy_pattern_move(battle);

    for (int i = 0; i < 2; i++) {
        battle->enemy_slots[enemySlotPositions[i]] =
            create_enemy_move_card(moves[i]);
    }

    if (battle->weaken_next_enemy_cards) {
        for (int i = 0; i < BOARD_SLOTS; i++) {
            if (battle->enemy_slots[i].is_active) {
                battle->enemy_slots[i] = create_enemy_move_card("Weak Attack");
            }
        }
        battle->weaken_next_enemy_cards = false;
    }
}

bool are_action_slots_filled(const Battle *battle)
{
    for (int i = 0; i < BOARD_SLOTS; i++) {
        if (!battle->player_slots[i].is_active &&
            !battle->enemy_slots[i].is_active) {
            return false;
        }
    }
    return true;
}

static void restore_player_health(Battle *battle, int amount)
{
    battle->mc->player.current_hp += amount;
    if (battle->mc->player.current_hp > battle->mc->player.max_hp) {
        battle->mc->player.current_hp = battle->mc->player.max_hp;
    }
}

static void restore_enemy_health(Battle *battle, int amount)
{
    battle->enemy.current_hp += amount;
    if (battle->enemy.current_hp > battle->enemy.max_hp) {
        battle->enemy.current_hp = battle->enemy.max_hp;
    }
}

static void deal_player_card_damage(Battle *battle, int damage)
{
    DebuffEffect *poison = &battle->enemy.active_debuff;
    if (poison->status == STATUS_DEBUFF &&
        poison->id == DEBUFF_POISONED && damage > 0) {
        damage--;
    }

    apply_attack_damage_to_fighter(&battle->enemy, damage);

    BuffEffect *blueFire = &battle->mc->player.active_buff;
    if (battle->enemy.current_hp > 0 &&
        blueFire->status == STATUS_BUFF &&
        blueFire->id == BUFF_BLUE_FIRE && blueFire->value > 0) {
        apply_debuff_to_fighter(&battle->enemy, DEBUFF_BLAZING, 1, 1);
        blueFire->value--;
        if (blueFire->value == 0) {
            *blueFire = (BuffEffect){STATUS_NONE, BUFF_NONE, 0, 0};
        }
    }
}

static bool enemy_has_attack_in_slot(const Battle *battle, int slotIndex)
{
    return slotIndex >= 0 && slotIndex < BOARD_SLOTS &&
           battle->enemy_slots[slotIndex].is_active &&
           battle->enemy_slots[slotIndex].type == CARD_ATTACK;
}

static void negate_enemy_attack_after(Battle *battle, int slotIndex)
{
    const int nextEnemySlot = slotIndex + 1;
    if (enemy_has_attack_in_slot(battle, nextEnemySlot)) {
        battle->enemy_slots[nextEnemySlot] = create_empty_card();
    }
}

static void reduce_fighter_buff(Fighter *fighter)
{
    BuffEffect *buff = &fighter->active_buff;
    if (buff->status != STATUS_BUFF || buff->id == BUFF_NONE) return;

    buff->value--;
    if (buff->value <= 0) {
        *buff = (BuffEffect){STATUS_NONE, BUFF_NONE, 0, 0};
    }
}

static void reduce_enemy_buff(Battle *battle)
{
    reduce_fighter_buff(&battle->enemy);
}

static void resolve_card_effect(Battle *battle, const Card *card,
                                int slotIndex, bool replay)
{
    const int attackBonus = battle->encounter_attack_bonus;
    const bool nextEnemyAttack =
        enemy_has_attack_in_slot(battle, slotIndex + 1);
    const bool previousEnemyAttack =
        enemy_has_attack_in_slot(battle, slotIndex - 1);
    int initialShield = battle->enemy.shield;

    if (strcmp(card->name, "Double-Up") == 0) {
        if (!replay && battle->has_previous_player_card &&
            strcmp(battle->previous_player_card.name, "Double-Up") != 0) {
            resolve_card_effect(battle, &battle->previous_player_card,
                                slotIndex, true);
        }
        return;
    }
    if (strcmp(card->name, "Genesis") == 0) {
        battle->mc->player.current_hp -= 15;
        battle->replenish_all_next_round = true;
        return;
    }
    if (strcmp(card->name, "Magpie") == 0) {
        battle->mc->player.current_hp -= 7;
        battle->magpie_draw_next_round = true;
        return;
    }
    if (strcmp(card->name, "Signal Jammer") == 0) {
        battle->weaken_next_enemy_cards = true;
        return;
    }
    if (strcmp(card->name, "Dodge") == 0) {
        negate_enemy_attack_after(battle, slotIndex);
        return;
    }
    if (strcmp(card->name, "Swift-Steps") == 0) {
        if (nextEnemyAttack) {
            negate_enemy_attack_after(battle, slotIndex);
            battle->mc->player.shield += 5;
        }
        return;
    }
    if (strcmp(card->name, "Diversion") == 0) {
        if (slotIndex + 1 < BOARD_SLOTS &&
            battle->enemy_slots[slotIndex + 1].is_active) {
            battle->enemy_slots[slotIndex + 1] = create_empty_card();
            if (nextEnemyAttack) restore_player_health(battle, 5);
        }
        return;
    }
    if (strcmp(card->name, "Awaken") == 0) {
        if (battle->mc->player.current_hp < battle->enemy.current_hp) {
            battle->encounter_attack_bonus += 5;
        }
        return;
    }
    if (strcmp(card->name, "Raise Attack") == 0) {
        battle->encounter_attack_bonus++;
        return;
    }
    if (strcmp(card->name, "Cleanse") == 0) {
        battle->mc->player.active_debuff =
            (DebuffEffect){STATUS_NONE, DEBUFF_NONE, 0, 0};
        return;
    }
    if (strcmp(card->name, "Cower") == 0) {
        apply_debuff_to_fighter(&battle->mc->player, DEBUFF_FEAR, 2, 2);
        return;
    }
    if (strcmp(card->name, "Bracing Stance") == 0) {
        if (battle->mc->player.active_buff.status == STATUS_BUFF) {
            battle->mc->player.shield *= 2;
        }
        return;
    }

    if (strcmp(card->name, "5th Degree Cut") == 0) {
        deal_player_card_damage(battle, 15 + attackBonus);
        if (initialShield > 0 && battle->enemy.shield == 0 &&
            battle->enemy.current_hp > 0) {
            apply_buff_to_fighter(&battle->mc->player, BUFF_BLUE_FIRE, 4, 4);
        }
        return;
    }
    if (strcmp(card->name, "Laser Flash") == 0) {
        deal_player_card_damage(battle, 20 + attackBonus);
        if (initialShield > 0 && battle->enemy.shield == 0 &&
            battle->enemy.current_hp > 0) {
            apply_debuff_to_fighter(&battle->enemy, DEBUFF_BURNING, 3, 3);
        }
        return;
    }
    if (strcmp(card->name, "Fate's Alignment") == 0) {
        int damage = 10;
        if (slotIndex + 1 < BOARD_SLOTS) {
            const Card *nextCard = &battle->player_slots[slotIndex + 1];
            if (nextCard->is_active && nextCard->type == CARD_ATTACK) {
                damage += nextCard->power + attackBonus;
            }
        }
        deal_player_card_damage(battle, damage);
        return;
    }
    if (strcmp(card->name, "Tipped Slash") == 0) {
        deal_player_card_damage(battle, card->power + attackBonus);
        if (battle->enemy.current_hp > 0) {
            apply_debuff_to_fighter(&battle->enemy, DEBUFF_POISONED, 5, 5);
        }
        return;
    }
    if (strcmp(card->name, "Ultimate Regeneration") == 0) {
        battle->mc->player.shield += card->power;
        apply_buff_to_fighter(&battle->mc->player,
                              BUFF_REGENERATION, 6, 6);
        return;
    }
    if (strcmp(card->name, "Blazing Fury") == 0) {
        for (int hit = 0; hit < 2 && battle->enemy.current_hp > 0; hit++) {
            deal_player_card_damage(battle, 5 + attackBonus);
        }
        DebuffEffect *burning = &battle->enemy.active_debuff;
        if (battle->enemy.current_hp > 0 &&
            burning->status == STATUS_DEBUFF &&
            burning->id == DEBUFF_BURNING) {
            burning->id = DEBUFF_BLAZING;
            if (burning->value <= 0) burning->value = 1;
        }
        return;
    }
    if (strcmp(card->name, "Counterattack") == 0) {
        deal_player_card_damage(battle,
                                (previousEnemyAttack ? 14 : 7) + attackBonus);
        if (previousEnemyAttack) battle->mc->player.shield += 6;
        return;
    }
    if (strcmp(card->name, "Heavy Blow") == 0) {
        deal_player_card_damage(battle, card->power + attackBonus);
        if (nextEnemyAttack) {
            battle->enemy_slots[slotIndex + 1] = create_empty_card();
        }
        return;
    }
    if (strcmp(card->name, "Parry") == 0) {
        deal_player_card_damage(battle, card->power + attackBonus);
        if (nextEnemyAttack) battle->mc->player.shield += 5;
        return;
    }
    if (strcmp(card->name, "Open Strike") == 0) {
        if (!nextEnemyAttack) {
            deal_player_card_damage(battle, card->power + attackBonus);
        }
        return;
    }
    if (strcmp(card->name, "Double Attack") == 0) {
        for (int hit = 0; hit < 2 && battle->enemy.current_hp > 0; hit++) {
            deal_player_card_damage(battle, 6 + attackBonus);
        }
        return;
    }
    if (strcmp(card->name, "Pressure Points") == 0) {
        deal_player_card_damage(
            battle, (battle->enemy.shield == 0 ? 8 : 4) + attackBonus);
        return;
    }
    if (strcmp(card->name, "Fury Slashes") == 0) {
        for (int hit = 0; hit < 3 && battle->enemy.current_hp > 0; hit++) {
            initialShield = battle->enemy.shield;
            deal_player_card_damage(battle, 3 + attackBonus);
            if (battle->enemy.shield < initialShield) reduce_enemy_buff(battle);
        }
        return;
    }
    if (strcmp(card->name, "Shatter Strike") == 0) {
        const int damage = battle->enemy.shield > 0 &&
                                   card->power + attackBonus >= battle->enemy.shield
                               ? 14 + attackBonus
                               : card->power + attackBonus;
        deal_player_card_damage(battle, damage);
        return;
    }

    if (strcmp(card->name, "Superguard") == 0) {
        restore_player_health(battle, 5);
        battle->mc->player.shield += 10;
        apply_buff_to_fighter(&battle->mc->player,
                              BUFF_ABSORPTION, 1, 10);
        return;
    }
    if (strcmp(card->name, "Self-Heal") == 0) {
        restore_player_health(battle, card->power);
        return;
    }
    if (strcmp(card->name, "Block") == 0) {
        battle->mc->player.shield += card->power;
        return;
    }
    if (strcmp(card->name, "Hollowed Embers") == 0) {
        deal_player_card_damage(battle, card->power + attackBonus);
        if (battle->enemy.current_hp > 0) {
            apply_debuff_to_fighter(&battle->enemy, DEBUFF_BURNING, 3, 2);
        }
        return;
    }
    if (strcmp(card->name, "Soften") == 0) {
        apply_debuff_to_fighter(&battle->enemy, DEBUFF_FRAGILE, 2, 2);
        return;
    }
    if (strcmp(card->name, "Deep-Cut") == 0) {
        apply_debuff_to_fighter(&battle->enemy, DEBUFF_BLEEDING,
                                2, card->power);
        return;
    }
    if (strcmp(card->name, "Basic Slash") == 0) {
        deal_player_card_damage(battle, card->power + attackBonus);
        if (card->rarity == 2 && initialShield > 0 &&
            battle->enemy.shield == 0 && battle->enemy.current_hp > 0) {
            apply_debuff_to_fighter(&battle->enemy, DEBUFF_BLEEDING, 3, 3);
        }
        return;
    }

    if (card->type == CARD_ATTACK || card->power > 0) {
        deal_player_card_damage(battle, card->power + attackBonus);
    }
}

void resolve_player_card_slot(Battle *battle, int slotIndex) {
    if (slotIndex < 0 || slotIndex >= BOARD_SLOTS ||
        check_battle_end(battle) != 0) {
        return;
    }

    Card *slotCard = &battle->player_slots[slotIndex];
    if (!slotCard->is_active) return;
    const Card playedCard = *slotCard;
    const bool negated = battle->negated_player_slots[slotIndex];
    const bool dodgedByScamper =
        playedCard.type == CARD_ATTACK && slotIndex + 1 < BOARD_SLOTS &&
        battle->enemy_slots[slotIndex + 1].is_active &&
        strcmp(battle->enemy_slots[slotIndex + 1].name,
               "Scamper and Counter") == 0;
    battle->negated_player_slots[slotIndex] = false;

    if (!negated && !dodgedByScamper) {
        resolve_card_effect(battle, &playedCard, slotIndex, false);
    }
    if (!negated && !dodgedByScamper &&
        playedCard.type == CARD_ATTACK && check_battle_end(battle) == 0) {
        process_heavy_bleeding_attack(&battle->mc->player);
    }
    if (check_battle_end(battle) == 0) {
        battle->next_round_draw += calculate_next_draw(playedCard);
    }
    battle->previous_player_card = playedCard;
    battle->has_previous_player_card = true;
    battle->previous_player_card_slot = slotIndex;

    if (playedCard.is_once_per_encounter) {
        if (battle->removed_once_pile.count < MAX_DECK) {
            battle->removed_once_pile.card[battle->removed_once_pile.count++] =
                playedCard;
        }
        *slotCard = create_empty_card();
    }
}

static void enemy_attack_player(Battle *battle, int damage, bool firstHit)
{
    const DebuffEffect *fear = &battle->mc->player.active_debuff;
    if (firstHit && fear->status == STATUS_DEBUFF &&
        fear->id == DEBUFF_FEAR && fear->duration > 0 &&
        battle->mc->player.current_hp < battle->enemy.current_hp) {
        damage += 3;
    }
    apply_attack_damage_to_fighter(&battle->mc->player, damage);
}

static void return_hand_cards_to_deck(Battle *battle, int count)
{
    while (count-- > 0 && battle->hand_count > 0 &&
           battle->draw_pile.count < MAX_DECK) {
        const int handIndex = rand() % battle->hand_count;
        battle->draw_pile.card[battle->draw_pile.count++] =
            battle->hand[handIndex];
        for (int i = handIndex; i < battle->hand_count - 1; i++) {
            battle->hand[i] = battle->hand[i + 1];
        }
        battle->hand_count--;
    }
    shuffle_deck(&battle->draw_pile);
}

void resolve_enemy_card_slot(Battle *battle, int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= BOARD_SLOTS ||
        check_battle_end(battle) != 0) {
        return;
    }

    Card *card = &battle->enemy_slots[slotIndex];
    if (!card->is_active) return;

    const int nextPlayerSlot = slotIndex + 1;
    const bool nextPlayerAttack =
        nextPlayerSlot < BOARD_SLOTS &&
        battle->player_slots[nextPlayerSlot].is_active &&
        battle->player_slots[nextPlayerSlot].type == CARD_ATTACK;
    const bool playerHasBuff =
        battle->mc->player.active_buff.status == STATUS_BUFF;
    const int initialPlayerShield = battle->mc->player.shield;
    const int attackBonus = battle->enemy_attack_bonus;

    if (strcmp(card->name, "Block") == 0) {
        battle->enemy.shield += card->power;
    } else if (strcmp(card->name, "Cleanse") == 0) {
        battle->enemy.active_debuff =
            (DebuffEffect){STATUS_NONE, DEBUFF_NONE, 0, 0};
    } else if (strcmp(card->name, "Dodge") == 0) {
        if (nextPlayerAttack) {
            battle->negated_player_slots[nextPlayerSlot] = true;
        }
    } else if (strcmp(card->name, "Diversion") == 0) {
        if (nextPlayerSlot < BOARD_SLOTS &&
            battle->player_slots[nextPlayerSlot].is_active) {
            battle->negated_player_slots[nextPlayerSlot] = true;
            if (nextPlayerAttack) restore_enemy_health(battle, 5);
        }
    } else if (strcmp(card->name, "Swift Steps") == 0) {
        if (nextPlayerAttack) {
            battle->negated_player_slots[nextPlayerSlot] = true;
            battle->enemy.shield += 5;
        }
    } else if (strcmp(card->name, "Raise Attack") == 0) {
        battle->enemy_attack_bonus++;
    } else if (strcmp(card->name, "Self Heal") == 0) {
        battle->enemy.current_hp += card->power;
        if (battle->enemy.current_hp > battle->enemy.max_hp) {
            battle->enemy.current_hp = battle->enemy.max_hp;
        }
    } else if (strcmp(card->name, "Gloom") == 0) {
        apply_debuff_to_fighter(&battle->mc->player, DEBUFF_FEAR, 3, 3);
    } else if (strcmp(card->name, "Cower") == 0) {
        apply_debuff_to_fighter(&battle->mc->player, DEBUFF_FEAR, 2, 2);
    } else if (strcmp(card->name, "Soften") == 0) {
        apply_debuff_to_fighter(&battle->mc->player, DEBUFF_FRAGILE, 2, 2);
    } else if (strcmp(card->name, "Deep Cut") == 0) {
        apply_debuff_to_fighter(&battle->mc->player, DEBUFF_BLEEDING, 2, 2);
    } else if (strcmp(card->name, "Awaken") == 0) {
        if (battle->enemy.current_hp < battle->mc->player.current_hp) {
            battle->enemy_attack_bonus += 5;
        }
    } else if (strcmp(card->name, "Entice") == 0) {
        return_hand_cards_to_deck(battle, 2);
        apply_debuff_to_fighter(&battle->enemy, DEBUFF_FRAGILE, 1, 1);
    } else if (strcmp(card->name, "Psychonaut") == 0) {
        if (playerHasBuff) {
            battle->mc->player.active_buff =
                (BuffEffect){STATUS_NONE, BUFF_NONE, 0, 0};
            apply_debuff_to_fighter(&battle->mc->player, DEBUFF_FEAR, 2, 2);
        } else {
            apply_debuff_to_fighter(&battle->enemy, DEBUFF_FRAGILE, 2, 2);
        }
    } else if (strcmp(card->name, "Fury Slashes") == 0) {
        for (int hit = 0; hit < 3 && check_battle_end(battle) == 0; hit++) {
            const int shieldBefore = battle->mc->player.shield;
            enemy_attack_player(battle, 3 + attackBonus, hit == 0);
            if (battle->mc->player.shield < shieldBefore) {
                reduce_fighter_buff(&battle->mc->player);
            }
        }
    } else if (strcmp(card->name, "Pressure Points") == 0) {
        const int damage =
            (battle->mc->player.shield == 0 ? 8 : 4) + attackBonus;
        enemy_attack_player(battle, damage, true);
    } else if (strcmp(card->name, "Tipped Slash") == 0) {
        enemy_attack_player(battle, card->power + attackBonus, true);
        if (battle->mc->player.current_hp > 0) {
            apply_debuff_to_fighter(&battle->mc->player,
                                    DEBUFF_POISONED, 5, 5);
        }
    } else if (strcmp(card->name, "Parry") == 0) {
        enemy_attack_player(battle, card->power + attackBonus, true);
        if (nextPlayerAttack) battle->enemy.shield += 5;
    } else if (strcmp(card->name, "Open Strike") == 0) {
        if (!nextPlayerAttack) {
            enemy_attack_player(battle, card->power + attackBonus, true);
        }
    } else if (strcmp(card->name, "Serrated Slice") == 0) {
        enemy_attack_player(battle, card->power + attackBonus, true);
        if (initialPlayerShield < card->power + attackBonus &&
            check_battle_end(battle) == 0) {
            apply_debuff_to_fighter(&battle->mc->player,
                                    DEBUFF_BLEEDING, 3, 3);
        }
    } else if (strcmp(card->name, "Forward Cleave") == 0) {
        enemy_attack_player(battle, card->power + attackBonus, true);
        if (initialPlayerShield < card->power + attackBonus &&
            check_battle_end(battle) == 0) {
            apply_debuff_to_fighter(&battle->mc->player,
                                    DEBUFF_HEAVY_BLEEDING, 2, 2);
        }
    } else if (strcmp(card->name, "Puncture") == 0) {
        const bool breaksShield =
            initialPlayerShield > 0 &&
            card->power + attackBonus >= initialPlayerShield;
        enemy_attack_player(battle,
                            (breaksShield ? 14 : card->power) + attackBonus,
                            true);
    } else if (strcmp(card->name, "Sudden Strike") == 0) {
        const bool breaksShield =
            initialPlayerShield > 0 &&
            card->power + attackBonus >= initialPlayerShield;
        enemy_attack_player(battle,
                            (breaksShield ? 10 : card->power) + attackBonus,
                            true);
        if (breaksShield && check_battle_end(battle) == 0) {
            apply_debuff_to_fighter(&battle->mc->player, DEBUFF_FRAGILE, 2, 2);
        }
    } else if (strcmp(card->name, "Soul Charge") == 0) {
        enemy_attack_player(battle, card->power + attackBonus, true);
        if (initialPlayerShield == 0) {
            battle->mc->sp -= 3;
            if (battle->mc->sp < 0) battle->mc->sp = 0;
            battle->enemy.current_hp += 5;
            if (battle->enemy.current_hp > battle->enemy.max_hp) {
                battle->enemy.current_hp = battle->enemy.max_hp;
            }
        }
    } else if (strcmp(card->name, "Aggrieve") == 0) {
        const bool breaksShield =
            initialPlayerShield > 0 &&
            card->power + attackBonus >= initialPlayerShield;
        enemy_attack_player(
            battle, (breaksShield ? 12 : card->power) + attackBonus, true);
        if (breaksShield) {
            battle->mc->sp -= 3;
            if (battle->mc->sp < 0) battle->mc->sp = 0;
            battle->enemy.current_hp += 5;
            if (battle->enemy.current_hp > battle->enemy.max_hp) {
                battle->enemy.current_hp = battle->enemy.max_hp;
            }
        }
    } else if (strcmp(card->name, "Scamper and Counter") == 0) {
        const bool dodgedPlayerAttack =
            battle->has_previous_player_card &&
            battle->previous_player_card_slot == slotIndex - 1 &&
            battle->previous_player_card.type == CARD_ATTACK;
        enemy_attack_player(battle,
                            (dodgedPlayerAttack ? 8 : card->power) + attackBonus,
                            true);
    } else if (strcmp(card->name, "Glottonous") == 0 ||
               strcmp(card->name, "Gluttonous") == 0) {
        for (int hit = 0; hit < 2 && check_battle_end(battle) == 0; hit++) {
            enemy_attack_player(battle, card->power + attackBonus, hit == 0);
        }
    } else if (strcmp(card->name, "Tendril Flurry") == 0) {
        for (int hit = 0; hit < 4 && check_battle_end(battle) == 0; hit++) {
            enemy_attack_player(battle, card->power + attackBonus, hit == 0);
        }
    } else if (strcmp(card->name, "Riposte") == 0) {
        for (int hit = 0; hit < 3 && check_battle_end(battle) == 0; hit++) {
            enemy_attack_player(battle, card->power + attackBonus, hit == 0);
        }
    } else if (card->type == CARD_ATTACK) {
        enemy_attack_player(battle, card->power + attackBonus, true);
    }
}

void resolve_combat_turn(Battle *battle) {
    if (!are_action_slots_filled(battle)) return;
    battle->next_round_draw = 0;
    for (int i = 0; i < BOARD_SLOTS; i++) {
        resolve_player_card_slot(battle, i);
        resolve_enemy_card_slot(battle, i);
        if (check_battle_end(battle) != 0) return;
    }
}

//added 11/22/26: this function processes the active buffs and debuffs for a given fighter,
//applying their effects and decrementing their durations. in simple terms, it handles the ongoing effects of status conditions like regeneration or poison.
static void process_fighter_statuses(Fighter *fighter) {
    if (fighter->active_buff.status == STATUS_BUFF &&
        fighter->active_buff.id != BUFF_NONE && fighter->active_buff.duration > 0) {
        if (fighter->active_buff.id == BUFF_REGENERATION &&
            fighter->active_buff.value > 0) {
            fighter->current_hp += fighter->active_buff.value;
            if (fighter->current_hp > fighter->max_hp) {
                fighter->current_hp = fighter->max_hp;
            }
        }
        fighter->active_buff.duration--;
        if (fighter->active_buff.duration <= 0) {
            fighter->active_buff.status = STATUS_NONE;
            fighter->active_buff.id = BUFF_NONE;
            fighter->active_buff.duration = 0;
            fighter->active_buff.value = 0;
        }
    }

    if (fighter->active_debuff.status == STATUS_DEBUFF &&
        fighter->active_debuff.id != DEBUFF_NONE &&
        fighter->active_debuff.duration > 0 &&
        ((fighter->active_debuff.id != DEBUFF_BLEEDING &&
          fighter->active_debuff.id != DEBUFF_HEAVY_BLEEDING) ||
         fighter->current_hp > 0)) {
        switch (fighter->active_debuff.id) {
            case DEBUFF_BLEEDING:
                if (fighter->active_debuff.value > 0) {
                    apply_damage_to_fighter(fighter,
                                            fighter->active_debuff.value);
                    fighter->active_debuff.value--;
                }
                break;
            case DEBUFF_HEAVY_BLEEDING:
                apply_damage_to_fighter(fighter, HEAVY_BLEEDING_TURN_DAMAGE);
                break;
            case DEBUFF_BURNING:
                apply_damage_to_fighter(fighter, 3);
                break;
            case DEBUFF_BLAZING:
                if (fighter->active_debuff.value > 0) {
                    apply_damage_to_fighter(fighter,
                                            fighter->active_debuff.value);
                }
                break;
            case DEBUFF_POISONED:
                apply_damage_to_fighter(fighter, 2);
                break;
            case DEBUFF_POISON:
                if (fighter->active_debuff.value > 0) {
                    apply_damage_to_fighter(fighter,
                                            fighter->active_debuff.value);
                }
                break;
            case DEBUFF_FRAGILE:
            case DEBUFF_FEAR:
            case DEBUFF_NONE:
                break;
        }
        fighter->active_debuff.duration--;
        if (fighter->active_debuff.duration <= 0) {
            fighter->active_debuff.status = STATUS_NONE;
            fighter->active_debuff.id = DEBUFF_NONE;
            fighter->active_debuff.duration = 0;
            fighter->active_debuff.value = 0;
        }
    }
}

static void apply_buff_to_fighter(Fighter *target, BuffID id, int duration, int value) {
    BuffEffect *slot = &target->active_buff;
    if (slot->status == STATUS_BUFF && slot->id == id) {
        slot->duration += duration;
        slot->value += value;
    } else {
        *slot = (BuffEffect){STATUS_BUFF, id, duration, value};
    }
}

static void apply_debuff_to_fighter(Fighter *target, DebuffID id, int duration, int value) {
    DebuffEffect *slot = &target->active_debuff;
    const bool adding_bleeding =
        id == DEBUFF_BLEEDING && slot->status == STATUS_DEBUFF &&
        (slot->id == DEBUFF_BLEEDING || slot->id == DEBUFF_HEAVY_BLEEDING);
    if (slot->status == STATUS_DEBUFF && (slot->id == id || adding_bleeding)) {
        slot->duration += duration;
        slot->value += value;
    } else {
        *slot = (DebuffEffect){STATUS_DEBUFF, id, duration, value};
    }

    if (id == DEBUFF_BLEEDING &&
        slot->id == DEBUFF_BLEEDING &&
        slot->value > HEAVY_BLEEDING_STACK_THRESHOLD) {
        slot->id = DEBUFF_HEAVY_BLEEDING;
    }
}

// Evaluates active buff and debuff slots for both player and enemy and decrements duration counters
void apply_status_effects(Battle *battle) {
    process_fighter_statuses(&battle->mc->player);
    if (check_battle_end(battle) != 0) return;
    process_fighter_statuses(&battle->enemy);
}

// Advances the round, returning spent cards to the discard pile and drawing.
void advance_round(Battle *battle) {
    apply_status_effects(battle);
    if (check_battle_end(battle) != 0) return;

    for (int i = 0; i < BOARD_SLOTS; i++) {
        if (battle->player_slots[i].is_active) {
            if (!battle->player_slots[i].is_once_per_encounter) {
                if (battle->discard_pile.count < MAX_DECK) {
                    battle->discard_pile.card[battle->discard_pile.count] = battle->player_slots[i];
                    battle->discard_pile.count++;
                }
            }
            // resets slot
            battle->player_slots[i] = create_empty_card();
        }
    }
    battle->has_previous_player_card = false;
    battle->previous_player_card = create_empty_card();
    battle->previous_player_card_slot = -1;

    if (battle->replenish_all_next_round) {
        for (int i = 0; i < battle->discard_pile.count; i++) {
            battle->draw_pile.card[battle->draw_pile.count++] =
                battle->discard_pile.card[i];
        }
        battle->discard_pile.count = 0;
        for (int i = 0; i < battle->removed_once_pile.count; i++) {
            battle->draw_pile.card[battle->draw_pile.count++] =
                battle->removed_once_pile.card[i];
        }
        battle->removed_once_pile.count = 0;
        battle->replenish_all_next_round = false;
        shuffle_deck(&battle->draw_pile);
    }

    const int roundDraw = 1 + battle->next_round_draw +
                          (battle->magpie_draw_next_round ? 1 : 0);
    battle->next_round_draw = 0;
    battle->magpie_draw_next_round = false;
    draw_cards(battle, roundDraw);
    battle->round_number++;
    generate_enemy_move(battle);
}

// this function checks the battle state to determine
// if the player has won, lost, or if the battle is still ongoing.
int check_battle_end(const Battle *battle) {
    if (battle->enemy.current_hp <= 0) {
        return 1; // player victory
    }
    if (battle->mc->player.current_hp <= 0) {
        return 2; // player defeat
    }
    return 0;     // ongoing
}