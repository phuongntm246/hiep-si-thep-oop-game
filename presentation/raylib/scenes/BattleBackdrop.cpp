#include "scenes/BattleBackdrop.h"

#include "Draw.h"

#include <cmath>

namespace game::ui {

namespace {

constexpr float kFloorY = 372.0f;
constexpr float kWidth = app::kScreenWidth;
constexpr float kHeight = app::kScreenHeight;

struct Palette {
    Color wallTop;
    Color wallBottom;
    Color floorNear;
    Color pillar;
    Color light;  // torches / window glow
    Color dust;
};

Palette paletteFor(BattleBackdrop::Mood mood) {
    switch (mood) {
        case BattleBackdrop::Mood::Elite:
            return {{24, 22, 48, 255}, {50, 44, 84, 255}, {34, 30, 54, 255}, {64, 58, 100, 255}, {150, 170, 255, 255},
                    {170, 180, 255, 255}};
        case BattleBackdrop::Mood::Boss:
            return {{30, 10, 20, 255}, {78, 26, 40, 255}, {46, 18, 28, 255}, {88, 40, 54, 255}, {255, 110, 70, 255},
                    {255, 140, 90, 255}};
        case BattleBackdrop::Mood::Normal:
            break;
    }
    return {{20, 22, 40, 255}, {52, 48, 70, 255}, {40, 34, 46, 255}, {70, 64, 88, 255}, {255, 176, 90, 255},
            {255, 214, 150, 255}};
}

}  // namespace

void BattleBackdrop::update(float dtSeconds) {
    time_ += dtSeconds;
    nextDust_ -= dtSeconds;
    if (nextDust_ <= 0.0f) {
        nextDust_ = 0.16f;
        seed_ = seed_ * 1664525u + 1013904223u;
        const float x = static_cast<float>(seed_ >> 8 & 0xFFFFu) / 65535.0f * kWidth;
        const float y = kFloorY - 60.0f + static_cast<float>(seed_ >> 4 & 0xFFu);
        fx::ParticleStyle style;
        style.color = paletteFor(mood_).dust;
        style.speedMin = 6.0f;
        style.speedMax = 22.0f;
        style.lifeMin = 3.0f;
        style.lifeMax = 6.0f;
        style.sizeMin = 0.8f;
        style.sizeMax = 2.0f;
        style.spreadDeg = 70.0f;
        dust_.emit(Vector2{x, y}, 1, style);
    }
    dust_.update(dtSeconds);
}

void BattleBackdrop::draw() const {
    const Palette p = paletteFor(mood_);
    const int w = static_cast<int>(kWidth);
    DrawRectangleGradientV(0, 0, w, static_cast<int>(kFloorY), p.wallTop, p.wallBottom);

    // Far arches with a faint glow inside.
    for (int i = 0; i < 4; ++i) {
        const float x = 150.0f + 326.0f * static_cast<float>(i);
        const app::Rect arch{x - 78.0f, 96.0f, 156.0f, kFloorY - 96.0f + 30.0f};
        draw::gradientRounded(arch, 78.0f, theme::darken(p.wallTop, 0.35f), theme::darken(p.wallBottom, 0.45f));
        draw::radialGlow(Vector2{x, 250.0f}, 120.0f, Fade(p.light, mood_ == Mood::Boss ? 0.10f : 0.06f));
    }
    if (mood_ == Mood::Boss) {
        draw::radialGlow(Vector2{900.0f, 230.0f}, 420.0f, Fade(Color{255, 60, 40, 255}, 0.16f + 0.03f * std::sin(time_ * 1.3f)));
    }

    // Floor: gradient plus perspective tiles converging on the horizon.
    DrawRectangleGradientV(0, static_cast<int>(kFloorY), w, static_cast<int>(kHeight - kFloorY), p.floorNear,
                           theme::darken(p.floorNear, 0.7f));
    const Vector2 vanish{kWidth / 2.0f, kFloorY - 150.0f};
    for (int i = -9; i <= 9; ++i) {
        const float bottomX = kWidth / 2.0f + static_cast<float>(i) * 190.0f;
        const float t = (kFloorY - vanish.y) / (kHeight - vanish.y);
        DrawLineEx(Vector2{vanish.x + (bottomX - vanish.x) * t, kFloorY}, Vector2{bottomX, kHeight}, 1.5f,
                   Fade(BLACK, 0.22f));
    }
    for (int i = 0; i < 7; ++i) {
        const float d = static_cast<float>(i) / 6.0f;
        const float y = kFloorY + (kHeight - kFloorY) * d * d;
        DrawLineEx(Vector2{0.0f, y}, Vector2{kWidth, y}, 1.5f, Fade(BLACK, 0.2f));
    }
    DrawRectangleGradientV(0, static_cast<int>(kFloorY), w, 26, Fade(theme::lighten(p.wallBottom, 0.2f), 0.35f),
                           Fade(p.wallBottom, 0.0f));

    // Pillars with torches.
    for (int i = 0; i < 5; ++i) {
        const float x = -14.0f + 326.0f * static_cast<float>(i);
        const int px = static_cast<int>(x);
        DrawRectangleGradientH(px, 0, 34, static_cast<int>(kFloorY) + 8, theme::lighten(p.pillar, 0.08f), theme::darken(p.pillar, 0.45f));
        DrawRectangleGradientH(px + 34, 0, 22, static_cast<int>(kFloorY) + 8, theme::darken(p.pillar, 0.45f), theme::darken(p.pillar, 0.7f));
        DrawRectangle(px - 6, static_cast<int>(kFloorY) - 6, 68, 16, theme::darken(p.pillar, 0.3f));
        DrawRectangle(px - 6, 44, 68, 12, theme::darken(p.pillar, 0.3f));
        const float flicker = 0.85f + 0.15f * std::sin(time_ * 9.0f + static_cast<float>(i) * 2.3f) *
                                          std::sin(time_ * 5.3f + static_cast<float>(i));
        const Vector2 torch{x + 28.0f, 172.0f};
        draw::radialGlow(torch, 150.0f * flicker, Fade(p.light, 0.20f));
        DrawRectangle(static_cast<int>(torch.x) - 3, static_cast<int>(torch.y), 6, 26, theme::darken(p.pillar, 0.6f));
        DrawEllipse(static_cast<int>(torch.x), static_cast<int>(torch.y - 4.0f), 6.0f * flicker, 11.0f * flicker, p.light);
        DrawEllipse(static_cast<int>(torch.x), static_cast<int>(torch.y - 2.0f), 3.0f, 6.0f, theme::lighten(p.light, 0.6f));
    }

    // Slow fog bands on the floor line.
    for (int i = 0; i < 3; ++i) {
        const float x = std::fmod(time_ * (10.0f + 5.0f * static_cast<float>(i)) + 480.0f * static_cast<float>(i), kWidth + 600.0f) - 300.0f;
        DrawEllipse(static_cast<int>(x), static_cast<int>(kFloorY + 14.0f + 10.0f * static_cast<float>(i)), 300.0f, 26.0f,
                    Fade(theme::lighten(p.wallBottom, 0.35f), 0.06f));
    }
}

void BattleBackdrop::drawFront() const {
    dust_.draw();
    draw::vignette(mood_ == Mood::Boss ? 0.72f : 0.6f);
}

}  // namespace game::ui
