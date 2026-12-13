#include "game/core/DamageCalculator.h"

#include <algorithm>
#include <cmath>

#include "game/core/Combatant.h"

namespace game::core {

namespace {
// Absorbs binary rounding of data-driven multipliers (24 x 0.7 x 1.25 is 20.999999999999996 as a double, not 21)
// so the single floor never drops a point the decimal product does not lose.
constexpr double kRoundingSlack = 1e-9;
}  // namespace

int DamageCalculator::compute(int base, const Combatant* attacker, const Combatant& defender) {
    return compute(base, attacker, defender.incomingMultiplier());
}

int DamageCalculator::compute(int base, const Combatant* attacker, double incomingMultiplier) {
    double damage = std::max(0, base + (attacker ? attacker->flatDamageBonus() : 0));
    if (attacker) damage *= attacker->outgoingMultiplier();
    damage *= incomingMultiplier;
    return static_cast<int>(std::floor(damage + kRoundingSlack));
}

}  // namespace game::core
