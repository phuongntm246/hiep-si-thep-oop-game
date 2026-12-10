#pragma once

#include "game/app/ActiveRun.h"
#include "game/app/SceneNavigator.h"
#include "game/core/CombatEngine.h"
#include "game/infra/run/RunFactory.h"
#include "game/infra/save/SaveManager.h"

namespace game::app {

// SRP: the single place that moves a run between stages, auto-saves (spec §4.3) and erases a finished run's save.
class StageFlow final {
public:
    StageFlow(ActiveRun& run, const infra::SaveManager& saves, SceneNavigator& nav) noexcept
        : run_(run), saves_(saves), nav_(nav) {}

    void startRun(infra::RunBundle bundle);  // new or continued run: hold it, save, open the Map
    // After a battle has ended: records victory/defeat on the run; defeat erases the save. Opens Result.
    void finishBattle(const core::CombatEngine& engine);
    // Current node done: completes it; run won -> erase save + Result; otherwise auto-save + Map.
    void completeStage();
    void returnToMenu();  // drops the run in memory (the last auto-save stays) and resets to MainMenu

private:
    ActiveRun& run_;
    const infra::SaveManager& saves_;
    SceneNavigator& nav_;
};

}  // namespace game::app
