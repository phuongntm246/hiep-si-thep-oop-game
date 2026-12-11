#pragma once

#include "ResourceCache.h"

#include <game/app/Geometry.h>

#include <raylib.h>

#include <string>
#include <vector>

namespace game::ui {

// Colour palette shared by every view (one place to restyle the game).
namespace theme {
inline constexpr Color background{18, 20, 30, 255};
inline constexpr Color backgroundTop{34, 30, 52, 255};
inline constexpr Color panel{36, 38, 56, 255};  // opaque: a dialog stacked on another must hide it
inline constexpr Color panelBorder{92, 96, 140, 255};
inline constexpr Color text{236, 232, 220, 255};
inline constexpr Color textDim{150, 150, 165, 255};
inline constexpr Color gold{240, 196, 80, 255};
inline constexpr Color hp{212, 64, 64, 255};
inline constexpr Color hpBack{70, 24, 28, 255};
inline constexpr Color block{90, 150, 230, 255};
inline constexpr Color energy{250, 170, 60, 255};
inline constexpr Color good{110, 200, 120, 255};
inline constexpr Color bad{230, 90, 80, 255};
inline constexpr Color accent{170, 120, 240, 255};
inline constexpr Color button{64, 70, 110, 255};
inline constexpr Color buttonHover{92, 100, 156, 255};
inline constexpr Color buttonDisabled{48, 48, 58, 255};
inline constexpr Color shade{0, 0, 0, 160};
}  // namespace theme

// Thin drawing helpers over raylib (text always uses the cache's baked fonts at their native size).
namespace draw {

Rectangle rl(const app::Rect& r);
Vector2 rl(app::Vec2 v);
app::Rect rect(float x, float y, float w, float h);

Vector2 measure(const ResourceCache& res, FontRole role, const std::string& text);
void text(const ResourceCache& res, FontRole role, const std::string& text, Vector2 topLeft, Color color);
void textCentered(const ResourceCache& res, FontRole role, const std::string& text, Vector2 center, Color color);
void textInBox(const ResourceCache& res, FontRole role, const std::string& text, const app::Rect& box, Color color);
// Word-wrapped (UTF-8 safe: breaks only at spaces) and horizontally centred when `center`; returns height used.
float wrapped(const ResourceCache& res, FontRole role, const std::string& text, const app::Rect& box, Color color,
              bool center);
std::vector<std::string> wrapLines(const ResourceCache& res, FontRole role, const std::string& text, float maxWidth);

void panel(const app::Rect& r, Color fill = theme::panel, Color border = theme::panelBorder);
void shadeScreen(Color color = theme::shade);
void bar(const app::Rect& r, int value, int max, Color fill, Color back);
void backgroundGradient();

}  // namespace draw
}  // namespace game::ui
