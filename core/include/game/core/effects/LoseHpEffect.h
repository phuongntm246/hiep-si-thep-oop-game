#pragma once

#include "game/core/ICardEffect.h"
#include "game/core/Types.h"

namespace game::core {

// Strategy: Removes HP directly, ignoring Block and modifiers.
class LoseHpEffect final : public ICardEffect {
public:
    LoseHpEffect(int amount, EffectTarget target);
    void execute(Combatant& source, Combatant* target, ICombatContext& ctx) const override;

private:
    int amount_;
    EffectTarget target_;
};

}  // namespace game::core
