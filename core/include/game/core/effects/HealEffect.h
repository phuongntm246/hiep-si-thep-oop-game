#pragma once

#include "game/core/ICardEffect.h"
#include "game/core/Types.h"

namespace game::core {

// Strategy: Restores HP, capped at max HP.
class HealEffect final : public ICardEffect {
public:
    HealEffect(int amount, EffectTarget target);
    void execute(Combatant& source, Combatant* target, ICombatContext& ctx) const override;

private:
    int amount_;
    EffectTarget target_;
};

}  // namespace game::core
