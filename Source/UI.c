#include "../Include/UI.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

void draw_centered_text(Rectangle bounds, const char *text, int fontSize, Color color)
{
    const int textWidth = MeasureText(text, fontSize);
    const int textX = (int)(bounds.x + (bounds.width - textWidth) / 2);
    const int textY = (int)(bounds.y + (bounds.height - fontSize) / 2);
    DrawText(text, textX, textY, fontSize, color);
}

const char *card_description(const Card *card)
{
    if (strcmp(card->name, "5th Degree Cut") == 0) {
        return "Deal 15. Shield break grants 4 Blue Fire.";
    }
    if (strcmp(card->name, "Laser Flash") == 0) {
        return "Deal 20. Shield break applies 3 Burning.";
    }
    if (strcmp(card->name, "Genesis") == 0) {
        return "Lose 15 HP. Return the graveyard and removed cards next round.";
    }
    if (strcmp(card->name, "Fate's Alignment") == 0) {
        return "Deal 10, plus the next attack card's damage.";
    }
    if (strcmp(card->name, "Tipped Slash") == 0) {
        return "Deal 12 and apply 5 Poisoned.";
    }
    if (strcmp(card->name, "Ultimate Regeneration") == 0) {
        return "Gain 10 Shield and 6 Regeneration.";
    }
    if (strcmp(card->name, "Signal Jammer") == 0) {
        return "Next turn, enemy cards become Weak Attacks.";
    }
    if (strcmp(card->name, "Blazing Fury") == 0) {
        return "Deal 5 twice. Convert Burning to Blazing.";
    }
    if (strcmp(card->name, "Double-Up") == 0) {
        return "Replay the previous player card.";
    }
    if (strcmp(card->name, "Bracing Stance") == 0) {
        return "Double your Shield if you have a buff.";
    }
    if (strcmp(card->name, "Counterattack") == 0) {
        return "Deal 7; against a prior enemy attack, deal 14 and gain 6 Shield.";
    }
    if (strcmp(card->name, "Magpie") == 0) {
        return "Lose 7 HP. Draw a card next round.";
    }
    if (strcmp(card->name, "Heavy Blow") == 0) {
        return "Deal 14. Cancel the next enemy attack.";
    }
    if (strcmp(card->name, "Swift-Steps") == 0) {
        return "Dodge the next enemy attack and gain 5 Shield.";
    }
    if (strcmp(card->name, "Awaken") == 0) {
        return "If below enemy HP, gain 5 attack damage this encounter.";
    }
    if (strcmp(card->name, "Double Attack") == 0) {
        return "Deal 6 damage twice.";
    }
    if (strcmp(card->name, "Shatter Strike") == 0) {
        return "Deal 5; if it breaks Shield, deal 14 instead.";
    }
    if (strcmp(card->name, "Pressure Points") == 0) {
        return "Deal 4, or 8 if the enemy has no Shield.";
    }
    if (strcmp(card->name, "Raise Attack") == 0) {
        return "Increase your attack damage by 1 this encounter.";
    }
    if (strcmp(card->name, "Fury Slashes") == 0) {
        return "Deal 3 damage three times; hits on Shield reduce enemy buffs.";
    }
    if (strcmp(card->name, "Cleanse") == 0) {
        return "Remove your debuff.";
    }
    if (strcmp(card->name, "Dodge") == 0) {
        return "Negate the enemy attack in the next slot.";
    }
    if (strcmp(card->name, "Parry") == 0) {
        return "Deal 6; gain 5 Shield if the next enemy card attacks.";
    }
    if (strcmp(card->name, "Open Strike") == 0) {
        return "Deal 10 if the next enemy card is not an attack.";
    }
    if (strcmp(card->name, "Diversion") == 0) {
        return "Cancel the next enemy card; heal 5 if it attacks.";
    }
    if (strcmp(card->name, "Weak Attack") == 0) {
        return "Deal 3 damage.";
    }
    if (strcmp(card->name, "Cower") == 0) {
        return "Gain 2 Fear.";
    }
    if (strcmp(card->name, "Superguard") == 0) {
        return "Heal 5; gain 10 Shield and Absorption.";
    }
    if (strcmp(card->name, "Hollowed Embers") == 0) {
        return "Deal 4; apply 2 Burning.";
    }
    if (strcmp(card->name, "Soften") == 0) {
        return "Apply 2 Fragile.";
    }
    if (strcmp(card->name, "Basic Slash") == 0) {
        return card->rarity == 2
                   ? "Deal 7; apply Bleeding on shield break."
                   : "Deal 5 damage.";
    }
    if (strcmp(card->name, "Deep-Cut") == 0) {
        return "Inflict 2 Bleeding.";
    }
    if (strcmp(card->name, "Self-Heal") == 0) {
        return "Restore 7 HP.";
    }
    if (strcmp(card->name, "Block") == 0) {
        return "Gain 5 Shield.";
    }

    return "Play this card to resolve its effect.";
}

const char *enemy_card_description(const Card *card)
{
    static const struct {
        const char *name;
        const char *description;
    } descriptions[] = {
        {"Glare", "Do nothing."},
        {"Bite", "Deal 4 damage."},
        {"Chomp", "Deal 5 damage."},
        {"Slice", "Deal 6 damage."},
        {"Serrated Slice", "Deal 4; unless blocked, apply 3 Bleeding."},
        {"Judgement", "Deal a random amount of damage, from 2 to 25."},
        {"Forward Cleave", "Deal 8; unless blocked, apply 2 Heavy Bleeding."},
        {"Puncture", "Deal 5; if it breaks Shield, deal 14 instead."},
        {"Scamper and Counter",
         "Dodge the preceding player attack and deal 8; otherwise deal 2."},
        {"Glottonous", "Deal 7 damage twice."},
        {"Gluttonous", "Deal 7 damage twice."},
        {"Tendril Flurry", "Deal 4 damage four times."},
        {"Sudden Strike",
         "Deal 5; if it breaks Shield, deal 10 and apply 2 Fragile."},
        {"Gloom", "Apply 3 Fear to the player."},
        {"Soul Charge",
         "Deal 5; if unblocked, remove 3 SP and restore 5 HP."},
        {"Aggrieve",
         "Deal 8; if it breaks Shield, deal 12, remove 3 SP, and heal 5."},
        {"Entice", "Return 2 cards from the player's hand to the deck; gain 1 Fragile."},
        {"Psychonaut",
         "Remove the player's buff and apply 2 Fear; if they have no buff, gain 2 Fragile."},
        {"Block", "Gain 5 Shield."},
        {"Fury Slashes",
         "Deal 3 damage three times; hits on Shield reduce the player's buff."},
        {"Cleanse", "Remove your debuff."},
        {"Swift Steps", "Negate the next player attack and gain 5 Shield."},
        {"Basic Slash", "Deal 5 damage."},
        {"Self Heal", "Restore 7 HP."},
        {"Soften", "Apply 2 Fragile to the player."},
        {"Deep Cut", "Apply 2 Bleeding to the player."},
        {"Weak Attack", "Deal 3 damage."},
        {"Raise Attack", "Increase your attack damage by 1 this encounter."},
        {"Diversion", "Negate the next player card; heal 5 if it attacks."},
        {"Cower", "Apply 2 Fear to the player."},
        {"Dodge", "Negate the next player attack."},
        {"Open Strike", "Deal 10 if the next player card is not an attack."},
        {"Parry", "Deal 6; gain 5 Shield if the next player card attacks."},
        {"Pressure Points", "Deal 4, or 8 if the player has no Shield."},
        {"Tipped Slash", "Deal 12 and apply 5 Poisoned."},
        {"Awaken", "If below the player's HP, gain 5 attack damage this encounter."}
    };

    for (size_t i = 0; i < sizeof(descriptions) / sizeof(descriptions[0]); i++) {
        if (strcmp(card->name, descriptions[i].name) == 0) {
            return descriptions[i].description;
        }
    }
    return "Play this enemy action to resolve its effect.";
}

void draw_rarity_stars(Font font, Rectangle bounds, int rarity)
{
    static const char *starsByRarity[CARD_RARITY_COUNT] = {
        "★", "★★", "★★★", "★★★★", "★★★★★"
    };
    if (rarity < 1 || rarity > CARD_RARITY_COUNT) return;

    const float fontSize = (float)font.baseSize;
    const Vector2 textSize =
        MeasureTextEx(font, starsByRarity[rarity - 1], fontSize, 0.0f);
    const Vector2 textPosition = {
        bounds.x + (bounds.width - textSize.x) / 2.0f,
        bounds.y + (bounds.height - textSize.y) / 2.0f
    };
    DrawTextEx(font, starsByRarity[rarity - 1], textPosition,
               fontSize, 0.0f, GOLD);
}

void draw_wrapped_centered_text(Rectangle bounds, const char *text,
                                int fontSize, Color color)
{
    enum { MAX_WRAP_LINES = 16, MAX_WRAP_LINE_LENGTH = 256 };
    char lines[MAX_WRAP_LINES][MAX_WRAP_LINE_LENGTH] = {{0}};
    char line[MAX_WRAP_LINE_LENGTH] = {0};
    int lineCount = 0;
    const char *cursor = text;

    while (*cursor != '\0' && lineCount < MAX_WRAP_LINES) {
        while (*cursor == ' ') cursor++;
        if (*cursor == '\0') break;

        char word[MAX_WRAP_LINE_LENGTH];
        int wordLength = 0;
        while (cursor[wordLength] != '\0' && cursor[wordLength] != ' ' &&
               wordLength < MAX_WRAP_LINE_LENGTH - 1) {
            word[wordLength] = cursor[wordLength];
            wordLength++;
        }
        word[wordLength] = '\0';
        cursor += wordLength;

        char candidate[MAX_WRAP_LINE_LENGTH];
        snprintf(candidate, sizeof(candidate), "%s%s%s", line,
                 line[0] == '\0' ? "" : " ", word);
        if (line[0] != '\0' && MeasureText(candidate, fontSize) > bounds.width) {
            snprintf(lines[lineCount++], MAX_WRAP_LINE_LENGTH, "%s", line);
            snprintf(line, sizeof(line), "%s", word);
        } else {
            snprintf(line, sizeof(line), "%s", candidate);
        }
    }

    if (line[0] != '\0' && lineCount < MAX_WRAP_LINES) {
        snprintf(lines[lineCount++], MAX_WRAP_LINE_LENGTH, "%s", line);
    }
    if (lineCount == 0) return;

    const float lineSpacing = 3.0f;
    const float blockHeight =
        lineCount * fontSize + (lineCount - 1) * lineSpacing;
    float lineY = bounds.y + (bounds.height - blockHeight) / 2.0f;
    for (int i = 0; i < lineCount; i++) {
        if (lineY + fontSize > bounds.y + bounds.height) break;
        draw_centered_text((Rectangle){bounds.x, lineY, bounds.width,
                                     (float)fontSize},
                         lines[i], fontSize, color);
        lineY += fontSize + lineSpacing;
    }
}

bool draw_clear_button(Rectangle bounds, const char *text, int fontSize, Color textColor, Color pressColor)
{
    const bool isHovered = CheckCollisionPointRec(GetMousePosition(), bounds);
    int currentFontSize = fontSize;
    Color currentTextColor = textColor;

    if (isHovered) {
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            currentFontSize += 10;
            currentTextColor = pressColor;
        } else {
            currentFontSize += 15;
        }
    }

    const int textWidth = MeasureText(text, currentFontSize);
    const int textX = (int)(bounds.x + (bounds.width - textWidth) / 2);
    const int textY = (int)(bounds.y + (bounds.height - currentFontSize) / 2);
    DrawText(text, textX, textY, currentFontSize, currentTextColor);

    return isHovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

Rectangle map_tile_icon_source(MapTileType tileType)
{
    switch (tileType) {
        case MAP_TILE_SHOP: return (Rectangle){24.0f, 295.0f, 212.0f, 199.0f};
        case MAP_TILE_COMBAT: return (Rectangle){23.0f, 561.0f, 219.0f, 230.0f};
        case MAP_TILE_EVENT: return (Rectangle){20.0f, 814.0f, 221.0f, 220.0f};
        case MAP_TILE_CAMP: return (Rectangle){18.0f, 1094.0f, 222.0f, 222.0f};
        case MAP_TILE_MINIBOSS: return (Rectangle){28.0f, 1369.0f, 567.0f, 453.0f};
        case MAP_TILE_BOSS: return (Rectangle){18.0f, 1974.0f, 581.0f, 538.0f};
        default: return (Rectangle){0.0f, 0.0f, 0.0f, 0.0f};
    }
}

void draw_soul_point_counter(Texture2D icon, int soulPoints, Rectangle areaBounds)
{
    const int iconSize = 38;
    const int top = 10;
    const int right = 18;
    const int fontSize = 24;
    const char *count = TextFormat("%d", soulPoints);
    const int textWidth = MeasureText(count, fontSize);
    const float iconScale = (float)iconSize /
                            (float)(icon.width > icon.height ? icon.width : icon.height);
    const float iconWidth = icon.width * iconScale;
    const float iconHeight = icon.height * iconScale;
    const float areaRight = areaBounds.x + areaBounds.width - right;
    const float iconX = areaRight - iconWidth;
    const int textX = (int)iconX - 12 - textWidth;
    const Rectangle bounds = {
        (float)(textX - 10),
        areaBounds.y + top - 2,
        areaRight - (textX - 10),
        (float)(iconSize + 4)
    };
    const Rectangle iconSource = {0.0f, 0.0f, (float)icon.width, (float)icon.height};
    const Rectangle iconBounds = {
        iconX,
        areaBounds.y + top + (iconSize - iconHeight) / 2.0f,
        iconWidth,
        iconHeight
    };

    DrawRectangleRec(bounds, Fade(BLACK, 0.55f));
    DrawText(count, textX, (int)(areaBounds.y + top + (iconSize - fontSize) / 2),
             fontSize, WHITE);
    DrawTexturePro(icon, iconSource, iconBounds, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
}

void draw_health_bar(Rectangle bounds, const char *label, int currentHealth,
                   int maxHealth, int shield, Color fillColor, bool alignRight)
{
    const int safeShield = shield > 0 ? shield : 0;
    const float safeMaxHealth = maxHealth > 0 ? (float)maxHealth : 0.0f;
    const float totalCapacity = safeMaxHealth + (float)safeShield;
    DrawRectangleRec(bounds, DARKGRAY);
    const Rectangle fillBounds = {
        bounds.x + 6.0f,
        bounds.y + 6.0f,
        bounds.width - 12.0f,
        bounds.height - 12.0f
    };
    DrawRectangleRec(fillBounds, Fade(BLACK, 0.75f));
    float healthFraction = totalCapacity > 0.0f
                               ? (float)currentHealth / totalCapacity
                               : 0.0f;
    if (healthFraction < 0.0f) healthFraction = 0.0f;
    if (healthFraction > 1.0f) healthFraction = 1.0f;
    float shieldFraction = totalCapacity > 0.0f
                               ? (float)safeShield / totalCapacity
                               : 0.0f;
    if (shieldFraction > 1.0f - healthFraction) {
        shieldFraction = 1.0f - healthFraction;
    }
    DrawRectangleRec((Rectangle){fillBounds.x, fillBounds.y,
                                 fillBounds.width * healthFraction,
                                 fillBounds.height}, fillColor);
    DrawRectangleRec((Rectangle){fillBounds.x + fillBounds.width * healthFraction,
                                 fillBounds.y,
                                 fillBounds.width * shieldFraction,
                                 fillBounds.height}, BLUE);
    DrawRectangleLinesEx(bounds, 2.0f, WHITE);

    const char *healthText = TextFormat("%s: %d / %d", label, currentHealth,
                                        maxHealth);
    const int fontSize = 18;
    const int textWidth = MeasureText(healthText, fontSize);
    const int textX = alignRight
                          ? (int)(bounds.x + bounds.width - textWidth - 12.0f)
                          : (int)(bounds.x + 12.0f);
    const int textY = (int)(bounds.y + (bounds.height - fontSize) / 2.0f);
    DrawText(healthText, textX, textY, fontSize, WHITE);
    if (safeShield > 0) {
        const char *blockText = TextFormat("%d", safeShield);
        const int blockTextWidth = MeasureText(blockText, fontSize);
        const int blockTextX = alignRight
                                   ? (int)(bounds.x + 12.0f)
                                   : (int)(bounds.x + bounds.width -
                                           blockTextWidth - 12.0f);
        DrawText(blockText, blockTextX, textY, fontSize, WHITE);
    }
}

static void draw_status_slot(Rectangle bounds, int duration, bool active,
                             Texture2D baseTexture, Texture2D activeTexture,
                             Texture2D effectTexture, Rectangle effectSource,
                             bool debuff)
{
    const Rectangle baseSource = debuff
                                     ? (Rectangle){301.0f, 111.0f, 267.0f, 75.0f}
                                     : (Rectangle){17.0f, 111.0f, 267.0f, 75.0f};
    const Rectangle activeSource = debuff
                                       ? (Rectangle){301.0f, 311.0f, 267.0f, 75.0f}
                                       : (Rectangle){17.0f, 111.0f, 267.0f, 75.0f};
    DrawTexturePro(baseTexture, baseSource, bounds, (Vector2){0.0f, 0.0f},
                   0.0f, WHITE);
    if (active) {
        DrawTexturePro(activeTexture, activeSource, bounds,
                       (Vector2){0.0f, 0.0f}, 0.0f, debuff ? RED : GREEN);
        const float iconSize = 34.0f;
        const Rectangle iconBounds = {
            bounds.x + 10.0f,
            bounds.y + (bounds.height - iconSize) / 2.0f,
            iconSize,
            iconSize
        };
        DrawTexturePro(effectTexture, effectSource, iconBounds,
                       (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
        const int fontSize = 16;
        const int countY = (int)(bounds.y + (bounds.height - fontSize) / 2.0f);
        DrawText(TextFormat("%d", duration), (int)(iconBounds.x + iconSize + 12.0f),
                 countY, fontSize, WHITE);
    }
}

static void get_status_slot_bounds(Rectangle healthBarBounds, bool alignRight,
                                   Rectangle *buffBounds,
                                   Rectangle *debuffBounds)
{
    const float slotWidth = 160.0f;
    const float slotHeight = 45.0f;
    const float gap = 8.0f;
    const float groupWidth = 2.0f * slotWidth + gap;
    const float startX = alignRight
                             ? healthBarBounds.x + healthBarBounds.width - groupWidth
                             : healthBarBounds.x;
    const float y = healthBarBounds.y + healthBarBounds.height + 6.0f;
    *buffBounds = (Rectangle){startX, y, slotWidth, slotHeight};
    *debuffBounds =
        (Rectangle){startX + slotWidth + gap, y, slotWidth, slotHeight};
}

static const char *buff_status_name(BuffID id)
{
    switch (id) {
        case BUFF_REGENERATION: return "Regeneration";
        case BUFF_ABSORPTION: return "Absorption";
        case BUFF_BLUE_FIRE: return "Blue Fire";
        case BUFF_NONE:
        default: return "Buff";
    }
}

static const char *buff_status_description(BuffID id)
{
    switch (id) {
        case BUFF_REGENERATION:
            return "Restores HP at the end of each turn.";
        case BUFF_ABSORPTION:
            return "Blocks damage equal to its remaining value.";
        case BUFF_BLUE_FIRE:
            return "Your attacks apply Blazing to the enemy.";
        case BUFF_NONE:
        default:
            return "";
    }
}

static const char *debuff_status_name(DebuffID id)
{
    switch (id) {
        case DEBUFF_POISON: return "Poison";
        case DEBUFF_BURNING: return "Burning";
        case DEBUFF_BLEEDING: return "Bleeding";
        case DEBUFF_HEAVY_BLEEDING: return "Heavy Bleeding";
        case DEBUFF_BLAZING: return "Blazing";
        case DEBUFF_POISONED: return "Poisoned";
        case DEBUFF_FRAGILE: return "Fragile";
        case DEBUFF_FEAR: return "Fear";
        case DEBUFF_NONE:
        default: return "Debuff";
    }
}

static const char *debuff_status_description(DebuffID id)
{
    switch (id) {
        case DEBUFF_POISON:
            return "Takes damage equal to its value at turn end.";
        case DEBUFF_BURNING:
            return "Takes 3 damage at the end of each turn.";
        case DEBUFF_BLEEDING:
            return "Takes damage equal to its value each turn; value drops by 1.";
        case DEBUFF_HEAVY_BLEEDING:
            return "Takes 5 damage each turn and its value on your attacks.";
        case DEBUFF_BLAZING:
            return "Takes damage equal to its value at turn end.";
        case DEBUFF_POISONED:
            return "Reduces your attack damage by 1 and deals 2 damage each turn.";
        case DEBUFF_FRAGILE:
            return "Incoming damage is doubled while you have no Shield.";
        case DEBUFF_FEAR:
            return "When below enemy HP, enemy attacks deal 3 extra damage.";
        case DEBUFF_NONE:
        default:
            return "";
    }
}

static void draw_status_tooltip(const char *title, const char *description,
                                Color accent)
{
    const Vector2 mousePosition = GetMousePosition();
    const float tooltipWidth = 310.0f;
    const float tooltipHeight = 94.0f;
    float x = mousePosition.x + 14.0f;
    float y = mousePosition.y + 14.0f;
    if (x + tooltipWidth > GetScreenWidth() - 8.0f) {
        x = mousePosition.x - tooltipWidth - 14.0f;
    }
    if (y + tooltipHeight > GetScreenHeight() - 8.0f) {
        y = GetScreenHeight() - tooltipHeight - 8.0f;
    }

    const Rectangle tooltipBounds = {
        x, y, tooltipWidth, tooltipHeight
    };
    DrawRectangleRec(tooltipBounds, Fade(BLACK, 0.96f));
    DrawRectangleLinesEx(tooltipBounds, 2.0f, accent);
    DrawText(title, (int)(x + 12.0f), (int)(y + 9.0f), 18, WHITE);
    draw_wrapped_centered_text(
        (Rectangle){x + 12.0f, y + 34.0f, tooltipWidth - 24.0f,
                    tooltipHeight - 40.0f},
        description, 14, LIGHTGRAY);
}

void draw_status_indicators(Texture2D baseTexture, Texture2D activeTexture,
                          Texture2D buffIcons, Texture2D debuffIcons,
                          Rectangle healthBarBounds, const Fighter *fighter,
                          bool alignRight)
{
    Rectangle buffBounds;
    Rectangle debuffBounds;
    get_status_slot_bounds(healthBarBounds, alignRight, &buffBounds,
                           &debuffBounds);
    const bool hasBuff = fighter->active_buff.status == STATUS_BUFF &&
                         fighter->active_buff.id != BUFF_NONE &&
                         fighter->active_buff.duration > 0;
    const bool hasDebuff = fighter->active_debuff.status == STATUS_DEBUFF &&
                           fighter->active_debuff.id != DEBUFF_NONE &&
                           fighter->active_debuff.duration > 0;
    Rectangle buffSource = {0.0f, 0.0f, 200.0f, 200.0f};
    if (hasBuff && fighter->active_buff.id == BUFF_ABSORPTION) {
        buffSource.x = 200.0f;
    } else if (hasBuff && fighter->active_buff.id == BUFF_BLUE_FIRE) {
        buffSource.x = 400.0f;
    }

    Rectangle debuffSource = {0.0f, 0.0f, 200.0f, 200.0f};
    if (hasDebuff) {
        switch (fighter->active_debuff.id) {
            case DEBUFF_HEAVY_BLEEDING:
                debuffSource.x = 200.0f;
                break;
            case DEBUFF_BURNING:
                debuffSource.x = 400.0f;
                break;
            case DEBUFF_BLAZING:
                debuffSource.x = 600.0f;
                break;
            case DEBUFF_POISONED:
                debuffSource.x = 800.0f;
                break;
            case DEBUFF_FRAGILE:
                debuffSource.x = 1000.0f;
                break;
            case DEBUFF_FEAR:
                debuffSource.x = 1200.0f;
                break;
            default:
                break;
        }
    }

    draw_status_slot(buffBounds, fighter->active_buff.duration, hasBuff, baseTexture,
                     activeTexture, buffIcons, buffSource, false);
    draw_status_slot(debuffBounds, fighter->active_debuff.duration, hasDebuff, baseTexture,
                     activeTexture, debuffIcons, debuffSource, true);
}

void draw_status_tooltips(Rectangle healthBarBounds, const Fighter *fighter,
                        bool alignRight)
{
    if (fighter == NULL) return;

    Rectangle buffBounds;
    Rectangle debuffBounds;
    get_status_slot_bounds(healthBarBounds, alignRight, &buffBounds,
                           &debuffBounds);
    const Vector2 mousePosition = GetMousePosition();
    const bool hasBuff = fighter->active_buff.status == STATUS_BUFF &&
                         fighter->active_buff.id != BUFF_NONE &&
                         fighter->active_buff.duration > 0;
    const bool hasDebuff = fighter->active_debuff.status == STATUS_DEBUFF &&
                           fighter->active_debuff.id != DEBUFF_NONE &&
                           fighter->active_debuff.duration > 0;

    if (hasBuff && CheckCollisionPointRec(mousePosition, buffBounds)) {
        draw_status_tooltip(
            TextFormat("%s (%d turns)",
                       buff_status_name(fighter->active_buff.id),
                       fighter->active_buff.duration),
            buff_status_description(fighter->active_buff.id), GREEN);
    } else if (hasDebuff &&
               CheckCollisionPointRec(mousePosition, debuffBounds)) {
        draw_status_tooltip(
            TextFormat("%s (%d turns)",
                       debuff_status_name(fighter->active_debuff.id),
                       fighter->active_debuff.duration),
            debuff_status_description(fighter->active_debuff.id), RED);
    }
}

bool draw_button(Rectangle bounds, const char *text, int fontSize, Color baseColor, Color hoverColor, Color pressColor, Color textColor)
{
    const bool isHovered = CheckCollisionPointRec(GetMousePosition(), bounds);
    Color currentColor = baseColor;

    if (isHovered) {
        currentColor = IsMouseButtonDown(MOUSE_BUTTON_LEFT) ? pressColor : hoverColor;
    }

    DrawRectangleRec(bounds, currentColor);
    DrawRectangleLinesEx(bounds, 2.0f, WHITE);

    const int textWidth = MeasureText(text, fontSize);
    const int textX = (int)(bounds.x + (bounds.width - textWidth) / 2);
    const int textY = (int)(bounds.y + (bounds.height - fontSize) / 2);
    DrawText(text, textX, textY, fontSize, textColor);

    return isHovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

void draw_map_tile(Texture2D tileSheet, Texture2D grayscaleTileSheet, Texture2D iconSheet,
                 Rectangle tileSource, Rectangle iconSource, Rectangle bounds,
                 bool completed, bool selectable, const char *label)
{
    Texture2D tileTexture = completed ? grayscaleTileSheet : tileSheet;
    DrawTexturePro(tileTexture, tileSource, bounds, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);

    if (iconSource.width > 0.0f && iconSource.height > 0.0f) {
        const float maxIconSize = bounds.width * 0.68f;
        const float scale = maxIconSize / (iconSource.width > iconSource.height
                                               ? iconSource.width
                                               : iconSource.height);
        const float iconWidth = iconSource.width * scale;
        const float iconHeight = iconSource.height * scale;
        const Rectangle iconBounds = {
            bounds.x + (bounds.width - iconWidth) / 2.0f,
            bounds.y + (bounds.height - iconHeight) / 2.0f,
            iconWidth,
            iconHeight
        };
        DrawTexturePro(iconSheet, iconSource, iconBounds, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
    }

    if (label != NULL) {
        Rectangle labelBounds = {bounds.x, bounds.y + bounds.height - 24.0f,
                                 bounds.width, 20.0f};
        draw_centered_text(labelBounds, label, 10, completed ? LIGHTGRAY : WHITE);
    }

    if (selectable) {
        DrawRectangleLinesEx(bounds, 2.0f, GOLD);
    }
}