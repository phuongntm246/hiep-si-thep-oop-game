#include "game/app/StageFlow.h"

#include <utility>

namespace game::app {

void StageFlow::startRun(infra::RunBundle bundle) {
    run_.start(std::move(bundle));
    saves_.save(run_.session());
    nav_.replace(SceneId::Map);
}

void StageFlow::finishBattle(const core::CombatEngine& engine) {
    core::RunSession& session = run_.session();
    if (engine.outcome() == core::BattleOutcome::Victory) {
        session.recordVictory(engine.enemiesDefeated());
    } else {
        session.recordDefeat(engine.enemiesDefeated());
        saves_.erase();  // a lost run cannot be continued
    }
    nav_.replace(SceneId::Result);
}

void StageFlow::completeStage() {
    core::RunSession& session = run_.session();
    session.completeCurrentStage();
    if (session.isFinished()) {
        saves_.erase();  // the run is won: nothing left to continue
        nav_.replace(SceneId::Result);
    } else {
        saves_.save(session);
        nav_.replace(SceneId::Map);
    }
}

void StageFlow::returnToMenu() {
    run_.end();
    nav_.resetTo(SceneId::MainMenu);
}

}  // namespace game::app
