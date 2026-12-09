#pragma once

#include "game/core/StatusEffect.h"

namespace game::core {

// Scales incoming damage; the multiplier does not grow with stacks (stacks = turns).
class VulnerableStatus final : public StatusEffect {
public:
    VulnerableStatus(int stacks, double multiplier);
    StatusType type() const override { return StatusType::Vulnerable; }
    bool decaysAtEndOfTurn() const override { return true; }
    double incomingMultiplier() const override { return multiplier_; }

private:
    double multiplier_;
};

}  // namespace game::core
