#include "game/app/BattleController.h"

namespace game::app {

BattleController::BattleController(AppServices& services, ActiveRun& run, SceneNavigator& nav)
    : services_(services),
      nav_(nav),
      flow_(run, services.saves, nav),
      battle_(std::make_unique<BattleSession>(run.session(), services.game)),
      feed_(std::make_unique<BattleEventFeed>(battle_->engine())),
      input_(battle_->engine(), layout_) {}

void BattleController::start() { battle_->engine().startBattle(); }

bool BattleController::inputLocked() const {
    return feed_->busy() || battle_->engine().phase() != core::BattlePhase::PlayerTurn;
}

void BattleController::handleInput(const InputSnapshot& input) {
    if (input.escPressed && !input_.cancel()) {
        nav_.push(SceneId::Pause);
        return;
    }
    input_.handle(input, inputLocked());
}

std::optional<core::CommandResult> BattleController::takeRejection() noexcept {
    const auto rejection = input_.lastRejection();
    input_.clearRejection();
    return rejection;
}

void BattleController::update(float dtSeconds) {
    feed_->update(dtSeconds, services_.settings.animationSpeed());
    if (!finished_ && battle_->engine().outcome() && !feed_->busy()) {
        finished_ = true;
        flow_.finishBattle(battle_->engine());
    }
}

}  // namespace game::app
