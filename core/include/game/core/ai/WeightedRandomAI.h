#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "game/core/IEnemyAI.h"
#include "game/core/IRandom.h"

namespace game::core {

// Strategy: weighted random pick; a move already used maxConsecutive times in a row is left out of
// the roll (only while another move is available).
class WeightedRandomAI final : public IEnemyAI {
public:
    WeightedRandomAI(std::vector<EnemyMove> moves, std::vector<int> weights, int maxConsecutive, IRandom& rng);
    void decideNextMove(const Enemy& self) override;
    const EnemyMove* plannedMove() const noexcept override { return planned_; }
    void executeMove(Enemy& self, ICombatContext& ctx) override;

private:
    bool isExcluded(std::size_t index) const;

    std::vector<EnemyMove> moves_;
    std::vector<int> weights_;
    int maxConsecutive_;
    IRandom& rng_;  // association: must outlive the enemy
    std::optional<std::size_t> last_;
    int streak_ = 0;
    const EnemyMove* planned_ = nullptr;  // points into moves_; kept after running (still the shown intent)
};

}  // namespace game::core
