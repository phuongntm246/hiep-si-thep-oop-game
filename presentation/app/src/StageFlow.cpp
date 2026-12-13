#include "game/app/StageFlow.h"

#include <utility>

#include "game/app/UiText.h"

namespace game::app {

template <typename Write>
void StageFlow::persist(Write&& write) {
    try {
        write();
    } catch (const infra::SaveError&) {
        run_.reportSaveFailure(text::kSaveFailed);
    }
}

void StageFlow::startRun(infra::RunBundle bundle) {
    run_.start(std::move(bundle));
    persist([this] { saves_.save(run_.session()); });
    nav_.replace(SceneId::Map);
}

void StageFlow::finishBattle(const core::CombatEngine& engine) {
    core::RunSession& session = run_.session();
    if (engine.outcome() == core::BattleOutcome::Victory) {
        session.recordVictory(engine.enemiesDefeated());
    } else {
        session.recordDefeat(engine.enemiesDefeated());
        persist([this] { saves_.erase(); });  // a lost run cannot be continued
    }
    nav_.replace(SceneId::Result);
}

void StageFlow::completeStage() {
    if (stageCompleted_) return;
    core::RunSession& session = run_.session();
    session.completeCurrentStage();
    stageCompleted_ = true;
    if (session.isFinished()) {
        persist([this] { saves_.erase(); });  // the run is won: nothing left to continue
        nav_.replace(SceneId::Result);
    } else {
        persist([this, &session] { saves_.save(session); });
        nav_.replace(SceneId::Map);
    }
}

void StageFlow::returnToMenu() { nav_.resetTo(SceneId::MainMenu); }

}  // namespace game::app
