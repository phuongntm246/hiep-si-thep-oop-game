#pragma once

#include "game/core/StatusEffect.h"

namespace game::core {

// Scales outgoing attack damage; the multiplier does not grow with stacks (stacks = turns).
class WeakStatus final : public StatusEffect {
public:
    WeakStatus(int stacks, double multiplier);
    StatusType type() const override { return StatusType::Weak; }
    bool decaysAtEndOfTurn() const override { return true; }
    double outgoingMultiplier() const override { return multiplier_; }

private:
    double multiplier_;
};

}  // namespace game::core
