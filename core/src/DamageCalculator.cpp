#include "game/core/DamageCalculator.h"

#include <algorithm>
#include <cmath>

#include "game/core/Combatant.h"

namespace game::core {

int DamageCalculator::compute(int base, const Combatant* attacker, const Combatant& defender) {
    double damage = std::max(0, base + (attacker ? attacker->flatDamageBonus() : 0));
    if (attacker) damage *= attacker->outgoingMultiplier();
    damage *= defender.incomingMultiplier();
    return static_cast<int>(std::floor(damage));
}

}  // namespace game::core
