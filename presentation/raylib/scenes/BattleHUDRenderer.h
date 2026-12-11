#pragma once

#include <game/app/BattleController.h>
#include <game/app/Geometry.h>

#include <raylib.h>

#include <cstdint>

namespace game::core {
class Combatant;
}

namespace game::ui {

class ResourceCache;

// Drawing half of the spec's BattleHUDView (SRP: rendering only). app::BattleHUDView is the ICombatObserver
// attached to the engine; this renderer reads its VisualEventQueue to animate (shake, floating
// numbers, banners, sfx) and reads the engine's const queries for HP/Block/Energy/statuses/intents/piles.
// It never decides a rule: playability is engine.canPlay(i), intent damage is engine.previewIntentDamage(i).
class BattleHUDRenderer final {
public:
    BattleHUDRenderer(const app::BattleController& battle, const ResourceCache& res) noexcept
        : battle_(battle), res_(res) {}

    void setPointer(app::Vec2 mouse) noexcept { mouse_ = mouse; }
    void update(float dtSeconds);  // starts the sound of each animation once
    void draw() const;

private:
    void drawBackground() const;
    void drawTopBar() const;
    void drawPotions() const;
    void drawPlayer() const;
    void drawEnemies() const;
    void drawIntent(std::size_t enemyIndex, const app::Rect& box) const;
    void drawStatuses(core::Side side, std::size_t enemyIndex, Vector2 topLeft) const;
    // HP bar, Block and status chips as far as the animations have reached.
    void drawHealth(const core::Combatant& who, const app::Rect& box, core::Side side, std::size_t enemyIndex) const;
    void drawPilesAndEnergy() const;
    void drawEndTurn() const;
    void drawHand() const;
    void drawDragGuide() const;
    void drawAnimation() const;
    void drawTooltip() const;

    Vector2 shakeFor(core::Side side, std::size_t enemyIndex) const;  // current Damage event offset
    Vector2 anchorFor(core::Side side, std::size_t enemyIndex) const;
    int shownHp(const core::Combatant& who, core::Side side, std::size_t enemyIndex) const;  // HP the animations reached

    const app::BattleController& battle_;  // association: the scene owns both
    const ResourceCache& res_;
    app::Vec2 mouse_{};
    std::uint64_t seenStarted_ = 0;
    float time_ = 0.0f;
};

}  // namespace game::ui
