#pragma once

#include <string>
#include <vector>

#include "game/core/Types.h"
#include "game/core/run/EffectSpec.h"

namespace game::core {

// Data record for one version (base or upgraded) of a card. Invariants: cost >= 0, effects non-empty.
class CardVersionDefinition final {
public:
    CardVersionDefinition(int cost, bool exhaust, std::string description, std::vector<EffectSpec> effects);

    int cost() const noexcept { return cost_; }
    bool exhaust() const noexcept { return exhaust_; }
    const std::string& description() const noexcept { return description_; }
    const std::vector<EffectSpec>& effects() const noexcept { return effects_; }

private:
    int cost_;
    bool exhaust_;
    std::string description_;
    std::vector<EffectSpec> effects_;
};

// Data record for a card kind (cards.json). A CardFactory turns it into a playable Card.
class CardDefinition final {
public:
    CardDefinition(std::string id, std::string title, CardType type, Rarity rarity, Targeting targeting,
                   CardVersionDefinition base, CardVersionDefinition upgraded);

    const std::string& id() const noexcept { return id_; }
    const std::string& title() const noexcept { return title_; }
    CardType type() const noexcept { return type_; }
    Rarity rarity() const noexcept { return rarity_; }
    Targeting targeting() const noexcept { return targeting_; }
    const CardVersionDefinition& base() const noexcept { return base_; }
    const CardVersionDefinition& upgraded() const noexcept { return upgraded_; }

private:
    std::string id_;
    std::string title_;
    CardType type_;
    Rarity rarity_;
    Targeting targeting_;
    CardVersionDefinition base_;
    CardVersionDefinition upgraded_;
};

}  // namespace game::core
