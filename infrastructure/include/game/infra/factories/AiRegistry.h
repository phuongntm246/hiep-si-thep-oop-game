#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "game/core/EnemyMove.h"
#include "game/core/IEnemyAI.h"
#include "game/core/IRandom.h"
#include "game/infra/data/EnemyDefinition.h"
#include "game/infra/factories/EffectRegistry.h"

namespace game::infra {

class AiRegistry;

// What an AI creator may use while building one enemy's AI: fresh moves from the enemy's definition,
// effects, nested AIs (through the registry) and the battle random source.
class AiBuildContext final {
public:
    AiBuildContext(const EnemyDefinition& enemy, const EffectRegistry& effects, const AiRegistry& ais,
                   core::IRandom& rng) noexcept
        : enemy_(enemy), effects_(effects), ais_(ais), rng_(rng) {}

    const EnemyDefinition& enemy() const noexcept { return enemy_; }
    core::EnemyMove move(const std::string& moveId) const;  // throws std::out_of_range for an unknown move
    std::vector<core::EnemyMove> moves(const std::vector<std::string>& moveIds) const;
    std::vector<std::unique_ptr<core::ICardEffect>> effects(const std::vector<core::EffectSpec>& specs) const;
    std::unique_ptr<core::IEnemyAI> ai(const AiSpec& spec) const;
    core::IRandom& rng() const noexcept { return rng_; }  // must outlive the enemy

private:
    const EnemyDefinition& enemy_;
    const EffectRegistry& effects_;
    const AiRegistry& ais_;
    core::IRandom& rng_;
};

// Factory Method: one creator per AI "type". Throws std::invalid_argument when a needed field is missing.
class IAiCreator {
public:
    virtual ~IAiCreator() = default;
    virtual std::unique_ptr<core::IEnemyAI> create(const AiSpec& spec, const AiBuildContext& ctx) const = 0;
};

class SequenceAiCreator final : public IAiCreator {  // "sequence": opening (optional) + loop
public:
    std::unique_ptr<core::IEnemyAI> create(const AiSpec& spec, const AiBuildContext& ctx) const override;
};

class WeightedRandomAiCreator final : public IAiCreator {  // "weightedRandom": moves + maxConsecutive
public:
    std::unique_ptr<core::IEnemyAI> create(const AiSpec& spec, const AiBuildContext& ctx) const override;
};

class PhasedAiCreator final : public IAiCreator {  // "phased": thresholdHp + onEnter + exactly 2 phases
public:
    std::unique_ptr<core::IEnemyAI> create(const AiSpec& spec, const AiBuildContext& ctx) const override;
};

// Registry (OCP): a new AI = IEnemyAI subclass + creator + one add() call.
class AiRegistry final {
public:
    AiRegistry() = default;
    AiRegistry(AiRegistry&&) noexcept = default;
    AiRegistry& operator=(AiRegistry&&) noexcept = default;

    void add(std::string type, std::unique_ptr<IAiCreator> creator);  // throws std::invalid_argument on duplicate/null
    bool has(const std::string& type) const;
    std::unique_ptr<core::IEnemyAI> create(const AiSpec& spec, const AiBuildContext& ctx) const;  // out_of_range if unknown

    static AiRegistry withDefaults();  // sequence, weightedRandom, phased

private:
    std::unordered_map<std::string, std::unique_ptr<IAiCreator>> creators_;
};

}  // namespace game::infra
