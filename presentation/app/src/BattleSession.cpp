#include "game/app/BattleSession.h"

#include <utility>

namespace game::app {

BattleSession::BattleSession(core::RunSession& session, std::unique_ptr<core::IRandom> rng,
                             const infra::GameServices& game)
    : rng_(std::move(rng)), enemies_(game.enemies().createEncounter(session.currentNode(), *rng_)) {
    std::vector<core::Enemy*> raw;
    raw.reserve(enemies_.size());
    for (const auto& enemy : enemies_) raw.push_back(enemy.get());
    engine_ = std::make_unique<core::CombatEngine>(session.player(), std::move(raw), *rng_,
                                                   game.content().config().combat());
}

}  // namespace game::app
