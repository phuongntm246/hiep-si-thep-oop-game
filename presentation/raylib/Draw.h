#pragma once

#include "ResourceCache.h"

#include <game/app/Geometry.h>
#include <game/core/Types.h>

#include <raylib.h>

#include <string>
#include <vector>

namespace game::ui {

// Colour palette shared by every view (one place to restyle the game): dark-fantasy, warm gold accents.
namespace theme {
inline constexpr Color background{13, 12, 20, 255};
inline constexpr Color backgroundTop{38, 30, 54, 255};
inline constexpr Color panel{34, 31, 48, 255};  // opaque: a dialog stacked on another must hide it
inline constexpr Color panelBorder{112, 98, 142, 255};
inline constexpr Color text{240, 234, 218, 255};
inline constexpr Color textDim{158, 152, 170, 255};
inline constexpr Color gold{244, 200, 92, 255};
inline constexpr Color hp{214, 58, 62, 255};
inline constexpr Color hpBack{58, 20, 26, 255};
inline constexpr Color block{96, 164, 240, 255};
inline constexpr Color energy{255, 176, 64, 255};
inline constexpr Color good{118, 214, 128, 255};
inline constexpr Color bad{238, 92, 80, 255};
inline constexpr Color accent{176, 128, 246, 255};
inline constexpr Color button{66, 60, 104, 255};
inline constexpr Color buttonHover{98, 88, 158, 255};
inline constexpr Color buttonDisabled{48, 46, 58, 255};
inline constexpr Color shade{0, 0, 0, 170};
// Added with the visual refresh.
inline constexpr Color ink{9, 8, 14, 255};            // outlines, text on bright fills
inline constexpr Color panelTop{50, 45, 70, 255};     // top of the default panel gradient
inline constexpr Color highlight{255, 255, 255, 34};  // inner top edge of raised surfaces
inline constexpr Color number{255, 220, 120, 255};    // numbers inside rich text
inline constexpr Color upgraded{140, 240, 140, 255};  // upgraded card names / values
inline constexpr Color strength{240, 130, 60, 255};
inline constexpr Color weak{160, 190, 100, 255};
inline constexpr Color vulnerable{222, 96, 176, 255};
inline constexpr Color parchment{226, 210, 178, 255};

Color rarity(core::Rarity rarity);     // trim/gem colour: basic grey, common silver, uncommon blue, rare gold
Color cardType(core::CardType type);   // attack red, skill blue, power purple
Color status(core::StatusType type);
Color lighten(Color c, float amount);  // amount 0..1 towards white
Color darken(Color c, float amount);   // amount 0..1 towards black
}  // namespace theme

// Drawing helpers over raylib (text always uses the cache's baked fonts at their native size).
namespace draw {

Rectangle rl(const app::Rect& r);
Vector2 rl(app::Vec2 v);
app::Rect rect(float x, float y, float w, float h);

// --- text ---------------------------------------------------------------------------------------------
Vector2 measure(const ResourceCache& res, FontRole role, const std::string& text);
void text(const ResourceCache& res, FontRole role, const std::string& text, Vector2 topLeft, Color color);
void textCentered(const ResourceCache& res, FontRole role, const std::string& text, Vector2 center, Color color);
void textInBox(const ResourceCache& res, FontRole role, const std::string& text, const app::Rect& box, Color color);
// Centred with a dark outline/shadow so it stays readable on any background.
void textShadowed(const ResourceCache& res, FontRole role, const std::string& text, Vector2 center, Color color);
// Word-wrapped (UTF-8 safe: breaks only at spaces) and horizontally centred when `center`; returns height used.
float wrapped(const ResourceCache& res, FontRole role, const std::string& text, const app::Rect& box, Color color,
              bool center);
std::vector<std::string> wrapLines(const ResourceCache& res, FontRole role, const std::string& text, float maxWidth);
// Like wrapped(), but numbers are drawn in `numberColor` and game keywords (Giáp, Sức mạnh, Yếu, Dễ tổn
// thương, Năng lượng, Máu, Tiêu hao, Vàng) in their theme colour. Returns the height used.
float richText(const ResourceCache& res, FontRole role, const std::string& text, const app::Rect& box, Color base,
               bool center, Color numberColor = theme::number);
float richTextHeight(const ResourceCache& res, FontRole role, const std::string& text, float maxWidth);
// Text at an explicit size for content drawn under a scaling matrix (cards): `zoom` is that matrix's scale, used
// only to pick the baked font that stays sharpest. textSized is centred on `center`.
Vector2 measureSized(const ResourceCache& res, bool bold, float size, float zoom, const std::string& text);
void textSized(const ResourceCache& res, bool bold, float size, float zoom, const std::string& text, Vector2 center,
               Color color, bool shadow = false);
float richTextSized(const ResourceCache& res, float size, float zoom, const std::string& text, const app::Rect& box,
                    Color base, bool center, Color numberColor = theme::number);
float richTextHeightSized(const ResourceCache& res, float size, float zoom, const std::string& text, float maxWidth);

// --- surfaces -----------------------------------------------------------------------------------------
struct PanelStyle {
    Color top = theme::panelTop;
    Color bottom = theme::panel;
    Color border = theme::panelBorder;
    float radius = 12.0f;  // corner radius in pixels
    float shadow = 14.0f;  // drop-shadow spread in pixels (0 = none)
    float borderWidth = 2.0f;
};
// Opaque rounded panel: drop shadow, vertical gradient derived from `fill`, border and inner top highlight.
void panel(const app::Rect& r, Color fill = theme::panel, Color border = theme::panelBorder);
void panel(const app::Rect& r, const PanelStyle& style);
// Ornate metal frame on top of whatever is in `r` (double line + corner studs): titles, dialogs, card art.
void frame(const app::Rect& r, Color metal = theme::gold, float radius = 12.0f);
void softShadow(const app::Rect& r, float radius, float spread = 14.0f, float alpha = 0.5f);
void gradientRounded(const app::Rect& r, float radius, Color top, Color bottom);  // filled, vertical gradient
void roundedOutline(const app::Rect& r, float radius, float thickness, Color color);
void glow(const app::Rect& r, float radius, Color color, float size = 10.0f);  // soft halo around a rect
void glowCircle(Vector2 center, float radius, Color color, float size = 14.0f);
void radialGlow(Vector2 center, float radius, Color inner);  // filled disc fading to transparent
void shadeScreen(Color color = theme::shade);
void vignette(float strength = 0.6f);  // darkens the screen edges
// Menu/meta-screen backdrop: gradient, faint light shafts and vignette (`time` animates it; 0 = static).
void backgroundGradient();
void backdrop(float time, Color tint = theme::backgroundTop);

// --- widgets ------------------------------------------------------------------------------------------
void bar(const app::Rect& r, int value, int max, Color fill, Color back);
// Rounded bar with gloss; ratio 0..1.
void gradientBar(const app::Rect& r, float ratio, Color fill, Color back);
// Rounded label sized to its text, centred on `center`; returns its rectangle.
app::Rect pill(const ResourceCache& res, FontRole role, const std::string& text, Vector2 center, Color fill,
               Color textColor = theme::text);
// Tooltip box next to `anchor` (kept on screen). `title` may be empty; `body` is rich text and may hold '\n'.
void tooltip(const ResourceCache& res, const std::string& title, const std::string& body, app::Vec2 anchor,
             Color titleColor = theme::gold);
// Icon by name (assets/icons/<name>.png, see icons:: below); a missing icon draws a neutral glyph instead.
void icon(const ResourceCache& res, const std::string& name, Vector2 center, float size, Color tint = WHITE,
          float rotationDeg = 0.0f);
// Same with a vertical colour gradient and a dark drop shadow (illustrations, big emblems).
void iconShaded(const ResourceCache& res, const std::string& name, Vector2 center, float size, Color top,
                Color bottom, float rotationDeg = 0.0f, float alpha = 1.0f);
// Round medallion with an icon inside (relics, map nodes, pile counters).
void medallion(const ResourceCache& res, const std::string& iconName, Vector2 center, float radius, Color fill,
               Color ring, Color iconTint = WHITE);
// Same medallion holding the painted picture `artName` (ResourceCache::art) instead; the icon when it is missing.
void artMedallion(const ResourceCache& res, const std::string& artName, const std::string& iconName, Vector2 center,
                  float radius, Color fill, Color ring);
// Painted illustration centred on `center`, `height` px tall at its own aspect ratio, turned by `rotationDeg`.
void picture(const Texture2D& texture, Vector2 center, float height, Color tint = WHITE, float rotationDeg = 0.0f);

}  // namespace draw

// Icon names by content id (presentation metadata; unknown ids fall back to a generic icon of the family).
namespace icons {
std::string card(const ResourceCache& res, const std::string& cardId);
std::string enemy(const ResourceCache& res, const std::string& enemyId);
std::string relic(const ResourceCache& res, const std::string& relicId);
std::string potion(const ResourceCache& res, const std::string& potionId);
const char* status(core::StatusType type);
inline constexpr const char* kHero = "hero";
}  // namespace icons

// Painted art names (assets/art, made by tools/prepare_art.py). Every caller checks ResourceCache::art() and keeps
// its icon/drawn fallback when a picture is missing.
namespace art {
inline constexpr const char* kHero = "hero";
inline constexpr const char* kCardBack = "card_back";
inline constexpr const char* kDuelLeft = "menu_duel_left";
inline constexpr const char* kDuelRight = "menu_duel_right";
inline constexpr const char* kJournal = "journal";
inline constexpr const char* kStageMedallion = "stage_medallion";
inline constexpr const char* kRelic = "relic_generic";
inline constexpr const char* kPotion = "potion_generic";
// "enemy_<id>", or its "_phase2" picture for an enraged boss when there is one.
std::string enemy(const ResourceCache& res, const std::string& enemyId, bool phase2);
// The generic relic/potion painting for an item without its own icon; empty when the item has one.
std::string relicFor(const ResourceCache& res, const std::string& relicId);
std::string potionFor(const ResourceCache& res, const std::string& potionId);
}  // namespace art

}  // namespace game::ui
