#include "../Include/UI.h"
#include <stddef.h>

void DrawCenteredText(Rectangle bounds, const char *text, int fontSize, Color color)
{
    const int textWidth = MeasureText(text, fontSize);
    const int textX = (int)(bounds.x + (bounds.width - textWidth) / 2);
    const int textY = (int)(bounds.y + (bounds.height - fontSize) / 2);
    DrawText(text, textX, textY, fontSize, color);
}

bool DrawClearButton(Rectangle bounds, const char *text, int fontSize, Color textColor, Color pressColor)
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

Rectangle MapTileIconSource(MapTileType tileType)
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

void DrawSoulPointCounter(Texture2D icon, int soulPoints, Rectangle areaBounds)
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

void DrawHealthBar(Rectangle bounds, const char *label, int currentHealth,
                   int maxHealth, int shield, Color fillColor)
{
    const int safeShield = shield > 0 ? shield : 0;
    const float safeMaxHealth = maxHealth > 0 ? (float)maxHealth : 0.0f;
    const float totalCapacity = safeMaxHealth + (float)safeShield;
    float healthWidth = totalCapacity > 0.0f
                            ? bounds.width * (float)currentHealth / totalCapacity
                            : 0.0f;
    float shieldWidth = totalCapacity > 0.0f
                            ? bounds.width * (float)safeShield / totalCapacity
                            : 0.0f;
    if (healthWidth < 0.0f) healthWidth = 0.0f;
    if (healthWidth > bounds.width) healthWidth = bounds.width;
    if (shieldWidth < 0.0f) shieldWidth = 0.0f;
    if (shieldWidth > bounds.width - healthWidth) {
        shieldWidth = bounds.width - healthWidth;
    }

    DrawRectangleRec(bounds, DARKGRAY);
    DrawRectangleRec((Rectangle){bounds.x, bounds.y, healthWidth, bounds.height},
                     fillColor);
    DrawRectangleRec((Rectangle){bounds.x + healthWidth, bounds.y, shieldWidth,
                                 bounds.height}, BLUE);
    DrawRectangleLinesEx(bounds, 2.0f, WHITE);
    const char *healthText = safeShield > 0
                                 ? TextFormat("%s: %d / %d  Shield: %d", label,
                                              currentHealth, maxHealth, safeShield)
                                 : TextFormat("%s: %d / %d", label, currentHealth,
                                              maxHealth);
    DrawCenteredText(bounds, healthText, 18, WHITE);
}

static const char *buff_name(BuffID id)
{
    switch (id) {
        case BUFF_REGENERATION: return "REGEN";
        case BUFF_NONE: return "-";
    }
    return "-";
}

static void draw_status_slot(Rectangle bounds, const char *statusName, int duration,
                             bool active)
{
    DrawRectangleRec(bounds, Fade(DARKGRAY, 0.85f));
    DrawRectangleLinesEx(bounds, 2.0f, LIGHTGRAY);
    DrawCenteredText((Rectangle){bounds.x + 1.0f, bounds.y + 14.0f,
                                 bounds.width - 2.0f, 16.0f},
                     statusName, 10, WHITE);
    if (active) {
        DrawCenteredText((Rectangle){bounds.x, bounds.y + 31.0f,
                                     bounds.width, 13.0f},
                         TextFormat("%d", duration), 10, WHITE);
    }
}

static void draw_debuff_slot(Rectangle bounds, int duration, bool active)
{
    DrawRectangleRec(bounds, Fade(DARKGRAY, 0.85f));
    DrawRectangleLinesEx(bounds, 2.0f, LIGHTGRAY);
    if (active) {
        const float circleSize = 32.0f;
        const Rectangle circleBounds = {
            bounds.x + (bounds.width - circleSize) / 2.0f,
            bounds.y + (bounds.height - circleSize) / 2.0f,
            circleSize,
            circleSize
        };
        DrawCircle((int)(bounds.x + bounds.width / 2.0f),
                   (int)(bounds.y + bounds.height / 2.0f), circleSize / 2.0f, RED);
        DrawCenteredText(circleBounds, TextFormat("%d", duration), 14, WHITE);
    } else {
        DrawCenteredText(bounds, "-", 10, WHITE);
    }
}

void DrawStatusIndicators(Rectangle healthBarBounds, const Fighter *fighter)
{
    const float slotSize = 48.0f;
    const float gap = 6.0f;
    const float startX = healthBarBounds.x + (healthBarBounds.width - 2.0f * slotSize - gap) / 2.0f;
    const float y = healthBarBounds.y + healthBarBounds.height + 6.0f;
    const bool hasBuff = fighter->active_buff.status == STATUS_BUFF &&
                         fighter->active_buff.id != BUFF_NONE &&
                         fighter->active_buff.duration > 0;
    const bool hasDebuff = fighter->active_debuff.status == STATUS_DEBUFF &&
                           fighter->active_debuff.id != DEBUFF_NONE &&
                           fighter->active_debuff.duration > 0;

    draw_status_slot((Rectangle){startX, y, slotSize, slotSize},
                     buff_name(hasBuff ? fighter->active_buff.id : BUFF_NONE),
                     fighter->active_buff.duration, hasBuff);
    draw_debuff_slot((Rectangle){startX + slotSize + gap, y, slotSize, slotSize},
                     fighter->active_debuff.duration, hasDebuff);
}

bool DrawButton(Rectangle bounds, const char *text, int fontSize, Color baseColor, Color hoverColor, Color pressColor, Color textColor)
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

void DrawMapTile(Texture2D tileSheet, Texture2D grayscaleTileSheet, Texture2D iconSheet,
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
        DrawCenteredText(labelBounds, label, 10, completed ? LIGHTGRAY : WHITE);
    }

    if (selectable) {
        DrawRectangleLinesEx(bounds, 2.0f, GOLD);
    }
}