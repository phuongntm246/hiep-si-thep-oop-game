#include "game/app/BattleController.h"

#include "game/core/Player.h"
#include "game/core/Potion.h"

#include <utility>

namespace game::app {

BattleController::BattleController(AppServices& services, ActiveRun& run, SceneNavigator& nav)
    : services_(services),
      nav_(nav),
      flow_(run, services.saves, nav),
      battle_(std::make_unique<BattleSession>(run.session(), run.stageRandom(), services.game)),
      hudView_(std::make_unique<BattleHUDView>(battle_->engine())),
      input_(battle_->engine(), layout_) {}

void BattleController::start() { battle_->engine().startBattle(); }

bool BattleController::inputLocked() const {
    return hudView_->busy() || battle_->engine().phase() != core::BattlePhase::PlayerTurn;
}

void BattleController::handleInput(const InputSnapshot& input) {
    // Battle decided: update() hands it to StageFlow; a Pause pushed now would be replaced instead of the battle.
    if (battle_->engine().outcome()) return;
    if (input.escPressed && !input_.cancel()) {
        nav_.push(SceneId::Pause);
        return;
    }
    const bool locked = inputLocked();
    // The enemy turn ends with the player's TurnStarted banner; until it has played, actions are ignored.
    const bool enemyTurn = battle_->engine().phase() == core::BattlePhase::EnemyTurn ||
                           hudView_->queue().contains(VisualEventQueue::Kind::TurnStarted, core::Side::Player);
    if (locked && enemyTurn && (input.leftPressed || input.endTurnKey || input.digitPressed >= 1)) {
        ignoredDuringEnemyTurn_ = true;
    }
    input_.handle(input, locked);
}

bool BattleController::takeIgnoredDuringEnemyTurn() noexcept { return std::exchange(ignoredDuringEnemyTurn_, false); }

std::optional<core::CommandResult> BattleController::takeRejection() noexcept {
    const auto rejection = input_.lastRejection();
    input_.clearRejection();
    return rejection;
}

const core::PotionDefinition* BattleController::potionDefinition(std::size_t slot) const {
    const core::Potion* potion = battle_->engine().player().potionAt(slot);
    return potion == nullptr ? nullptr : &services_.game.content().potion(potion->id());
}

void BattleController::update(float dtSeconds) {
    hudView_->update(dtSeconds, services_.settings.animationSpeed());
    if (!finished_ && battle_->engine().outcome() && !hudView_->busy()) {
        finished_ = true;
        flow_.finishBattle(battle_->engine());
    }
}

}  // namespace game::app
