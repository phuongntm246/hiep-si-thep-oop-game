#include "game/core/ai/WeightedRandomAI.h"

#include <stdexcept>
#include <utility>

namespace game::core {

WeightedRandomAI::WeightedRandomAI(std::vector<EnemyMove> moves, std::vector<int> weights, int maxConsecutive,
                                   IRandom& rng)
    : moves_(std::move(moves)), weights_(std::move(weights)), maxConsecutive_(maxConsecutive), rng_(rng) {
    if (moves_.empty()) throw std::invalid_argument("WeightedRandomAI: no moves");
    if (weights_.size() != moves_.size()) throw std::invalid_argument("WeightedRandomAI: one weight per move");
    for (int w : weights_)
        if (w <= 0) throw std::invalid_argument("WeightedRandomAI: weights must be > 0");
    if (maxConsecutive_ < 1) throw std::invalid_argument("WeightedRandomAI: maxConsecutive must be >= 1");
}

bool WeightedRandomAI::isExcluded(std::size_t index) const {
    return moves_.size() > 1 && last_ == index && streak_ >= maxConsecutive_;
}

const EnemyMove& WeightedRandomAI::decideNextMove(const Enemy& /*self*/) {
    int total = 0;
    for (std::size_t i = 0; i < moves_.size(); ++i)
        if (!isExcluded(i)) total += weights_[i];

    int roll = rng_.nextInt(1, total);
    std::size_t chosen = 0;
    for (std::size_t i = 0; i < moves_.size(); ++i) {
        if (isExcluded(i)) continue;
        chosen = i;
        roll -= weights_[i];
        if (roll <= 0) break;
    }

    streak_ = (last_ == chosen) ? streak_ + 1 : 1;
    last_ = chosen;
    planned_ = &moves_[chosen];
    return *planned_;
}

void WeightedRandomAI::executeMove(Enemy& self, ICombatContext& ctx) {
    if (!planned_) throw std::logic_error("WeightedRandomAI::executeMove before decideNextMove");
    const EnemyMove* move = planned_;
    planned_ = nullptr;
    move->execute(self, ctx);
}

}  // namespace game::core
