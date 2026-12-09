#pragma once

#include <cstddef>
#include <vector>

#include "game/core/IEnemyAI.h"

namespace game::core {

// Strategy: plays the opening moves once, then cycles the loop forever.
class SequenceAI final : public IEnemyAI {
public:
    SequenceAI(std::vector<EnemyMove> opening, std::vector<EnemyMove> loop);  // loop non-empty
    const EnemyMove& decideNextMove(const Enemy& self) override;
    void executeMove(Enemy& self, ICombatContext& ctx) override;

private:
    std::vector<EnemyMove> opening_;
    std::vector<EnemyMove> loop_;
    std::size_t step_ = 0;
    const EnemyMove* planned_ = nullptr;  // points into opening_/loop_
};

}  // namespace game::core
