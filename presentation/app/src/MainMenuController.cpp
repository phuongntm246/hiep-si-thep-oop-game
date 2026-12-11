#include "game/app/MainMenuController.h"

#include "game/app/UiText.h"

namespace game::app {

MainMenuController::MainMenuController(AppServices& services, ActiveRun& run, SceneNavigator& nav)
    : services_(services), run_(run), nav_(nav), flow_(run, services.saves, nav) {
    run_.end();
}

void MainMenuController::refresh() {
    canContinue_ = services_.saves.probe().status == infra::SaveStatus::Valid;
    notice_ = canContinue_ ? std::string() : std::string(text::kNoValidSave);
    showSaveFailure();
}

void MainMenuController::showSaveFailure() {
    if (auto failure = run_.takeSaveFailure()) notice_ = std::move(*failure);
}

void MainMenuController::newRun() { flow_.startRun(services_.game.runs().newRun(services_.newSeed())); }

void MainMenuController::continueRun() {
    auto bundle = services_.saves.load(services_.game.runs());
    if (!bundle) {
        canContinue_ = false;
        notice_ = text::kNoValidSave;
        return;
    }
    flow_.startRun(std::move(*bundle));
}

void MainMenuController::openSettings() { nav_.push(SceneId::Settings); }

void MainMenuController::quitGame() { nav_.quit(); }

}  // namespace game::app
