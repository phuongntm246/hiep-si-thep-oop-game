#pragma once

namespace game::core {

// Rule numbers loaded from data (config.json); encapsulated so they are validated once.
class CombatRules final {
public:
    CombatRules(int drawPerTurn, int maxHandSize, double weakMultiplier, double vulnerableMultiplier);

    int drawPerTurn() const noexcept { return drawPerTurn_; }
    int maxHandSize() const noexcept { return maxHandSize_; }
    double weakMultiplier() const noexcept { return weakMultiplier_; }
    double vulnerableMultiplier() const noexcept { return vulnerableMultiplier_; }

private:
    int drawPerTurn_;
    int maxHandSize_;
    double weakMultiplier_;
    double vulnerableMultiplier_;
};

}  // namespace game::core
