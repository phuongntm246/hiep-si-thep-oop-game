#pragma once

#include <optional>
#include <string>

#include "game/core/CardVersion.h"
#include "game/core/Types.h"

namespace game::core {

class Combatant;
class ICombatContext;

// Strategy context: a card is data plus a list of ICardEffect strategies run in order.
class Card final {
public:
    Card(std::string id, std::string title, CardType type, Rarity rarity, Targeting targeting, CardVersion base,
         std::optional<CardVersion> upgraded);

    const std::string& id() const noexcept { return id_; }
    std::string title() const;  // base title + "+" when upgraded
    int cost() const noexcept { return current_.cost(); }
    CardType type() const noexcept { return type_; }
    Rarity rarity() const noexcept { return rarity_; }
    Targeting targeting() const noexcept { return targeting_; }
    bool exhausts() const noexcept;        // exhaust flag, or any Power card
    bool requiresTarget() const noexcept;  // SingleEnemy: the UI asks for a drop target
    bool isUpgraded() const noexcept { return isUpgraded_; }
    bool canUpgrade() const noexcept { return !isUpgraded_ && upgraded_.has_value(); }
    bool upgrade();  // false if !canUpgrade()
    const std::string& description() const noexcept { return current_.description(); }
    void play(Combatant& source, Combatant* target, ICombatContext& ctx) const;  // effects in list order

private:
    std::string id_;
    std::string title_;
    CardType type_;
    Rarity rarity_;
    Targeting targeting_;
    CardVersion current_;
    std::optional<CardVersion> upgraded_;
    bool isUpgraded_ = false;
};

}  // namespace game::core
