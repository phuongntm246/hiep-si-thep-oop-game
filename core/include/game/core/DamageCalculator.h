#pragma once

namespace game::core {

class Combatant;

// The single damage formula (SRP): base + flat bonuses, x outgoing, x incoming, one floor at the end.
class DamageCalculator final {
public:
    DamageCalculator() = delete;
    // attacker == nullptr means pure damage: only the defender's incoming modifiers apply.
    static int compute(int base, const Combatant* attacker, const Combatant& defender);
    // Same formula with the defender's incoming multiplier given (previews of a hit that lands later).
    static int compute(int base, const Combatant* attacker, double incomingMultiplier);
};

}  // namespace game::core
