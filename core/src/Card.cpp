#include "game/core/Card.h"

#include <utility>

#include "Require.h"

namespace game::core {

CardVersion::CardVersion(int cost, bool exhaust, std::string description,
                         std::vector<std::unique_ptr<ICardEffect>> effects)
    : cost_(detail::requireNonNegative(cost, "CardVersion cost")),
      exhaust_(exhaust),
      description_(std::move(description)),
      effects_(std::move(effects)) {
    detail::requireNonEmpty(effects_, "CardVersion effects");
}

Card::Card(std::string id, std::string title, CardType type, Rarity rarity, Targeting targeting, CardVersion base,
           std::optional<CardVersion> upgraded)
    : id_(std::move(id)),
      title_(std::move(title)),
      type_(type),
      rarity_(rarity),
      targeting_(targeting),
      current_(std::move(base)),
      upgraded_(std::move(upgraded)) {}

std::string Card::title() const { return isUpgraded_ ? title_ + "+" : title_; }

bool Card::exhausts() const noexcept { return current_.exhaust() || type_ == CardType::Power; }

bool Card::requiresTarget() const noexcept { return targeting_ == Targeting::SingleEnemy; }

bool Card::upgrade() {
    if (!canUpgrade()) return false;
    current_ = std::move(*upgraded_);
    upgraded_.reset();
    isUpgraded_ = true;
    return true;
}

void Card::play(Combatant& source, Combatant* target, ICombatContext& ctx) const {
    for (const auto& effect : current_.effects()) effect->execute(source, target, ctx);
}

}  // namespace game::core
