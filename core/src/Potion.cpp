#include "game/core/Potion.h"

#include <utility>

#include "Require.h"
#include "game/core/Player.h"

namespace game::core {

Potion::Potion(std::string id, std::string name, Targeting targeting, std::vector<std::unique_ptr<ICardEffect>> effects)
    : id_(std::move(id)), name_(std::move(name)), targeting_(targeting), effects_(std::move(effects)) {
    detail::requireNonEmpty(effects_, "Potion effects");
}

void Potion::use(Player& user, Combatant* target, ICombatContext& ctx) const {
    for (const auto& effect : effects_) effect->execute(user, target, ctx);
}

}  // namespace game::core
