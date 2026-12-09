#pragma once

#include <vector>

#include "game/core/Types.h"

namespace game::core {

class Combatant;
class ICombatContext;

namespace detail {

// Shared by the effect strategies: Enemy -> {target} if alive, Self -> {source}, AllEnemies -> living enemies.
std::vector<Combatant*> resolveTargets(EffectTarget kind, Combatant& source, Combatant* target, ICombatContext& ctx);

}  // namespace detail
}  // namespace game::core
