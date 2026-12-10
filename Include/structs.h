#ifndef TYPES_H
#define TYPES_H

#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

// were using these as global constants to avoid hardcoding
// values later on (we might add more later on i think)
#define BOARD_SLOTS 4
#define MAX_HAND 10
#define MAX_DECK 30
#define MAX_NAME 32
#define CARD_RARITY_COUNT 5
#define MAX_DATABASE_CARDS 500
#define SHOP_OFFER_COUNT 3

// screen
typedef enum {
    SCREEN_MENU,
    SCREEN_STARTER,
    SCREEN_REWARD,
    SCREEN_GAMEPLAY,
    SCREEN_BATTLE,
    SCREEN_SHOP,
    SCREEN_CAMP,
    SCREEN_EVENT,
    SCREEN_MAP
} GameScreen;

typedef enum {
    MC_SPRITE_IDLE,
    MC_SPRITE_EFFECT,
    MC_SPRITE_ATTACK,
    MC_SPRITE_DAMAGED
} MCSpritePose;

typedef enum {
    EVENT_OBELISK_OPENING,
    EVENT_OBELISK_TURN_AWAY,
    EVENT_OBELISK_REVEAL,
    EVENT_OBELISK_ATTACK_DUST,
    EVENT_OBELISK_ATTACK_SP,
    EVENT_OBELISK_LOOK_BACK,
    EVENT_OBELISK_LEAVE_FEAR,
    EVENT_VINES_OPENING,
    EVENT_VINES_CHOICES,
    EVENT_VINES_POISONED,
    EVENT_VINES_FIRE,
    EVENT_VINES_CUT
} RandomEventStage;

// the 3 types of cards
typedef enum {
    CARD_ATTACK,
    CARD_SHIELD,
    CARD_EFFECT
} CardType;

//replenish = return to deck

/* 5 STAR CARDS 

5th Degree Cut
Once per encounter
Deal 15 Damage. If this attack breaks the enemy’s shield, gain 4 stacks of Blue fire.

Laser Flash
Once per encounter
Deal 20 Damage. If this attack breaks the enemy’s shield, apply 3 stacks of Burning.

Genesis
Once per Encounter
Sacrifice 15 health. On the next round, replenish every card from the graveyard (including removed Once-per-Encounter cards).

Fate’s Alignment
Replenishable
If the attack after this card is one of the player’s attack cards, Deal 10 Magic Damage + The card after’s total Damage.


4 STAR CARDS

Tipped Slash
Replenishable
Deal 12 Physical Damage, apply 5 stacks of Poisoned.

Ultimate Regeneration
Replenishable
Gain 10 Shield and gain 6 stacks of Regeneration.

Signal Jammer
Replenishable
Next turn, any enemy card is replaced by Weak attack.

Blazing Fury
Replenishable
Deal 5x2 Physical Damage, if the enemy has burning, convert it to blazing

3 STAR CARDS

Double-Up
Replenishable
Replay the card before this one if it was one of your own cards.

Bracing Stance
Replenishable
Double your current Shield if you have any type of buff.

Counterattack
Replenishable
Deal 7 Damage. If the card before this is an enemy attack card, Deal 14 Physical Damage and Gain 6 Shield.

Magpie
Once-per-Encounter
Sacrifice 7 health, Draw any card from the deck into your hand on the next round.

Heavy Blow
Replenishable
Deal 14 Damage, if the card after this is an enemy attack card, it is cancelled.

Superguard
Replenishable
Regain 5 Health, Gain 10 Shield, and also gain 10 absorption.

Swift-Steps
Replenishable
If the card after this is an enemy attack card, Dodge it and gain 5 Shield.



Awaken
Once-per-encounter
If your health is lower than your enemy’s Gain 5 additional damage to all attack cards for the rest of the encounter.

2 STAR CARDS

Upwards Slash
Replenishable
Deal 7 Damage, if this attack breaks the enemy’s shield, deal 3 stacks of Bleeding.


Deep-Cut
Replenishable
Inflict 2 bleeding

Shatter Strike
Replenishable
Deal 5 Damage, If this attack breaks the enemy’s shield, deal 14 Damage instead.

Double Attack
Replenishable
Deal 6x2 Damage.

Pressure Points
Replenishable
Deal 4 Damage. If the enemy does not have any Shield, Deal 8 Damage instead.

Raise Attack
Replenishable
Raise the attack of any damaging card by 1 for the rest of the encounter.

Fury Slashes
Replenishable
Deal 3x3 Damage. Any attack that damages the enemy’s Shield reduces their buff stack by 1, if the enemy has any type of buff.

1 STAR CARDS

Self-Heal
Replenishable
Heal 7 Health.

Cleanse
Replenishable
Remove any debuff you have.

Block
Replenishable
Gain 5 Shield.

Basic Slash
Replenishable
Deal 5 Damage

Hollowed Embers
Replenishable
Deal 4 Damage and Give the enemy 2 Stacks of Burning.

Dodge
Replenishable
If the card after this is an enemy attack card, negate it.

Parry
Replenishable
Deal 6 damage, If the card after this is an enemy attack card, gain 5 Shield.

Open Strike
Once-per-encounter
If the card after this one is NOT an enemy attack card, Deal 10 Damage.

Diversion
Replenishable
negate the enemy’s next card, If it was an enemy attack card, gain 5 Health.

Soften
Replenishable
Give the enemy 2 stacks of Fragile.

Weak Attack
Replenishable
Deal 3 Damage.

Cower
Once-per-Encounter
Gain 2 stacks of Fear.

*/
typedef enum {
    BATTLE_CARD_EMPTY = -1,
    /* Keep these four aligned with the current quick-battle option indexes. */
    BATTLE_CARD_BASIC_SLASH,
    BATTLE_CARD_DEEP_CUT,
    BATTLE_CARD_SELF_HEAL,
    BATTLE_CARD_BLOCK,
    BATTLE_CARD_5TH_DEGREE_CUT,
    BATTLE_CARD_LASER_FLASH,
    BATTLE_CARD_GENESIS,
    BATTLE_CARD_FATES_ALIGNMENT,
    BATTLE_CARD_TIPPED_SLASH,
    BATTLE_CARD_ULTIMATE_REGENERATION,
    BATTLE_CARD_SIGNAL_JAMMER,
    BATTLE_CARD_BLAZING_FURY,
    BATTLE_CARD_DOUBLE_UP,
    BATTLE_CARD_BRACING_STANCE,
    BATTLE_CARD_COUNTERATTACK,
    BATTLE_CARD_MAGPIE,
    BATTLE_CARD_HEAVY_BLOW,
    BATTLE_CARD_SUPERGUARD,
    BATTLE_CARD_SWIFT_STEPS,
    BATTLE_CARD_AWAKEN,
    BATTLE_CARD_DOUBLE_ATTACK,
    BATTLE_CARD_PRESSURE_POINTS,
    BATTLE_CARD_RAISE_ATTACK,
    BATTLE_CARD_FURY_SLASHES,
    BATTLE_CARD_CLEANSE,
    BATTLE_CARD_BASIC_SLASH_1_STAR,
    BATTLE_CARD_HOLLOWED_EMBERS,
    BATTLE_CARD_DODGE,
    BATTLE_CARD_PARRY,
    BATTLE_CARD_OPEN_STRIKE,
    BATTLE_CARD_DIVERSION,
    BATTLE_CARD_SOFTEN,
    BATTLE_CARD_WEAK_ATTACK,
    BATTLE_CARD_COWER,
    BATTLE_CARD_COUNT
} BattleCardType;

// available buff and debuff types
typedef enum {
    STATUS_NONE = 0,
    STATUS_BUFF,
    STATUS_DEBUFF
} StatusID;

/*BUFFS

Regeneration - Heal health based on stack amount.

Absorption - Block [The stack number] Damage and remove any stack amount of this buff.

Blue Fire - If you have this effect, any attack dealt to the enemy will apply 1 stack of Blazing to the enemy.
*/

typedef enum {
    BUFF_NONE = 0,
    BUFF_REGENERATION,
    BUFF_ABSORPTION,
    BUFF_BLUE_FIRE
} BuffID;


/*DEBUFFS

Bleeding - take damage at turn end based on stack amount.

Heavy Bleeding - if you have more than 6 bleeding, it transforms into this 
and does NOT change back to normal bleeding even if the stack is under 6.

Take 5 Damage at turn end. also take stack amount of damage when user uses an attack card.
gaining bleed while under heavy bleeding will increase heavy bleeding stack instead

Burning - (ow ouch ouwchie ow) At the end of every turn, if you have any number stack of this debuff, take 3 damage.

Blazing - (YEOWCH) At the end of every turn, if you have any number stack of this debuff, take stack amount of damage.

Its like heavy bleeding, If you have 8 + Stacks of burning, it turns into blazing.

Poisoned - Reduce amount of damage dealt of cards used by user by 1. At the end of every turn, if you have any number stack of this debuff, take 2 damage.

Fragile - If attacked with this debuff and you have no shield, any enemy damage taken is multiplied by 2.

Fear - If your Health is lower than your opponent’s, you receive +3 damage from every enemy attack card.
*/
typedef enum {
    DEBUFF_NONE = 0,
    DEBUFF_POISON,
    DEBUFF_BURNING,
    DEBUFF_BLEEDING,
    DEBUFF_HEAVY_BLEEDING,
    DEBUFF_BLAZING,
    DEBUFF_POISONED,
    DEBUFF_FRAGILE,
    DEBUFF_FEAR
} DebuffID;

/*Enemy Exclusive Attacks

Glare
Do Nothing

Bite
Deal 4 damage


Chomp
Deal 5 damage


Slice
Deal 6 Damage

Serrated Slice
Deal 4 damage. Unless Blocked, this attack will also inflict bleeding 3

Judgement
Deal 2, 3, 4, 5, 6, 8, 10, 11, 12, 14, 16, or 25 damage

Forward Cleave
Deal 8 damage. Unless blocked, inflict heavy bleeding 2

Puncture
Deal 5 damage, if this breaks the player’s shield, deal 14 instead.

Scamper and Counter
If the card before this is a player attack card, dodge it and deal 8 damage, otherwise deal 2 damage

Glottonous
Deal 7x2 damage

Tendril Flurry
Deal 4 x 4 damage


Sudden Strike
Deal 5 damage, If this breaks the player’s shield, deal 10 damage instead and give the player 2 Fragile

Gloom
Inflict fear 3 onto the player


Soul Charge
Deal 5 Damage, Unless this hits the player’s block, remove 3 soul points and replenish 5 hp

Aggrieve 
Deal 8 Damage, If this breaks the player’s shield, deal 12 damage instead, remove 3 soul points and replenish 5 hp

Entice
Return 2 cards to the player’s deck. Enemy gets fragile 1

Psychonaut
If the player has a buff ,remove the player’s buff and inflict the player with fear 2. If no buff exists the enemy gains fragile 2

Riposte
Deal 8x3 Damage
*/
typedef enum {
    ENEMY_SCUTTLEBUG,
    ENEMY_SPIRR,
    ENEMY_MANTI,
    ENEMY_GEIN,
    ENEMY_DANGER,
    ENEMY_BUBONIC_PLANT,
    ENEMY_COUNT
} EnemyID;

typedef enum {
    ENEMY_SPRITE_IDLE,
    ENEMY_SPRITE_ATTACK,
    ENEMY_SPRITE_DAMAGED,
    ENEMY_SPRITE_POSE_COUNT
} EnemySpritePose;

typedef struct {
    EnemyID id;
    const char *name;
    int min_hp;
    int max_hp;
    Rectangle sprite_sources[ENEMY_SPRITE_POSE_COUNT];
    float display_height;
} EnemyDefinition;

typedef struct {
    StatusID status;
    BuffID id;
    int duration;
    int value;
} BuffEffect;

typedef struct {
    StatusID status;
    DebuffID id;
    int duration;
    int value;
} DebuffEffect;

// the struct for our CARDS this one holds the stats for
// each unique card that we will be coming up with
typedef struct {
    char name[MAX_NAME];
    CardType type;
    int power;
    int rarity; // Star rarity from 1 to 5.
    bool is_once_per_encounter;
    int is_active;
    int price;
} Card;

// fighter struct containing dedicated buff and debuff slots
typedef struct {
    char name[MAX_NAME];
    int max_hp;
    int current_hp;
    int shield;
    BuffEffect active_buff;
    DebuffEffect active_debuff;
} Fighter;

// this struct is for the main character (MC) and holds the player fighter
typedef struct {
    Fighter player;
    int sp;
    DebuffEffect nextEncounterDebuff;
} MC;

// this struct represents card collections
typedef struct {
    Card card[MAX_DECK];
    int count;
} Deck;

// this struct represents the state of a battle, including player and enemy fighters, card slots, draw and discard piles, hand, round number, and next round draw count
typedef struct {
    MC *mc;
    EnemyID enemy_id;
    Fighter enemy;
    Card player_slots[BOARD_SLOTS];
    Card enemy_slots[BOARD_SLOTS];
    bool negated_player_slots[BOARD_SLOTS];
    Deck draw_pile;
    Deck discard_pile;
    Deck removed_once_pile;
    Card hand[MAX_HAND];
    Card previous_player_card;
    int hand_count;
    int round_number;
    int previous_player_card_slot;
    int next_round_draw;
    int encounter_attack_bonus;
    int enemy_attack_bonus;
    int enemy_pattern_index;
    bool has_previous_player_card;
    bool replenish_all_next_round;
    bool magpie_draw_next_round;
    bool weaken_next_enemy_cards;
} Battle;

typedef struct {
    int shopOfferIndices[SHOP_OFFER_COUNT];
    bool shopOfferPurchased[SHOP_OFFER_COUNT];
    bool shopCardPurchased[MAX_DATABASE_CARDS];
    bool shopOffersInitialized;
    int shopRefreshCount;
    int shopkeeperExpression;
    char shopMessage[96];
    char shopDialogue[96];
    int campSelectedCard;
    char campStatusMsg[128];
    RandomEventStage randomEventStage;
} SpecialTilesState;

#endif