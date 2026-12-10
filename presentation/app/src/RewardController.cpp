#include "game/app/RewardController.h"

#include <stdexcept>

#include "game/core/Random.h"

namespace game::app {

RewardController::RewardController(AppServices& services, ActiveRun& run, SceneNavigator& nav)
    : services_(services), run_(run), flow_(run, services.saves, nav) {
    const core::RunSession& session = run.session();
    if (session.isFinished()) {
        summary_.emplace(services.game.score().summarize(session));
        return;
    }
    core::Random rng(session.stageSeed(session.currentStage()));
    reward_.emplace(services.game.rewards().generate(session, rng));
    for (const std::string& id : reward_->cardChoices()) choices_.push_back(services.game.cards().createCard(id, false));
}

const core::CombatReward& RewardController::reward() const {
    if (!reward_) throw std::logic_error("RewardController: no reward in summary mode");
    return *reward_;
}

std::optional<std::string> RewardController::relicName() const {
    if (!reward_ || !reward_->relicId()) return std::nullopt;
    return services_.game.content().relic(*reward_->relicId()).name();
}

void RewardController::chooseCard(std::size_t index) {
    if (index < choices_.size()) chosen_ = index;
}

void RewardController::confirm() {
    if (!reward_) throw std::logic_error("RewardController: no reward in summary mode");
    services_.game.rewards().claim(run_.session(), *reward_, chosen_);
    flow_.completeStage();
}

const core::RunSummary& RewardController::summary() const {
    if (!summary_) throw std::logic_error("RewardController: no summary in reward mode");
    return *summary_;
}

void RewardController::backToMenu() { flow_.returnToMenu(); }

}  // namespace game::app
