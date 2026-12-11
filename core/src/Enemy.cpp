#include "game/core/Enemy.h"

#include <stdexcept>
#include <utility>

namespace game::core {

Enemy::Enemy(std::string id, std::string name, int maxHp, std::unique_ptr<IEnemyAI> ai)
    : Combatant(std::move(name), maxHp, maxHp), id_(std::move(id)), ai_(std::move(ai)) {
    if (!ai_) throw std::invalid_argument("Enemy: null AI");
}

const Intent& Enemy::nextIntent() const noexcept {
    static const Intent none;
    const EnemyMove* move = ai_->plannedMove();
    return move ? move->intent() : none;
}

void Enemy::decideNextMove() { ai_->decideNextMove(*this); }

void Enemy::executeMove(ICombatContext& ctx) {
    if (!isAlive()) return;
    ai_->executeMove(*this, ctx);
}

}  // namespace game::core
