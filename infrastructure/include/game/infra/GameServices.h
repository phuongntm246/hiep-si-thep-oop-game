#pragma once

#include <filesystem>
#include <memory>

#include "game/core/run/RewardService.h"
#include "game/core/run/ScoreCalculator.h"
#include "game/core/run/ShopGenerator.h"
#include "game/core/run/TreasureGenerator.h"
#include "game/infra/data/ContentDatabase.h"
#include "game/infra/factories/AiRegistry.h"
#include "game/infra/factories/EffectRegistry.h"
#include "game/infra/factories/EnemyFactory.h"
#include "game/infra/factories/ItemFactories.h"
#include "game/infra/run/RunFactory.h"

namespace game::infra {

// Facade + composition root of the data side: owns the registries, the content and every factory/service
// built on them, wired in dependency order (members are declared, so constructed, in that order).
// Non-copyable and non-movable because the members hold references to each other.
class GameServices final {
public:
    static std::unique_ptr<GameServices> load(const std::filesystem::path& dataDir);  // throws DataLoadError
    GameServices(EffectRegistry effects, AiRegistry ais, std::unique_ptr<ContentDatabase> content);
    GameServices(const GameServices&) = delete;
    GameServices& operator=(const GameServices&) = delete;

    const ContentDatabase& content() const noexcept { return *content_; }
    const EffectRegistry& effects() const noexcept { return effects_; }
    const AiRegistry& ais() const noexcept { return ais_; }
    const CardFactory& cards() const noexcept { return cards_; }
    const RelicFactory& relics() const noexcept { return relics_; }
    const PotionFactory& potions() const noexcept { return potions_; }
    const EnemyFactory& enemies() const noexcept { return enemies_; }
    const StageFactory& stages() const noexcept { return stages_; }
    const RunFactory& runs() const noexcept { return runs_; }
    const core::RewardService& rewards() const noexcept { return rewards_; }
    const core::ShopGenerator& shops() const noexcept { return shops_; }
    const core::TreasureGenerator& treasures() const noexcept { return treasures_; }
    const core::ScoreCalculator& score() const noexcept { return score_; }

private:
    EffectRegistry effects_;
    AiRegistry ais_;
    std::unique_ptr<ContentDatabase> content_;
    CardFactory cards_;
    RelicFactory relics_;
    PotionFactory potions_;
    EnemyFactory enemies_;
    StageFactory stages_;
    RunFactory runs_;
    core::RewardService rewards_;
    core::ShopGenerator shops_;
    core::TreasureGenerator treasures_;
    core::ScoreCalculator score_;
};

}  // namespace game::infra
