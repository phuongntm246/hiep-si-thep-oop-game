#include "widgets/Decor.h"

#include "Draw.h"

#include <game/infra/save/SettingsStore.h>

#include <algorithm>
#include <cmath>

namespace game::ui::decor {

namespace {

constexpr float kW = app::kScreenWidth;
constexpr float kH = app::kScreenHeight;
constexpr float kPi = 3.14159265f;

// raylib culls clockwise triangles; this accepts either winding.
void tri(Vector2 a, Vector2 b, Vector2 c, Color color) {
    const float cross = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    if (cross > 0.0f) {
        DrawTriangle(a, c, b, color);
    } else {
        DrawTriangle(a, b, c, color);
    }
}

// Cheap deterministic noise in [0, 1) for scenery that must not flicker between frames.
float hash(int n) noexcept {
    const float s = std::sin(static_cast<float>(n) * 127.1f + 311.7f) * 43758.547f;
    return s - std::floor(s);
}

struct Palette {
    Color top;
    Color bottom;
    Color fog;
    Color ember;
    Color spire;
    int emberCount;
};

Palette paletteOf(Mood mood) {
    switch (mood) {
        case Mood::Menu:
            return {Color{30, 22, 48, 255}, Color{9, 8, 16, 255}, Color{150, 80, 200, 255}, Color{255, 170, 70, 255},
                    Color{12, 10, 22, 255}, 46};
        case Mood::Map:
            return {Color{26, 30, 46, 255}, Color{10, 11, 18, 255}, Color{80, 120, 190, 255}, Color{210, 190, 130, 255},
                    Color{12, 13, 22, 255}, 14};
        case Mood::Rest:
            return {Color{34, 24, 40, 255}, Color{10, 8, 12, 255}, Color{230, 120, 50, 255}, Color{255, 180, 80, 255},
                    Color{14, 10, 14, 255}, 34};
        case Mood::Shop:
            return {Color{24, 38, 44, 255}, Color{9, 12, 16, 255}, Color{70, 170, 150, 255}, Color{240, 210, 120, 255},
                    Color{10, 14, 18, 255}, 16};
        case Mood::Event:
            return {Color{28, 30, 58, 255}, Color{9, 9, 18, 255}, Color{220, 180, 80, 255}, Color{255, 220, 130, 255},
                    Color{11, 11, 22, 255}, 26};
        case Mood::Victory:
            return {Color{44, 34, 30, 255}, Color{12, 10, 14, 255}, Color{240, 190, 90, 255}, Color{255, 220, 120, 255},
                    Color{16, 12, 14, 255}, 40};
        case Mood::Defeat:
            return {Color{40, 16, 22, 255}, Color{8, 6, 9, 255}, Color{170, 40, 50, 255}, Color{200, 90, 80, 255},
                    Color{12, 7, 9, 255}, 18};
    }
    return {theme::backgroundTop, theme::background, theme::accent, theme::energy, theme::background, 20};
}

void spires(Color color, float baseY, float height, int seed, float step) {
    for (int i = 0; static_cast<float>(i) * step < kW + step; ++i) {
        const float x = static_cast<float>(i) * step - step * 0.5f * hash(seed + i);
        const float h = height * (0.35f + 0.65f * hash(seed * 7 + i * 3));
        const float w = step * (0.9f + 0.8f * hash(seed * 13 + i));
        tri(Vector2{x - w, baseY}, Vector2{x + w, baseY}, Vector2{x + w * 0.2f * (hash(i + seed) - 0.5f), baseY - h},
            color);
    }
    DrawRectangleV(Vector2{0.0f, baseY - 1.0f}, Vector2{kW, kH - baseY + 1.0f}, color);
}

}  // namespace

float clamp01(float t) noexcept { return std::clamp(t, 0.0f, 1.0f); }

float easeOutCubic(float t) noexcept {
    const float u = 1.0f - clamp01(t);
    return 1.0f - u * u * u;
}

float easeOutBack(float t) noexcept {
    const float u = clamp01(t) - 1.0f;
    return 1.0f + 2.70158f * u * u * u + 1.70158f * u * u;
}

Color alpha(Color c, float a) noexcept {
    c.a = static_cast<unsigned char>(static_cast<float>(c.a) * clamp01(a));
    return c;
}

Color mix(Color a, Color b, float t) noexcept {
    const float u = clamp01(t);
    const auto channel = [u](unsigned char x, unsigned char y) {
        return static_cast<unsigned char>(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * u);
    };
    return Color{channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b), channel(a.a, b.a)};
}

app::Rect scaled(const app::Rect& r, float factor) noexcept {
    const float w = r.width * factor;
    const float h = r.height * factor;
    return app::Rect{r.x + (r.width - w) / 2.0f, r.y + (r.height - h) / 2.0f, w, h};
}

void AnimClock::tick(float dtSeconds) noexcept {
    step_ = dtSeconds * (settings_ != nullptr ? settings_->animationSpeed() : 1.0f);
    time_ += step_;
}

float AnimClock::progress(float delay, float duration) const noexcept {
    return duration > 0.0f ? clamp01((time_ - delay) / duration) : 1.0f;
}

void glow(Vector2 center, float radius, Color color) { DrawCircleGradient(center, radius, color, alpha(color, 0.0f)); }

namespace {

void embers(float time, Color color, int count) {
    for (int i = 0; i < count; ++i) {
        const float fi = static_cast<float>(i);
        const float speed = 16.0f + 34.0f * hash(i * 5 + 1);
        const float travel = std::fmod(time * speed + hash(i) * kH, kH + 40.0f);
        const float x = hash(i * 3 + 2) * kW + 18.0f * std::sin(time * (0.6f + hash(i)) + fi);
        const float y = kH + 20.0f - travel;
        const float life = 1.0f - travel / (kH + 40.0f);
        const float size = 1.2f + 2.4f * hash(i * 11 + 4);
        const float twinkle = 0.55f + 0.45f * std::sin(time * 3.0f + fi * 1.7f);
        glow(Vector2{x, y}, size * 4.0f, alpha(color, 0.16f * life * twinkle));
        DrawCircleV(Vector2{x, y}, size, alpha(color, 0.75f * life * twinkle));
    }
}

}  // namespace

void vignette(float strength) {
    const Color dark = alpha(Color{0, 0, 0, 255}, strength);
    const Color none{0, 0, 0, 0};
    const int w = static_cast<int>(kW);
    const int h = static_cast<int>(kH);
    DrawRectangleGradientH(0, 0, 260, h, dark, none);
    DrawRectangleGradientH(w - 260, 0, 260, h, none, dark);
    DrawRectangleGradientV(0, 0, w, 150, dark, none);
    DrawRectangleGradientV(0, h - 190, w, 190, none, dark);
}

void backdrop(Mood mood, float time) {
    const Palette p = paletteOf(mood);
    DrawRectangleGradientV(0, 0, static_cast<int>(kW), static_cast<int>(kH), p.top, p.bottom);
    // Slow fog banks give the flat gradient some depth.
    for (int i = 0; i < 6; ++i) {
        const float fi = static_cast<float>(i);
        const float x = std::fmod(hash(i * 9 + 3) * kW + time * (6.0f + 5.0f * fi), kW + 700.0f) - 350.0f;
        const float y = 140.0f + hash(i * 4 + 9) * 380.0f + 20.0f * std::sin(time * 0.3f + fi);
        glow(Vector2{x, y}, 300.0f + 160.0f * hash(i + 40), alpha(p.fog, 0.075f));
    }
    spires(mix(p.spire, p.top, 0.35f), kH - 110.0f, 190.0f, 3, 150.0f);
    spires(p.spire, kH - 50.0f, 120.0f, 11, 96.0f);
    embers(time, p.ember, p.emberCount);
    vignette(0.62f);
}

void dimOverlay(float amount) {
    const float a = clamp01(amount);
    DrawRectangle(0, 0, static_cast<int>(kW), static_cast<int>(kH), alpha(Color{6, 6, 14, 215}, a));
    // Faint horizontal bands read as frosted glass over the frozen scene.
    for (int y = 0; y < static_cast<int>(kH); y += 6) {
        DrawRectangle(0, y, static_cast<int>(kW), 2, alpha(Color{120, 130, 180, 10}, a));
    }
    vignette(0.5f * a);
}

void sceneFade(float enterProgress) {
    const float a = 1.0f - easeOutCubic(enterProgress);
    if (a > 0.004f) {
        DrawRectangle(0, 0, static_cast<int>(kW), static_cast<int>(kH), alpha(Color{0, 0, 0, 255}, a));
    }
}

void framedPanel(const app::Rect& r, Color accent, float opacity) {
    const Rectangle box = draw::rl(r);
    const float round = std::min(0.12f, 22.0f / std::max(1.0f, std::min(r.width, r.height)));
    DrawRectangleRounded(Rectangle{box.x + 4.0f, box.y + 8.0f, box.width, box.height}, round, 8,
                         alpha(Color{0, 0, 0, 120}, opacity));
    DrawRectangleRounded(box, round, 8, alpha(Color{22, 23, 36, 244}, opacity));
    DrawRectangleGradientV(static_cast<int>(box.x + 8.0f), static_cast<int>(box.y + 8.0f),
                           static_cast<int>(box.width - 16.0f), static_cast<int>(std::min(90.0f, box.height * 0.4f)),
                           alpha(Color{255, 255, 255, 16}, opacity), Color{255, 255, 255, 0});
    DrawRectangleRoundedLinesEx(box, round, 8, 2.0f, alpha(accent, 0.85f * opacity));
    const Rectangle inner{box.x + 6.0f, box.y + 6.0f, box.width - 12.0f, box.height - 12.0f};
    DrawRectangleRoundedLinesEx(inner, round, 8, 1.0f, alpha(accent, 0.25f * opacity));
    // Corner studs.
    const Vector2 corners[4] = {{box.x + 12.0f, box.y + 12.0f},
                                {box.x + box.width - 12.0f, box.y + 12.0f},
                                {box.x + 12.0f, box.y + box.height - 12.0f},
                                {box.x + box.width - 12.0f, box.y + box.height - 12.0f}};
    for (const Vector2& corner : corners) {
        DrawPoly(corner, 4, 5.0f, 0.0f, alpha(accent, opacity));
    }
}

void plaque(const app::Rect& r, Color fill, Color border) {
    DrawRectangleRounded(draw::rl(r), 0.5f, 8, fill);
    DrawRectangleRoundedLinesEx(draw::rl(r), 0.5f, 8, 1.5f, border);
}

void divider(Vector2 center, float halfWidth, Color color) {
    DrawRectangleGradientH(static_cast<int>(center.x - halfWidth), static_cast<int>(center.y), static_cast<int>(halfWidth),
                           2, alpha(color, 0.0f), color);
    DrawRectangleGradientH(static_cast<int>(center.x), static_cast<int>(center.y), static_cast<int>(halfWidth), 2, color,
                           alpha(color, 0.0f));
    DrawPoly(Vector2{center.x, center.y + 1.0f}, 4, 7.0f, 0.0f, color);
}

void shadowTextAt(const ResourceCache& res, FontRole role, const std::string& text, Vector2 topLeft, Color color) {
    draw::text(res, role, text, Vector2{topLeft.x + 1.0f, topLeft.y + 2.0f}, alpha(Color{0, 0, 0, 200}, color.a / 255.0f));
    draw::text(res, role, text, topLeft, color);
}

void shadowText(const ResourceCache& res, FontRole role, const std::string& text, Vector2 center, Color color) {
    const Vector2 size = draw::measure(res, role, text);
    shadowTextAt(res, role, text, Vector2{center.x - size.x / 2.0f, center.y - size.y / 2.0f}, color);
}

void titleText(const ResourceCache& res, FontRole role, const std::string& text, Vector2 center, Color color,
               Color glowColor) {
    const Vector2 size = draw::measure(res, role, text);
    const float a = color.a / 255.0f;
    glow(center, size.x * 0.62f, alpha(glowColor, 0.16f * a));
    const Vector2 at{center.x - size.x / 2.0f, center.y - size.y / 2.0f};
    for (int i = 0; i < 8; ++i) {
        const float angle = static_cast<float>(i) * kPi / 4.0f;
        draw::text(res, role, text, Vector2{at.x + 3.0f * std::cos(angle), at.y + 3.0f * std::sin(angle)},
                   alpha(glowColor, 0.22f * a));
    }
    draw::text(res, role, text, Vector2{at.x + 2.0f, at.y + 4.0f}, alpha(Color{0, 0, 0, 210}, a));
    draw::text(res, role, text, at, color);
}

void stamp(const ResourceCache& res, const std::string& text, Vector2 center, float degrees, Color color) {
    const Font& font = res.font(FontRole::Heading);
    const float size = res.fontSize(FontRole::Heading);
    const Vector2 extent = MeasureTextEx(font, text.c_str(), size, 0.0f);
    const Rectangle box{center.x, center.y, extent.x + 28.0f, extent.y + 12.0f};
    const Vector2 origin{box.width / 2.0f, box.height / 2.0f};
    DrawRectanglePro(box, origin, degrees, Color{20, 8, 10, 215});
    DrawRectanglePro(Rectangle{center.x, center.y, box.width - 6.0f, 3.0f}, Vector2{(box.width - 6.0f) / 2.0f, origin.y - 3.0f},
                     degrees, color);
    DrawRectanglePro(Rectangle{center.x, center.y, box.width - 6.0f, 3.0f},
                     Vector2{(box.width - 6.0f) / 2.0f, -origin.y + 6.0f}, degrees, color);
    DrawTextPro(font, text.c_str(), center, Vector2{extent.x / 2.0f, extent.y / 2.0f}, degrees, size, 0.0f, color);
}

namespace {

const char* assetOf(Icon which) {
    switch (which) {
        case Icon::Heart: return "heart";
        case Icon::Coin: return "coin";
        case Icon::Stairs: return "flag";
        case Icon::Potion: return "potion";
        case Icon::Relic: return "relic";
        case Icon::Swords: return "node_battle";
        case Icon::Skull: return "node_elite";
        case Icon::Crown: return "node_boss";
        case Icon::Flame: return "node_rest";
        case Icon::Bag: return "node_shop";
        case Icon::Chest: return "node_event";
        case Icon::Lock: return "lock";
        case Icon::Check: return "check";
        case Icon::Hammer: return "anvil";
        case Icon::Card: return "cards";
        case Icon::Trash: return "trash";
        case Icon::Gear: return "settings";
        case Icon::Warning: return "";
    }
    return "";
}

void glyph(Icon which, Vector2 c, float s, Color tint);

}  // namespace

void iconNamed(const ResourceCache& res, const std::string& name, Icon fallback, Vector2 center, float size, Color tint) {
    if (!name.empty() && res.icon(name) != nullptr) {
        draw::icon(res, name, Vector2{center.x + 1.0f, center.y + 2.0f}, size * 2.2f, alpha(Color{0, 0, 0, 150}, tint.a / 255.0f));
        draw::icon(res, name, center, size * 2.2f, tint);
    } else {
        glyph(fallback, center, size, tint);
    }
}

void icon(const ResourceCache& res, Icon which, Vector2 center, float size, Color tint) {
    iconNamed(res, assetOf(which), which, center, size, tint);
}

namespace {

void glyph(Icon which, Vector2 c, float s, Color tint) {
    const Color dark = mix(tint, Color{0, 0, 0, tint.a}, 0.45f);
    const Color light = mix(tint, Color{255, 255, 255, tint.a}, 0.55f);
    switch (which) {
        case Icon::Heart:
            DrawCircleV(Vector2{c.x - s * 0.45f, c.y - s * 0.3f}, s * 0.52f, tint);
            DrawCircleV(Vector2{c.x + s * 0.45f, c.y - s * 0.3f}, s * 0.52f, tint);
            tri(Vector2{c.x - s * 0.93f, c.y - s * 0.08f}, Vector2{c.x + s * 0.93f, c.y - s * 0.08f},
                Vector2{c.x, c.y + s * 0.95f}, tint);
            DrawCircleV(Vector2{c.x - s * 0.5f, c.y - s * 0.42f}, s * 0.17f, light);
            return;
        case Icon::Coin:
            DrawCircleV(c, s, dark);
            DrawCircleV(c, s * 0.84f, tint);
            DrawRing(c, s * 0.52f, s * 0.64f, 0.0f, 360.0f, 24, dark);
            DrawCircleV(Vector2{c.x - s * 0.3f, c.y - s * 0.36f}, s * 0.16f, light);
            return;
        case Icon::Stairs:
            for (int i = 0; i < 3; ++i) {
                const float fi = static_cast<float>(i);
                DrawRectangleV(Vector2{c.x - s + fi * s * 0.66f, c.y + s * 0.5f - fi * s * 0.6f},
                               Vector2{s * 2.0f - fi * s * 0.66f, s * 0.5f}, i % 2 == 0 ? tint : light);
            }
            return;
        case Icon::Potion:
            DrawRectangleV(Vector2{c.x - s * 0.22f, c.y - s * 0.95f}, Vector2{s * 0.44f, s * 0.7f}, light);
            DrawRectangleV(Vector2{c.x - s * 0.34f, c.y - s * 1.0f}, Vector2{s * 0.68f, s * 0.2f}, dark);
            DrawCircleV(Vector2{c.x, c.y + s * 0.25f}, s * 0.72f, dark);
            DrawCircleV(Vector2{c.x, c.y + s * 0.25f}, s * 0.58f, tint);
            DrawCircleV(Vector2{c.x - s * 0.2f, c.y + s * 0.05f}, s * 0.14f, light);
            return;
        case Icon::Relic:
            DrawPoly(c, 6, s, 30.0f, dark);
            DrawPoly(c, 6, s * 0.78f, 30.0f, tint);
            tri(Vector2{c.x, c.y - s * 0.78f}, Vector2{c.x - s * 0.4f, c.y - s * 0.1f}, Vector2{c.x + s * 0.4f, c.y - s * 0.1f},
                light);
            return;
        case Icon::Swords:
            DrawLineEx(Vector2{c.x - s * 0.8f, c.y + s * 0.8f}, Vector2{c.x + s * 0.8f, c.y - s * 0.8f}, s * 0.22f, tint);
            DrawLineEx(Vector2{c.x - s * 0.8f, c.y - s * 0.8f}, Vector2{c.x + s * 0.8f, c.y + s * 0.8f}, s * 0.22f, tint);
            DrawLineEx(Vector2{c.x - s * 0.9f, c.y + s * 0.35f}, Vector2{c.x - s * 0.35f, c.y + s * 0.9f}, s * 0.18f, light);
            DrawLineEx(Vector2{c.x + s * 0.9f, c.y + s * 0.35f}, Vector2{c.x + s * 0.35f, c.y + s * 0.9f}, s * 0.18f, light);
            return;
        case Icon::Skull:
            tri(Vector2{c.x - s * 0.95f, c.y - s * 0.95f}, Vector2{c.x - s * 0.7f, c.y - s * 0.1f},
                Vector2{c.x - s * 0.25f, c.y - s * 0.55f}, light);
            tri(Vector2{c.x + s * 0.95f, c.y - s * 0.95f}, Vector2{c.x + s * 0.7f, c.y - s * 0.1f},
                Vector2{c.x + s * 0.25f, c.y - s * 0.55f}, light);
            DrawCircleV(Vector2{c.x, c.y - s * 0.1f}, s * 0.68f, tint);
            DrawRectangleV(Vector2{c.x - s * 0.38f, c.y + s * 0.3f}, Vector2{s * 0.76f, s * 0.5f}, tint);
            DrawCircleV(Vector2{c.x - s * 0.27f, c.y - s * 0.08f}, s * 0.18f, dark);
            DrawCircleV(Vector2{c.x + s * 0.27f, c.y - s * 0.08f}, s * 0.18f, dark);
            DrawRectangleV(Vector2{c.x - s * 0.05f, c.y + s * 0.42f}, Vector2{s * 0.1f, s * 0.38f}, dark);
            return;
        case Icon::Crown:
            DrawRectangleV(Vector2{c.x - s * 0.85f, c.y + s * 0.2f}, Vector2{s * 1.7f, s * 0.5f}, tint);
            tri(Vector2{c.x - s * 0.85f, c.y + s * 0.2f}, Vector2{c.x - s * 0.35f, c.y + s * 0.2f},
                Vector2{c.x - s * 0.85f, c.y - s * 0.7f}, tint);
            tri(Vector2{c.x - s * 0.4f, c.y + s * 0.2f}, Vector2{c.x + s * 0.4f, c.y + s * 0.2f}, Vector2{c.x, c.y - s * 0.9f},
                tint);
            tri(Vector2{c.x + s * 0.35f, c.y + s * 0.2f}, Vector2{c.x + s * 0.85f, c.y + s * 0.2f},
                Vector2{c.x + s * 0.85f, c.y - s * 0.7f}, tint);
            DrawCircleV(Vector2{c.x, c.y + s * 0.45f}, s * 0.14f, dark);
            DrawCircleV(Vector2{c.x - s * 0.5f, c.y + s * 0.45f}, s * 0.1f, dark);
            DrawCircleV(Vector2{c.x + s * 0.5f, c.y + s * 0.45f}, s * 0.1f, dark);
            return;
        case Icon::Flame:
            DrawCircleV(Vector2{c.x, c.y + s * 0.3f}, s * 0.62f, tint);
            tri(Vector2{c.x - s * 0.6f, c.y + s * 0.18f}, Vector2{c.x + s * 0.6f, c.y + s * 0.18f},
                Vector2{c.x + s * 0.1f, c.y - s}, tint);
            DrawCircleV(Vector2{c.x, c.y + s * 0.42f}, s * 0.34f, light);
            tri(Vector2{c.x - s * 0.32f, c.y + s * 0.36f}, Vector2{c.x + s * 0.32f, c.y + s * 0.36f},
                Vector2{c.x - s * 0.05f, c.y - s * 0.3f}, light);
            return;
        case Icon::Bag:
            DrawCircleV(Vector2{c.x, c.y + s * 0.25f}, s * 0.75f, tint);
            tri(Vector2{c.x - s * 0.45f, c.y - s * 0.95f}, Vector2{c.x + s * 0.45f, c.y - s * 0.95f},
                Vector2{c.x, c.y - s * 0.2f}, tint);
            DrawRectangleV(Vector2{c.x - s * 0.32f, c.y - s * 0.52f}, Vector2{s * 0.64f, s * 0.16f}, dark);
            DrawCircleV(Vector2{c.x, c.y + s * 0.3f}, s * 0.26f, light);
            return;
        case Icon::Chest:
            DrawRectangleRounded(Rectangle{c.x - s, c.y - s * 0.7f, s * 2.0f, s * 0.7f}, 0.6f, 6, tint);
            DrawRectangleV(Vector2{c.x - s, c.y - s * 0.2f}, Vector2{s * 2.0f, s * 0.95f}, dark);
            DrawRectangleV(Vector2{c.x - s, c.y - s * 0.2f}, Vector2{s * 2.0f, s * 0.16f}, light);
            DrawRectangleV(Vector2{c.x - s * 0.16f, c.y - s * 0.3f}, Vector2{s * 0.32f, s * 0.46f}, light);
            return;
        case Icon::Lock:
            DrawRing(Vector2{c.x, c.y - s * 0.25f}, s * 0.36f, s * 0.56f, 180.0f, 360.0f, 16, tint);
            DrawRectangleRounded(Rectangle{c.x - s * 0.7f, c.y - s * 0.25f, s * 1.4f, s * 1.1f}, 0.3f, 4, tint);
            DrawCircleV(Vector2{c.x, c.y + s * 0.25f}, s * 0.16f, dark);
            return;
        case Icon::Check:
            DrawLineEx(Vector2{c.x - s * 0.8f, c.y}, Vector2{c.x - s * 0.2f, c.y + s * 0.65f}, s * 0.34f, tint);
            DrawLineEx(Vector2{c.x - s * 0.25f, c.y + s * 0.65f}, Vector2{c.x + s * 0.85f, c.y - s * 0.65f}, s * 0.34f, tint);
            return;
        case Icon::Hammer:
            DrawLineEx(Vector2{c.x - s * 0.75f, c.y + s * 0.85f}, Vector2{c.x + s * 0.25f, c.y - s * 0.25f}, s * 0.24f, dark);
            DrawRectanglePro(Rectangle{c.x + s * 0.3f, c.y - s * 0.35f, s * 1.3f, s * 0.6f}, Vector2{s * 0.65f, s * 0.3f},
                             45.0f, tint);
            DrawRectangleV(Vector2{c.x - s * 0.9f, c.y + s * 0.78f}, Vector2{s * 1.8f, s * 0.16f}, light);
            return;
        case Icon::Card:
            DrawRectanglePro(Rectangle{c.x - s * 0.15f, c.y, s * 1.2f, s * 1.7f}, Vector2{s * 0.6f, s * 0.85f}, -12.0f, dark);
            DrawRectanglePro(Rectangle{c.x + s * 0.15f, c.y, s * 1.2f, s * 1.7f}, Vector2{s * 0.6f, s * 0.85f}, 10.0f, tint);
            DrawCircleV(Vector2{c.x + s * 0.15f, c.y}, s * 0.26f, light);
            return;
        case Icon::Trash:
            DrawRectanglePro(Rectangle{c.x, c.y, s * 1.2f, s * 1.7f}, Vector2{s * 0.6f, s * 0.85f}, 8.0f, tint);
            DrawLineEx(Vector2{c.x - s * 0.8f, c.y - s * 0.8f}, Vector2{c.x + s * 0.8f, c.y + s * 0.8f}, s * 0.24f, light);
            DrawLineEx(Vector2{c.x - s * 0.8f, c.y + s * 0.8f}, Vector2{c.x + s * 0.8f, c.y - s * 0.8f}, s * 0.24f, light);
            return;
        case Icon::Gear:
            for (int i = 0; i < 8; ++i) {
                DrawRectanglePro(Rectangle{c.x, c.y, s * 0.34f, s * 2.0f}, Vector2{s * 0.17f, s},
                                 static_cast<float>(i) * 22.5f, tint);
            }
            DrawCircleV(c, s * 0.7f, tint);
            DrawCircleV(c, s * 0.3f, dark);
            return;
        case Icon::Warning:
            tri(Vector2{c.x - s, c.y + s * 0.8f}, Vector2{c.x + s, c.y + s * 0.8f}, Vector2{c.x, c.y - s * 0.9f}, tint);
            DrawRectangleV(Vector2{c.x - s * 0.08f, c.y - s * 0.35f}, Vector2{s * 0.16f, s * 0.6f}, dark);
            DrawCircleV(Vector2{c.x, c.y + s * 0.52f}, s * 0.1f, dark);
            return;
    }
}

}  // namespace

}  // namespace game::ui::decor
