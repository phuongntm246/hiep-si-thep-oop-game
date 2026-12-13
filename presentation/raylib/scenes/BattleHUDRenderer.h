#pragma once

#include "fx/FloatingText.h"
#include "fx/ParticleEmitter.h"
#include "fx/Spring.h"
#include "scenes/BattleBackdrop.h"
#include "scenes/BattleCombatantView.h"
#include "scenes/BattleHandView.h"

#include <game/app/BattleController.h>
#include <game/app/Geometry.h>

#include <raylib.h>

#include <cstdint>
#include <string>
#include <vector>

namespace game::core {
class Combatant;
class IContentCatalog;
class RunSession;
}  // namespace game::core

namespace game::ui {

class ResourceCache;

// Drawing half of the spec's BattleHUDView (SRP: rendering only). app::BattleHUDView is the ICombatObserver
// attached to the engine; this renderer reads its VisualEventQueue to animate (lunges, hit flashes, floating
// numbers, banners, screen shake, sfx) and reads the engine's const queries for HP/Block/Energy/statuses/
// intents/piles. It never decides a rule: playability is engine.canPlay(i), intent damage is
// engine.previewIntentDamage(i). The figures, the hand and the backdrop are separate view objects it owns.
class BattleHUDRenderer final {
public:
    BattleHUDRenderer(const app::BattleController& battle, const ResourceCache& res, const core::RunSession& run,
                      const core::IContentCatalog& content);

    void setPointer(app::Vec2 mouse) noexcept { mouse_ = mouse; }
    void update(float dtSeconds);  // dt already scaled by the animation-speed setting
    void draw() const;
    void notifyRejected() { hand_.shakeActive(); }  // a command was refused: the card that was tried shakes

private:
    using VisualEvent = app::VisualEventQueue::VisualEvent;

    void syncEnemyViews();
    void onEventStarted(const VisualEvent& event);
    CombatantFrame frameFor(core::Side side, std::size_t enemyIndex) const;
    const CombatantView& viewFor(core::Side side, std::size_t enemyIndex) const;
    bool enemyShown(std::size_t enemyIndex) const;  // alive, or its defeat animation has not finished
    bool enemyActing() const;  // their turn is still being animated
    int shownHp(const core::Combatant& who, core::Side side, std::size_t enemyIndex) const;
    Vector2 anchorFor(core::Side side, std::size_t enemyIndex) const;
    app::Rect intentBox(std::size_t enemyIndex) const;

    void drawCombatants() const;
    void drawIntent(std::size_t enemyIndex) const;
    void drawTopBar() const;
    void drawPotions() const;
    void drawPilesAndEnergy() const;
    void drawEndTurn() const;
    void drawDragGuide() const;
    void drawBanner() const;
    void drawTooltip() const;
    bool relicTooltip() const;
    bool potionTooltip() const;
    bool intentTooltip() const;
    bool statusTooltip() const;
    bool pileTooltip() const;
    std::string stageLabel() const;
    Vector2 relicCenter(std::size_t index) const;

    const app::BattleController& battle_;  // association: the scene owns both
    const ResourceCache& res_;
    const core::RunSession& run_;
    const core::IContentCatalog& content_;
    BattleBackdrop backdrop_;        // composition: the view objects live with the renderer
    HeroView hero_;
    std::vector<EnemyView> enemies_;
    BattleHandView hand_;
    fx::FloatingTextLayer floating_;
    fx::ParticleEmitter sparks_;
    fx::Tween shake_;
    fx::ScreenFade fadeIn_;  // the battle opens out of black
    float shakePower_ = 0.0f;
    app::Vec2 mouse_{};
    std::uint64_t seenStarted_ = 0;
    float time_ = 0.0f;
};

}  // namespace game::ui
