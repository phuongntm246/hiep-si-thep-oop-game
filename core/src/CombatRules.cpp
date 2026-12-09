#include "game/core/CombatRules.h"

#include <stdexcept>

namespace game::core {

CombatRules::CombatRules(int drawPerTurn, int maxHandSize, double weakMultiplier, double vulnerableMultiplier)
    : drawPerTurn_(drawPerTurn),
      maxHandSize_(maxHandSize),
      weakMultiplier_(weakMultiplier),
      vulnerableMultiplier_(vulnerableMultiplier) {
    if (drawPerTurn < 0) throw std::invalid_argument("CombatRules: drawPerTurn < 0");
    if (maxHandSize < 1) throw std::invalid_argument("CombatRules: maxHandSize < 1");
    if (weakMultiplier < 0.0 || vulnerableMultiplier < 0.0)
        throw std::invalid_argument("CombatRules: negative multiplier");
}

}  // namespace game::core
