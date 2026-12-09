#include "game/core/Relic.h"

#include <utility>

#include "Require.h"
#include "game/core/Player.h"

namespace game::core {

Relic::Relic(std::string id, std::string name, RelicTrigger trigger, std::vector<std::unique_ptr<ICardEffect>> effects)
    : id_(std::move(id)), name_(std::move(name)), trigger_(trigger), effects_(std::move(effects)) {
    detail::requireNonEmpty(effects_, "Relic effects");
}

void Relic::onTrigger(RelicTrigger moment, Player& owner, ICombatContext& ctx) const {
    if (moment != trigger_) return;
    for (const auto& effect : effects_) effect->execute(owner, nullptr, ctx);
}

}  // namespace game::core
