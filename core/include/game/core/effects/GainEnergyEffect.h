#pragma once

#include "game/core/ICardEffect.h"
#include "game/core/Types.h"

namespace game::core {

// Strategy: Gives the player energy (may exceed max).
class GainEnergyEffect final : public ICardEffect {
public:
    explicit GainEnergyEffect(int amount);
    void execute(Combatant& source, Combatant* target, ICombatContext& ctx) const override;

private:
    int amount_;
};

}  // namespace game::core
