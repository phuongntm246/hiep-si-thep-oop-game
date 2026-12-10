#include "game/app/RestSiteController.h"

#include "game/app/UiText.h"

namespace game::app {

RestSiteController::RestSiteController(AppServices& services, ActiveRun& run, SceneNavigator& nav)
    : run_(run),
      nav_(nav),
      flow_(run, services.saves, nav),
      visit_(run.session(), services.game.content().config().restHealPercent()) {}

void RestSiteController::report(core::RestResult result) {
    message_ = text::of(result);
    if (result == core::RestResult::Ok) step_ = Step::Done;
}

core::RestResult RestSiteController::rest() {
    const core::RestResult result = visit_.rest();
    report(result);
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
    return result;
}

void RestSiteController::continueToMap() {
    if (visit_.isDone()) flow_.completeStage();
}

void RestSiteController::openPause() { nav_.push(SceneId::Pause); }

}  // namespace game::app
