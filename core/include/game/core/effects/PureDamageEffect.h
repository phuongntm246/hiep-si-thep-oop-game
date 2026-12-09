#pragma once

#include "game/core/ICardEffect.h"
#include "game/core/Types.h"

namespace game::core {

// Strategy: Damage that ignores the source's modifiers (potions); the target's Vulnerable and Block still apply.
class PureDamageEffect final : public ICardEffect {
public:
    PureDamageEffect(int amount, EffectTarget target, int hits = 1);
    void execute(Combatant& source, Combatant* target, ICombatContext& ctx) const override;
    void contributeToIntent(Intent& intent) const override;

private:
    int amount_;
    EffectTarget target_;
    int hits_;
};

}  // namespace game::core
