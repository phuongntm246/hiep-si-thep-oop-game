#pragma once

namespace game::core {

class Combatant;
class ICombatContext;
class Intent;

// Strategy: one atomic effect shared by cards, enemy moves, relics and potions. Immutable once built.
class ICardEffect {
public:
    virtual ~ICardEffect() = default;
    virtual void execute(Combatant& source, Combatant* target, ICombatContext& ctx) const = 0;
    virtual void contributeToIntent(Intent& /*intent*/) const {}  // default: nothing to show
};

}  // namespace game::core
