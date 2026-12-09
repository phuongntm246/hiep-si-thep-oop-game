#pragma once

#include "game/core/ICardEffect.h"
#include "game/core/Types.h"

namespace game::core {

// Strategy: Grants Block.
class BlockEffect final : public ICardEffect {
public:
    BlockEffect(int amount, EffectTarget target);
    void execute(Combatant& source, Combatant* target, ICombatContext& ctx) const override;
    void contributeToIntent(Intent& intent) const override;

private:
    int amount_;
    EffectTarget target_;
};

}  // namespace game::core
