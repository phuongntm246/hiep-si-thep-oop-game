#include "game/app/RestSiteController.h"

#include "game/app/UiText.h"
#include "game/core/Player.h"

namespace game::app {

RestSiteController::RestSiteController(AppServices& services, ActiveRun& run, SceneNavigator& nav)
    : services_(services),
      run_(run),
      nav_(nav),
      flow_(run, services.saves, nav),
      visit_(run.session(), services.game.content().config().restHealPercent()) {}

void RestSiteController::report(core::RestResult result) {
    message_ = text::of(result);
    if (result == core::RestResult::Ok) step_ = Step::Done;
}

core::RestResult RestSiteController::rest() {
    const int before = run_.session().currentHp();
    const core::RestResult result = visit_.rest();
    report(result);
    if (result == core::RestResult::Ok) outcome_ = text::healed(run_.session().currentHp() - before);
    return result;
}

void RestSiteController::beginSmith() {
    if (step_ == Step::Choosing && visit_.canSmith()) step_ = Step::Smithing;
}

void RestSiteController::cancelSmith() noexcept {
    if (step_ == Step::Smithing) step_ = Step::Choosing;
}

core::RestResult RestSiteController::smith(std::size_t masterDeckIndex) {
    const core::RestResult result = visit_.smith(masterDeckIndex);
    report(result);
    if (result == core::RestResult::Ok) {
        outcome_ = text::upgraded(run_.session().player().cardAt(masterDeckIndex).title());
    }
    return result;
}

std::unique_ptr<core::Card> RestSiteController::upgradePreview(std::size_t masterDeckIndex) const {
    const core::Card& card = run_.session().player().cardAt(masterDeckIndex);
    if (!card.canUpgrade()) return nullptr;
    return services_.game.cards().createCard(card.id(), true);
}

void RestSiteController::continueToMap() {
    if (visit_.isDone()) flow_.completeStage();
}

void RestSiteController::openPause() { nav_.push(SceneId::Pause); }

}  // namespace game::app
