#pragma once

#include "game/core/ICardEffect.h"
#include "game/core/Types.h"

namespace game::core {

// Strategy: Draws cards for the player.
class DrawCardsEffect final : public ICardEffect {
public:
    explicit DrawCardsEffect(int count);
    void execute(Combatant& source, Combatant* target, ICombatContext& ctx) const override;

private:
    int count_;
};

}  // namespace game::core
