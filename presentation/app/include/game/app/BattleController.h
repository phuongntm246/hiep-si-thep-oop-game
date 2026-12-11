#pragma once

#include <cstddef>
#include <memory>
#include <optional>

#include "game/app/ActiveRun.h"
#include "game/app/AppServices.h"
#include "game/app/BattleHUDView.h"
#include "game/app/BattleInputController.h"
#include "game/app/BattleLayout.h"
#include "game/app/BattleSession.h"
#include "game/app/InputSnapshot.h"
#include "game/app/SceneNavigator.h"
#include "game/app/StageFlow.h"
#include "game/core/run/ItemDefinitions.h"

namespace game::app {

// Flow of the battle screen: builds the battle for the current node, locks input while animating or outside the
// player's turn, and hands the finished battle to StageFlow once the animations have drained.
// Member order: the HUD view/input (which borrow the engine) are destroyed before the battle session.
class BattleController final {
public:
    BattleController(AppServices& services, ActiveRun& run, SceneNavigator& nav);

    void start();                               // engine.startBattle() (call once, in the scene's onEnter)
    void handleInput(const InputSnapshot& input);  // ESC: cancel drag/targeting first, else open Pause
    void update(float dtSeconds);               // animations at the settings' speed; battle over + idle -> Result
    bool inputLocked() const;
    std::optional<core::CommandResult> takeRejection() noexcept;  // last rejected command, once
    // A click/key arrived while the enemy turn was still resolving or animating (input locked); true once.
    bool takeIgnoredDuringEnemyTurn() noexcept;

    const core::CombatEngine& engine() const noexcept { return battle_->engine(); }
    const BattleLayout& layout() const noexcept { return layout_; }
    const BattleHUDView& hudView() const noexcept { return *hudView_; }
    // Data record (name + description) of the potion in that slot, for the tooltip; nullptr for an empty slot.
    const core::PotionDefinition* potionDefinition(std::size_t slot) const;
    const BattleInputController& input() const noexcept { return input_; }
    const core::Player& player() const noexcept { return battle_->engine().player(); }

private:
    AppServices& services_;
    SceneNavigator& nav_;
    StageFlow flow_;
    std::unique_ptr<BattleSession> battle_;  // composition: lives with the screen
    BattleLayout layout_;
    std::unique_ptr<BattleHUDView> hudView_;  // destroyed before battle_ (detaches from the engine)
    BattleInputController input_;
    bool finished_ = false;
    bool ignoredDuringEnemyTurn_ = false;
};

}  // namespace game::app
