#pragma once

#include <optional>
#include <string>
#include <vector>

#include "game/core/run/ItemDefinitions.h"
#include "game/core/run/NodeType.h"

namespace game::core {

// What a Shop node puts on sale. Invariants: all counts >= 0.
class ShopLayout final {
public:
    ShopLayout(int cards, int potions, int relics, bool cardRemoval);

    int cards() const noexcept { return cards_; }
    int potions() const noexcept { return potions_; }
    int relics() const noexcept { return relics_; }
    bool cardRemoval() const noexcept { return cardRemoval_; }

private:
    int cards_;
    int potions_;
    int relics_;
    bool cardRemoval_;
};

enum class EventOptionKind { Gold, RandomRelic };

// One choice offered by a treasure event, before it is resolved against the run.
class EventOptionSpec final {
public:
    static EventOptionSpec gold(int amount);           // amount >= 0
    static EventOptionSpec randomRelic(RelicTier tier);

    EventOptionKind kind() const noexcept { return kind_; }
    int amount() const noexcept { return amount_; }
    RelicTier relicTier() const noexcept { return tier_; }

private:
    EventOptionSpec(EventOptionKind kind, int amount, RelicTier tier) noexcept : kind_(kind), amount_(amount), tier_(tier) {}

    EventOptionKind kind_;
    int amount_;
    RelicTier tier_;
};

// Data record for one map stage (stages.json). Invariants: index >= 1; enemies non-empty exactly for
// combat nodes; a shop layout exactly for Shop nodes; event options non-empty exactly for EventTreasure.
class StageDefinition final {
public:
    StageDefinition(int index, NodeType type, std::string title, std::vector<std::string> enemyIds,
                    std::optional<ShopLayout> shop, std::vector<EventOptionSpec> eventOptions);

    int index() const noexcept { return index_; }
    NodeType type() const noexcept { return type_; }
    const std::string& title() const noexcept { return title_; }
    const std::vector<std::string>& enemyIds() const noexcept { return enemyIds_; }
    const ShopLayout& shop() const;  // throws std::logic_error unless type() == Shop
    const std::vector<EventOptionSpec>& eventOptions() const noexcept { return eventOptions_; }

private:
    int index_;
    NodeType type_;
    std::string title_;
    std::vector<std::string> enemyIds_;
    std::optional<ShopLayout> shop_;
    std::vector<EventOptionSpec> eventOptions_;
};

}  // namespace game::core
