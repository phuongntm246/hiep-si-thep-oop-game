#include "game/core/effects/TargetResolver.h"

#include <stdexcept>

#include "game/core/Combatant.h"
#include "game/core/Enemy.h"
#include "game/core/ICombatContext.h"

namespace game::core::detail {

std::vector<Combatant*> resolveTargets(EffectTarget kind, Combatant& source, Combatant* target, ICombatContext& ctx) {
    switch (kind) {
        case EffectTarget::Enemy:
            if (target && target->isAlive()) return {target};
            return {};
        case EffectTarget::Self: return {&source};
        case EffectTarget::AllEnemies: {
            const std::vector<Enemy*> enemies = ctx.livingEnemies();
            return std::vector<Combatant*>(enemies.begin(), enemies.end());
        }
    }
    throw std::invalid_argument("resolveTargets: unknown EffectTarget");
}

}  // namespace game::core::detail
