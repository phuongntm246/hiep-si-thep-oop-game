#pragma once

#include "game/app/ActiveRun.h"
#include "game/app/AppServices.h"
#include "game/app/SceneNavigator.h"
#include "game/app/StageFlow.h"

namespace game::app {

// F1.1.2 pause overlay. Leaving keeps only the last auto-save (progress inside the stage is lost).
class PauseController final {
public:
    PauseController(AppServices& services, ActiveRun& run, SceneNavigator& nav) noexcept
        : nav_(nav), flow_(run, services.saves, nav) {}

    void resume() { nav_.pop(); }
    void openDeck() { nav_.push(SceneId::DeckView); }
    void openSettings() { nav_.push(SceneId::Settings); }
    void quitToMenu() { flow_.returnToMenu(); }
    void quitGame() { nav_.quit(); }

private:
    SceneNavigator& nav_;
    StageFlow flow_;
};

}  // namespace game::app
