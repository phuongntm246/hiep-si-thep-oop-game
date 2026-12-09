#pragma once

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "game/core/run/IContentCatalog.h"
#include "game/infra/data/DataLoadError.h"
#include "game/infra/data/EnemyDefinition.h"

namespace game::infra {

class AiRegistry;
class EffectRegistry;

// All content definitions of the game, loaded once at startup (F1.3.3). Implements core's IContentCatalog
// (Realization) and adds enemy definitions, which only infrastructure needs (ISP).
class ContentDatabase final : public core::IContentCatalog {
public:
    // Reads cards/enemies/relics/potions/stages/config.json from dataDir and validates them completely
    // (schemas, ranges, unique ids, references, effect/AI types). Throws DataLoadError.
    static std::unique_ptr<ContentDatabase> loadFrom(const std::filesystem::path& dataDir);
    static std::unique_ptr<ContentDatabase> loadFrom(const std::filesystem::path& dataDir, const EffectRegistry& effects,
                                                     const AiRegistry& ais);

    // In-memory construction; throws std::invalid_argument on a duplicate id or non-contiguous stages.
    ContentDatabase(std::vector<core::CardDefinition> cards, std::vector<EnemyDefinition> enemies,
                    std::vector<core::RelicDefinition> relics, std::vector<core::PotionDefinition> potions,
                    std::vector<core::StageDefinition> stages, core::GameConfig config);
    ContentDatabase(const ContentDatabase&) = delete;
    ContentDatabase& operator=(const ContentDatabase&) = delete;

    const core::CardDefinition& card(const std::string& id) const override;
    std::vector<const core::CardDefinition*> cards() const override;
    const core::RelicDefinition& relic(const std::string& id) const override;
    std::vector<const core::RelicDefinition*> relics() const override;
    const core::PotionDefinition& potion(const std::string& id) const override;
    std::vector<const core::PotionDefinition*> potions() const override;
    const core::StageDefinition& stage(int index) const override;
    int stageCount() const override { return static_cast<int>(stages_.size()); }
    const core::GameConfig& config() const override { return config_; }

    const EnemyDefinition& enemy(const std::string& id) const;  // throws std::out_of_range
    std::vector<const EnemyDefinition*> enemies() const;

private:
    std::vector<core::CardDefinition> cards_;
    std::vector<EnemyDefinition> enemies_;
    std::vector<core::RelicDefinition> relics_;
    std::vector<core::PotionDefinition> potions_;
    std::vector<core::StageDefinition> stages_;
    core::GameConfig config_;
    std::unordered_map<std::string, std::size_t> cardIndex_;
    std::unordered_map<std::string, std::size_t> enemyIndex_;
    std::unordered_map<std::string, std::size_t> relicIndex_;
    std::unordered_map<std::string, std::size_t> potionIndex_;
};

}  // namespace game::infra
