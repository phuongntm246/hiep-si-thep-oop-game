#include "game/app/ShopController.h"

#include "game/app/UiText.h"

namespace game::app {

ShopController::ShopController(AppServices& services, ActiveRun& run, SceneNavigator& nav)
    : run_(run),
      nav_(nav),
      flow_(run, services.saves, nav),
      shop_(services.game.shops().generate(run.session(), *run.stageRandom())) {}

void ShopController::report(core::ShopResult result) { message_ = text::of(result); }

core::ShopResult ShopController::buy(std::size_t offerIndex) {
    const core::ShopResult result = shop_.buy(run_.session(), offerIndex);
    report(result);
    return result;
}

core::ShopResult ShopController::removeCard(std::size_t masterDeckIndex) {
    const core::ShopResult result = shop_.removeCard(run_.session(), masterDeckIndex);
    report(result);
    return result;
}

void ShopController::leave() { flow_.completeStage(); }

void ShopController::openPause() { nav_.push(SceneId::Pause); }

}  // namespace game::app
