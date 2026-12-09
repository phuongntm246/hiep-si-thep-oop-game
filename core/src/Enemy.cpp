#include "game/core/Enemy.h"

#include <stdexcept>
#include <utility>

namespace game::core {

Enemy::Enemy(std::string id, std::string name, int maxHp, std::unique_ptr<IEnemyAI> ai)
    : Combatant(std::move(name), maxHp, maxHp), id_(std::move(id)), ai_(std::move(ai)) {
    if (!ai_) throw std::invalid_argument("Enemy: null AI");
}

void Enemy::decideNextMove() { intent_ = ai_->decideNextMove(*this).intent(); }

void Enemy::replan(const EnemyMove& move) { intent_ = move.intent(); }

void Enemy::executeMove(ICombatContext& ctx) {
    if (!isAlive()) return;
    ai_->executeMove(*this, ctx);
}

}  // namespace game::core
