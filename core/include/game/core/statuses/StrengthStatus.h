#pragma once

#include "game/core/StatusEffect.h"

namespace game::core {

// Adds its stacks to outgoing attack damage; never decays during a battle.
class StrengthStatus final : public StatusEffect {
public:
    explicit StrengthStatus(int stacks);
    StatusType type() const override { return StatusType::Strength; }
    bool decaysAtEndOfTurn() const override { return false; }
    int flatDamageBonus() const override { return stacks(); }
};

}  // namespace game::core
