#pragma once

#include "ResourceCache.h"

#include <game/app/Geometry.h>

#include <raylib.h>

#include <string>

namespace game::infra {
class GameSettings;
}

namespace game::ui::decor {

// Procedural dressing shared by the non-battle screens (backdrops, frames, icons). Pure drawing:
// nothing here knows a game rule.

float clamp01(float t) noexcept;
float easeOutCubic(float t) noexcept;
float easeOutBack(float t) noexcept;
Color alpha(Color c, float a) noexcept;  // multiplies the existing alpha by a (0..1)
Color mix(Color a, Color b, float t) noexcept;
app::Rect scaled(const app::Rect& r, float factor) noexcept;  // about the centre

// Scene time scaled by the "animation speed" setting, so every tween on a screen follows it.
class AnimClock final {
public:
    explicit AnimClock(const infra::GameSettings* settings = nullptr) noexcept : settings_(settings) {}
    void tick(float dtSeconds) noexcept;
    void restart() noexcept { time_ = 0.0f; }
    float time() const noexcept { return time_; }
    float step() const noexcept { return step_; }  // scaled dt of the last tick
    // 0..1 progress of a tween starting at `delay` seconds and lasting `duration`.
    float progress(float delay, float duration) const noexcept;

private:
    const infra::GameSettings* settings_;  // association; null = speed 1 (error screen has no settings)
    float time_ = 0.0f;
    float step_ = 0.0f;
};

enum class Mood { Menu, Map, Rest, Shop, Event, Victory, Defeat };
void backdrop(Mood mood, float time);  // gradient sky, drifting fog, spires, embers, vignette
void vignette(float strength);
void glow(Vector2 center, float radius, Color color);
void dimOverlay(float amount);  // pause-style frosted dim over the scene below
void sceneFade(float enterProgress);  // black veil that lifts as the scene enters

void framedPanel(const app::Rect& r, Color accent = Color{196, 160, 84, 255}, float opacity = 1.0f);
void plaque(const app::Rect& r, Color fill, Color border);  // small rounded label/price tag
void divider(Vector2 center, float halfWidth, Color color);

void titleText(const ResourceCache& res, FontRole role, const std::string& text, Vector2 center, Color color,
               Color glowColor);
void shadowText(const ResourceCache& res, FontRole role, const std::string& text, Vector2 center, Color color);
void shadowTextAt(const ResourceCache& res, FontRole role, const std::string& text, Vector2 topLeft, Color color);
void stamp(const ResourceCache& res, const std::string& text, Vector2 center, float degrees, Color color);

enum class Icon {
    Heart, Coin, Stairs, Potion, Relic, Swords, Skull, Crown, Flame, Bag, Chest, Lock, Check, Hammer, Card,
    Trash, Gear, Warning
};
// size = half extent in pixels. Uses the icon texture when the asset exists, a drawn glyph otherwise.
void icon(const ResourceCache& res, Icon which, Vector2 center, float size, Color tint);
// Icon texture by asset name (e.g. a relic's own icon); falls back to the generic `fallback` icon.
void iconNamed(const ResourceCache& res, const std::string& name, Icon fallback, Vector2 center, float size, Color tint);

}  // namespace game::ui::decor
