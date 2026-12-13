#include "game/app/RewardController.h"

#include <stdexcept>

namespace game::app {

RewardController::RewardController(AppServices& services, ActiveRun& run, SceneNavigator& nav)
    : services_(services), run_(run), flow_(run, services.saves, nav) {
    const core::RunSession& session = run.session();
    if (session.isFinished()) {
        summary_.emplace(services.game.score().summarize(session));
        return;
    }
    reward_.emplace(services.game.rewards().generate(session, *run.stageRandom()));
    for (const std::string& id : reward_->cardChoices()) choices_.push_back(services.game.cards().createCard(id, false));
}

const core::CombatReward& RewardController::reward() const {
    if (!reward_) throw std::logic_error("RewardController: no reward in summary mode");
    return *reward_;
}

const core::RelicDefinition* RewardController::relic() const {
    if (!reward_ || !reward_->relicId()) return nullptr;
    return &services_.game.content().relic(*reward_->relicId());
}

void RewardController::chooseCard(std::size_t index) {
    if (index < choices_.size()) chosen_ = index;
}

void RewardController::skipCard() {
    chosen_.reset();
    confirm();
}

void RewardController::confirm() {
    if (!reward_) throw std::logic_error("RewardController: no reward in summary mode");
    if (reward_->isClaimed()) return;  // repeated confirm before the scene is replaced: already granted
    services_.game.rewards().claim(run_.session(), *reward_, chosen_);
    flow_.completeStage();
}

const core::RunSummary& RewardController::summary() const {
    if (!summary_) throw std::logic_error("RewardController: no summary in reward mode");
    return *summary_;
}

void RewardController::backToMenu() { flow_.returnToMenu(); }

}  // namespace game::app
