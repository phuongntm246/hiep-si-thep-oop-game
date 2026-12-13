#include "scenes/BattleBackdrop.h"

#include "Draw.h"
#include "ResourceCache.h"

#include <array>
#include <cmath>
#include <cstddef>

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

struct Light {
    Vector2 pos;
    float radius;
    Color color;
    float flicker;  // 0 steady magic pulse, 1 torch flame
};

struct Layers {
    const char* far;
    const char* farEnraged;  // nullptr: the mood has no phase 2
    const char* mid;
    const char* midEnraged;
    Color fog;
    std::array<Light, 6> lights;
    int lightCount;
};

Layers layersFor(BattleBackdrop::Mood mood) {
    // Light positions match the light sources painted into the far plates (tools/make_backgrounds.py).
    const Color torch{255, 170, 90, 255};
    switch (mood) {
        case BattleBackdrop::Mood::Elite:
            return {"bg_elite_far", nullptr, "bg_elite_mid", nullptr, Color{150, 160, 210, 255},
                    {{{{640.0f, 170.0f}, 260.0f, Color{120, 110, 230, 255}, 0.0f}, {{140.0f, 217.0f}, 130.0f, torch, 1.0f}}},
                    2};
        case BattleBackdrop::Mood::Boss:
            return {"bg_boss_far", "bg_boss_p2_far", "bg_boss_mid", "bg_boss_p2_mid", Color{150, 90, 170, 255},
                    {{{{640.0f, 210.0f}, 300.0f, Color{150, 80, 220, 255}, 0.0f},
                      {{140.0f, 217.0f}, 130.0f, torch, 1.0f},
                      {{1140.0f, 217.0f}, 130.0f, Color{176, 122, 255, 255}, 1.0f}}},
                    3};
        case BattleBackdrop::Mood::Normal:
            break;
    }
    return {"bg_normal_far", nullptr, "bg_normal_mid", nullptr, Color{170, 150, 170, 255},
            {{{{118.0f, 212.0f}, 150.0f, torch, 1.0f},
              {{452.0f, 173.0f}, 120.0f, torch, 1.0f},
              {{828.0f, 173.0f}, 120.0f, torch, 1.0f},
              {{1162.0f, 212.0f}, 150.0f, torch, 1.0f},
              {{640.0f, 300.0f}, 140.0f, Color{122, 79, 160, 255}, 0.0f}}},
            5};
}

// Draws a layer larger than the screen centred on it, shifted by `offset` (parallax).
void drawLayer(const Texture2D& t, Vector2 offset, Color tint) {
    const Rectangle src{0.0f, 0.0f, static_cast<float>(t.width), static_cast<float>(t.height)};
    const float scale = kHeight / 720.0f;
    const Rectangle dst{(kWidth - static_cast<float>(t.width) * scale) / 2.0f + offset.x,
                        (kHeight - static_cast<float>(t.height) * scale) / 2.0f + offset.y,
                        static_cast<float>(t.width) * scale, static_cast<float>(t.height) * scale};
    DrawTexturePro(t, src, dst, Vector2{0.0f, 0.0f}, 0.0f, tint);
}

}  // namespace

BattleBackdrop::BattleBackdrop(Mood mood, const ResourceCache& res) : mood_(mood) {
    const Layers layers = layersFor(mood);
    far_ = res.loadBackdrop(layers.far);
    if (!far_) {
        return;  // procedural hall: the other layers would never be drawn
    }
    mid_ = res.loadBackdrop(layers.mid);
    fog_ = res.loadBackdrop("bg_fog");
    if (layers.farEnraged != nullptr) {
        farEnraged_ = res.loadBackdrop(layers.farEnraged);
    }
    if (layers.midEnraged != nullptr) {
        midEnraged_ = res.loadBackdrop(layers.midEnraged);
    }
}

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
    // Phase-2 cross-fade: ~1 s on screen (95% after 1.2 s), following the animation-speed setting like the banner.
    const float k = 1.0f - std::exp(-2.5f * dtSeconds);
    enraged_ += ((enragedTarget_ ? 1.0f : 0.0f) - enraged_) * k;
}

void BattleBackdrop::draw() const {
    if (!far_) {
        drawProcedural();
        return;
    }
    const Layers layers = layersFor(mood_);
    // Slow "breathing camera": the far plate moves half as much as the foreground arch.
    const Vector2 drift{7.0f * std::sin(time_ * 0.11f), 3.0f * std::sin(time_ * 0.07f + 1.0f)};
    const Vector2 farDrift{drift.x * 0.5f, drift.y * 0.5f};
    drawLayer(far_->get(), farDrift, WHITE);
    if (farEnraged_ && enraged_ > 0.01f) {
        drawLayer(farEnraged_->get(), farDrift, Fade(WHITE, enraged_));
    }

    // Light pass: additive glows over the painted light sources (torches flicker, magic pulses).
    BeginBlendMode(BLEND_ADDITIVE);
    for (int i = 0; i < layers.lightCount; ++i) {
        const Light& l = layers.lights[static_cast<std::size_t>(i)];
        const float fi = static_cast<float>(i);
        const float torch = 0.82f + 0.18f * std::sin(time_ * 9.0f + fi * 2.3f) * std::sin(time_ * 5.3f + fi);
        const float pulse = 0.85f + 0.15f * std::sin(time_ * 1.1f + fi);
        const float amount = l.flicker > 0.5f ? torch : pulse;
        Color c = l.color;
        if (mood_ == Mood::Boss && enraged_ > 0.0f) {
            c = ColorLerp(c, Color{255, 70, 40, 255}, enraged_);
        }
        draw::radialGlow(Vector2{l.pos.x + farDrift.x, l.pos.y + farDrift.y}, l.radius * amount, Fade(c, 0.10f * amount));
    }
    EndBlendMode();

    // Floor fog: two copies of a tileable band scrolling at different speeds along the floor line.
    if (fog_) {
        const Texture2D& fog = fog_->get();
        Color tint = layers.fog;
        if (mood_ == Mood::Boss) {
            tint = ColorLerp(tint, Color{220, 80, 60, 255}, enraged_);
        }
        const float w = static_cast<float>(fog.width);
        for (int band = 0; band < 2; ++band) {
            const float speed = band == 0 ? 9.0f : 15.0f;
            const float x = -std::fmod(time_ * speed + 400.0f * static_cast<float>(band), w);
            const float y = 268.0f + 22.0f * static_cast<float>(band);
            for (float px = x; px < kWidth; px += w) {
                DrawTextureEx(fog, Vector2{px, y}, 0.0f, 1.0f, Fade(tint, band == 0 ? 0.55f : 0.35f));
            }
        }
    }

    if (mid_) {
        drawLayer(mid_->get(), drift, WHITE);
    }
    if (midEnraged_ && enraged_ > 0.01f) {
        drawLayer(midEnraged_->get(), drift, Fade(WHITE, enraged_));
    }
}

void BattleBackdrop::drawProcedural() const {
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
    // The painted plates have their vignette baked in, so only a light one goes over the combatants.
    draw::vignette(far_ ? 0.28f : (mood_ == Mood::Boss ? 0.72f : 0.6f));
}

}  // namespace game::ui
