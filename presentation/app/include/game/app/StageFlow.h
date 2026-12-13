#pragma once

#include "game/app/ActiveRun.h"
#include "game/app/SceneNavigator.h"
#include "game/core/CombatEngine.h"
#include "game/infra/run/RunFactory.h"
#include "game/infra/save/ISaveRepository.h"

namespace game::app {

// SRP: the single place that moves a run between stages, auto-saves (spec §4.3) and erases a finished run's save.
// It is also the single place that handles infra::SaveError: the run keeps going in memory, navigation still
// happens, and ActiveRun carries a Vietnamese notice for the next screen.
class StageFlow final {
public:
    StageFlow(ActiveRun& run, const infra::ISaveRepository& saves, SceneNavigator& nav) noexcept
        : run_(run), saves_(saves), nav_(nav) {}

    void startRun(infra::RunBundle bundle);  // new or continued run: hold it, save, open the Map
    // After a battle has ended: records victory/defeat on the run; defeat erases the save. Opens Result.
    void finishBattle(const core::CombatEngine& engine);
    // Current node done: completes it; run won -> erase save + Result; otherwise auto-save + Map.
    // One flow serves one screen, so only its first request counts: a repeated one in the same frame (key and
    // click together, a second click before the scene is replaced) must not complete the next stage as well.
    void completeStage();
    // Resets to MainMenu. The run itself is dropped by MainMenuController, i.e. only after the scene stack is
    // cleared: scenes below an overlay are still drawn this frame and borrow the run (the last auto-save stays).
    void returnToMenu();

private:
    template <typename Write>
    void persist(Write&& write);  // runs a save/erase; SaveError -> notice, never an exception

    ActiveRun& run_;
    const infra::ISaveRepository& saves_;
    SceneNavigator& nav_;
    bool stageCompleted_ = false;
};

}  // namespace game::app
