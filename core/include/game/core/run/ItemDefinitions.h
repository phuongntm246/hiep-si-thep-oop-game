#pragma once

#include <string>
#include <vector>

#include "game/core/Types.h"
#include "game/core/run/EffectSpec.h"

namespace game::core {

// Starter relics come only from the treasure event; common/uncommon ones from elites and the shop.
enum class RelicTier { Starter, Common, Uncommon };

// Data record for a relic kind (relics.json). Invariants: id/name non-empty, effects non-empty.
class RelicDefinition final {
public:
    RelicDefinition(std::string id, std::string name, std::string description, RelicTier tier, RelicTrigger trigger,
                    std::vector<EffectSpec> effects);

    const std::string& id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
    const std::string& description() const noexcept { return description_; }
    RelicTier tier() const noexcept { return tier_; }
    RelicTrigger trigger() const noexcept { return trigger_; }
    const std::vector<EffectSpec>& effects() const noexcept { return effects_; }
    int effectValue() const noexcept { return effects_.front().value(); }  // spec §5.1 "EffectValue"

private:
    std::string id_;
    std::string name_;
    std::string description_;
    RelicTier tier_;
    RelicTrigger trigger_;
    std::vector<EffectSpec> effects_;
};

// Data record for a potion kind (potions.json). Invariants: id/name non-empty, effects non-empty.
class PotionDefinition final {
public:
    PotionDefinition(std::string id, std::string name, std::string description, Rarity rarity, Targeting targeting,
                     std::vector<EffectSpec> effects);

    const std::string& id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
    const std::string& description() const noexcept { return description_; }
    Rarity rarity() const noexcept { return rarity_; }
    Targeting targeting() const noexcept { return targeting_; }
    const std::vector<EffectSpec>& effects() const noexcept { return effects_; }
    int effectValue() const noexcept { return effects_.front().value(); }  // spec §5.1 "EffectValue"

private:
    std::string id_;
    std::string name_;
    std::string description_;
    Rarity rarity_;
    Targeting targeting_;
    std::vector<EffectSpec> effects_;
};

}  // namespace game::core
