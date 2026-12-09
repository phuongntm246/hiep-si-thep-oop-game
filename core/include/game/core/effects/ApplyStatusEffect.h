#pragma once

#include "game/core/ICardEffect.h"
#include "game/core/Types.h"

namespace game::core {

// Strategy: Applies stacks of a status (buff or debuff).
class ApplyStatusEffect final : public ICardEffect {
public:
    ApplyStatusEffect(StatusType status, int stacks, EffectTarget target);
    void execute(Combatant& source, Combatant* target, ICombatContext& ctx) const override;
    void contributeToIntent(Intent& intent) const override;

private:
    StatusType status_;
    int stacks_;
    EffectTarget target_;
};

}  // namespace game::core
