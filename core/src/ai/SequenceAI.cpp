#include "game/core/ai/SequenceAI.h"

#include <stdexcept>
#include <utility>

namespace game::core {

SequenceAI::SequenceAI(std::vector<EnemyMove> opening, std::vector<EnemyMove> loop)
    : opening_(std::move(opening)), loop_(std::move(loop)) {
    if (loop_.empty()) throw std::invalid_argument("SequenceAI: loop must not be empty");
}

const EnemyMove& SequenceAI::decideNextMove(const Enemy& /*self*/) {
    planned_ = step_ < opening_.size() ? &opening_[step_] : &loop_[(step_ - opening_.size()) % loop_.size()];
    ++step_;
    return *planned_;
}

void SequenceAI::executeMove(Enemy& self, ICombatContext& ctx) {
    if (!planned_) throw std::logic_error("SequenceAI::executeMove before decideNextMove");
    const EnemyMove* move = planned_;
    planned_ = nullptr;
    move->execute(self, ctx);
}

}  // namespace game::core
