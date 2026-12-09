#pragma once

#include <optional>
#include <string>
#include <vector>

#include "game/core/Types.h"
#include "game/core/run/EffectSpec.h"

namespace game::infra {

enum class EnemyTier { Normal, Elite, Boss };

// One move of an enemy (enemies.json "moves"). Invariants: id/name non-empty, effects non-empty.
class MoveDefinition final {
public:
    MoveDefinition(std::string id, std::string name, core::IntentType intent, std::vector<core::EffectSpec> effects);

    const std::string& id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
    core::IntentType intent() const noexcept { return intent_; }
    const std::vector<core::EffectSpec>& effects() const noexcept { return effects_; }

private:
    std::string id_;
    std::string name_;
    core::IntentType intent_;
    std::vector<core::EffectSpec> effects_;
};

// One weighted entry of a weightedRandom AI. Invariant: weight >= 1.
class WeightedMove final {
public:
    WeightedMove(std::string moveId, int weight);
    const std::string& moveId() const noexcept { return moveId_; }
    int weight() const noexcept { return weight_; }

private:
    std::string moveId_;
    int weight_;
};

// Data record of an enemy AI ("ai" object). Generic on purpose: `type` selects the creator in the
// AiRegistry, which reads only the fields it needs and rejects missing ones (OCP: a new AI type is a new
// creator, not a new record). Nested AIs (phases) are AiSpecs too.
class AiSpec final {
public:
    AiSpec(std::string type, std::vector<std::string> opening, std::vector<std::string> loop,
           std::vector<WeightedMove> weightedMoves, std::optional<int> maxConsecutive, std::optional<int> thresholdHp,
           std::vector<core::EffectSpec> onEnter, std::vector<AiSpec> phases);

    const std::string& type() const noexcept { return type_; }
    const std::vector<std::string>& opening() const noexcept { return opening_; }
    const std::vector<std::string>& loop() const noexcept { return loop_; }
    const std::vector<WeightedMove>& weightedMoves() const noexcept { return weightedMoves_; }
    const std::optional<int>& maxConsecutive() const noexcept { return maxConsecutive_; }
    const std::optional<int>& thresholdHp() const noexcept { return thresholdHp_; }
    const std::vector<core::EffectSpec>& onEnter() const noexcept { return onEnter_; }
    const std::vector<AiSpec>& phases() const noexcept { return phases_; }
    std::vector<std::string> referencedMoves() const;  // every move id, nested phases included

private:
    std::string type_;
    std::vector<std::string> opening_;
    std::vector<std::string> loop_;
    std::vector<WeightedMove> weightedMoves_;
    std::optional<int> maxConsecutive_;
    std::optional<int> thresholdHp_;
    std::vector<core::EffectSpec> onEnter_;
    std::vector<AiSpec> phases_;
};

// Data record for an enemy kind (enemies.json). Infrastructure-only: core services never need it (ISP).
class EnemyDefinition final {
public:
    EnemyDefinition(std::string id, std::string name, EnemyTier tier, int maxHp, std::vector<MoveDefinition> moves,
                    AiSpec ai);

    const std::string& id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
    EnemyTier tier() const noexcept { return tier_; }
    int maxHp() const noexcept { return maxHp_; }
    const std::vector<MoveDefinition>& moves() const noexcept { return moves_; }
    const MoveDefinition& move(const std::string& moveId) const;  // throws std::out_of_range
    const AiSpec& ai() const noexcept { return ai_; }

private:
    std::string id_;
    std::string name_;
    EnemyTier tier_;
    int maxHp_;
    std::vector<MoveDefinition> moves_;
    AiSpec ai_;
};

}  // namespace game::infra
