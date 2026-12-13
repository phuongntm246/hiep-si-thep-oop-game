#pragma once

#include "TextureResource.h"
#include "fx/ParticleEmitter.h"

#include <cstdint>
#include <optional>

namespace game::ui {

class ResourceCache;

// Painted battle backdrop (assets/art/backdrops): far plate with a slow parallax drift, flickering torch / pulsing
// magic light pass, drifting floor fog, foreground stone arch, dust motes and a light vignette. The mood picks the
// room (crypt, elite gothic hall, boss throne room); in boss phase 2 the room cross-fades to its enraged plates.
// Only the current mood's layers are loaded (on construction, i.e. when the battle starts) and they are freed with
// the battle. Without the painted plates it draws the procedural hall it used before.
class BattleBackdrop final {
public:
    enum class Mood { Normal, Elite, Boss };

    BattleBackdrop(Mood mood, const ResourceCache& res);

    void update(float dtSeconds);  // dt already scaled by the animation-speed setting
    void setEnraged(bool enraged) noexcept { enragedTarget_ = enraged; }
    void draw() const;       // everything behind the combatants
    void drawFront() const;  // dust motes and vignette, over the combatants

private:
    void drawProcedural() const;

    Mood mood_;
    float time_ = 0.0f;
    float nextDust_ = 0.0f;
    float enraged_ = 0.0f;  // 0..1 cross-fade to the phase-2 plates
    bool enragedTarget_ = false;
    std::uint32_t seed_ = 12345u;
    // Composition: the layers of this battle's mood (empty when the file is missing; no far plate = procedural).
    std::optional<TextureResource> far_;
    std::optional<TextureResource> farEnraged_;
    std::optional<TextureResource> mid_;
    std::optional<TextureResource> midEnraged_;
    std::optional<TextureResource> fog_;
    fx::ParticleEmitter dust_;
};

}  // namespace game::ui
