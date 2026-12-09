#pragma once

#include "game/core/ICardEffect.h"
#include "game/core/Types.h"

namespace game::core {

// Strategy: Attack damage through the full formula; multi-hit stops once the target dies.
class DamageEffect final : public ICardEffect {
public:
    DamageEffect(int amount, EffectTarget target, int hits = 1);
    void execute(Combatant& source, Combatant* target, ICombatContext& ctx) const override;
    void contributeToIntent(Intent& intent) const override;

private:
    int amount_;
    EffectTarget target_;
    int hits_;
};

}  // namespace game::core
