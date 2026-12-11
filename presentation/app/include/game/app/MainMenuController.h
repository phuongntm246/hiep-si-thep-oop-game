#pragma once

#include <string>

#include "game/app/ActiveRun.h"
#include "game/app/AppServices.h"
#include "game/app/SceneNavigator.h"
#include "game/app/StageFlow.h"

namespace game::app {

// UC01: new run / continue / settings / quit.
class MainMenuController final {
public:
    // Ends any run still held: the menu is built after resetTo destroyed every scene borrowing it (F1 lifetime).
    MainMenuController(AppServices& services, ActiveRun& run, SceneNavigator& nav);

    void refresh();  // probes save.json: Missing/Corrupt -> Continue disabled + notice; shows a failed auto-save
    bool canContinue() const noexcept { return canContinue_; }
    const std::string& notice() const noexcept { return notice_; }

    void newRun();       // fresh run from config (seed from services.newSeed) -> save -> Map
    void continueRun();  // restore save.json -> Map; on failure Continue is disabled and notice explains
    void openSettings();
    void quitGame();

private:
    void showSaveFailure();

    AppServices& services_;
    ActiveRun& run_;
    SceneNavigator& nav_;
    StageFlow flow_;
    bool canContinue_ = false;
    std::string notice_;
};

}  // namespace game::app
