#pragma once

#include <memory>
#include <string>
#include <vector>

#include "game/core/Enemy.h"
#include "game/core/IRandom.h"
#include "game/core/run/StageNode.h"
#include "game/infra/data/ContentDatabase.h"
#include "game/infra/factories/AiRegistry.h"
#include "game/infra/factories/EffectRegistry.h"

namespace game::infra {

// Factory Method: builds Enemies (moves + AI strategy) from enemies.json definitions.
// battleRng is used by random AIs and must outlive the returned enemies.
class EnemyFactory final {
public:
    EnemyFactory(const ContentDatabase& content, const EffectRegistry& effects, const AiRegistry& ais) noexcept
        : content_(content), effects_(effects), ais_(ais) {}

    std::unique_ptr<core::Enemy> create(const std::string& enemyId, core::IRandom& battleRng) const;
    std::vector<std::unique_ptr<core::Enemy>> createEncounter(const core::StageNode& node, core::IRandom& battleRng) const;

private:
    const ContentDatabase& content_;
    const EffectRegistry& effects_;
    const AiRegistry& ais_;
};

}  // namespace game::infra
