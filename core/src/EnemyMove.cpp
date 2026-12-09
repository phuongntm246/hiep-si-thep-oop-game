#include "game/core/EnemyMove.h"

#include <utility>

#include "Require.h"
#include "game/core/Enemy.h"
#include "game/core/ICombatContext.h"
#include "game/core/Player.h"

namespace game::core {

EnemyMove::EnemyMove(std::string id, std::string name, IntentType type,
                     std::vector<std::unique_ptr<ICardEffect>> effects)
    : id_(std::move(id)), name_(std::move(name)), type_(type), effects_(std::move(effects)) {
    detail::requireNonEmpty(effects_, "EnemyMove effects");
}

Intent EnemyMove::intent() const {
    Intent result(type_);
    for (const auto& effect : effects_) effect->contributeToIntent(result);
    return result;
}

void EnemyMove::execute(Enemy& self, ICombatContext& ctx) const {
    Player& player = ctx.combatPlayer();
    for (const auto& effect : effects_) effect->execute(self, &player, ctx);
}

}  // namespace game::core
