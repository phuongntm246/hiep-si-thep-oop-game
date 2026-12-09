#pragma once

#include <string>
#include <vector>

#include "game/core/run/CardDefinition.h"
#include "game/core/run/GameConfig.h"
#include "game/core/run/ItemDefinitions.h"
#include "game/core/run/StageDefinition.h"

namespace game::core {

// Abstraction (DIP + ISP): the read-only content lookups run services need. Infrastructure implements it
// from the JSON files; core never sees a file or a JSON value. Lists keep data-file order (deterministic).
class IContentCatalog {
public:
    virtual ~IContentCatalog() = default;

    virtual const CardDefinition& card(const std::string& id) const = 0;  // throws std::out_of_range
    virtual std::vector<const CardDefinition*> cards() const = 0;
    virtual const RelicDefinition& relic(const std::string& id) const = 0;  // throws std::out_of_range
    virtual std::vector<const RelicDefinition*> relics() const = 0;
    virtual const PotionDefinition& potion(const std::string& id) const = 0;  // throws std::out_of_range
    virtual std::vector<const PotionDefinition*> potions() const = 0;
    virtual const StageDefinition& stage(int index) const = 0;  // 1-based; throws std::out_of_range
    virtual int stageCount() const = 0;
    virtual const GameConfig& config() const = 0;

    bool hasCard(const std::string& id) const;
    bool hasRelic(const std::string& id) const;
    bool hasPotion(const std::string& id) const;
};

}  // namespace game::core
