#pragma once

#include <memory>
#include <vector>

#include "game/core/CombatEngine.h"
#include "game/core/Enemy.h"
#include "game/core/IRandom.h"
#include "game/core/run/RunSession.h"
#include "game/infra/GameServices.h"

namespace game::app {

// Everything one battle on the current node needs. Member order = destruction safety: the engine (which borrows
// the enemies and rng) goes first, the rng (which random AIs borrow) last.
class BattleSession final {
public:
    BattleSession(core::RunSession& session, std::unique_ptr<core::IRandom> rng, const infra::GameServices& game);
    BattleSession(const BattleSession&) = delete;
    BattleSession& operator=(const BattleSession&) = delete;

    core::CombatEngine& engine() noexcept { return *engine_; }
    const core::CombatEngine& engine() const noexcept { return *engine_; }

private:
    std::unique_ptr<core::IRandom> rng_;                 // the stage's stream (ActiveRun::stageRandom)
    std::vector<std::unique_ptr<core::Enemy>> enemies_;  // composition
    std::unique_ptr<core::CombatEngine> engine_;         // composition
};

}  // namespace game::app
