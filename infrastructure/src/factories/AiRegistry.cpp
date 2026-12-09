#include "game/infra/factories/AiRegistry.h"

#include <stdexcept>
#include <utility>

#include "game/core/ai/PhasedAI.h"
#include "game/core/ai/SequenceAI.h"
#include "game/core/ai/WeightedRandomAI.h"

namespace game::infra {

core::EnemyMove AiBuildContext::move(const std::string& moveId) const {
    const MoveDefinition& def = enemy_.move(moveId);
    return core::EnemyMove(def.id(), def.name(), def.intent(), effects_.createAll(def.effects()));
}

std::vector<core::EnemyMove> AiBuildContext::moves(const std::vector<std::string>& moveIds) const {
    std::vector<core::EnemyMove> result;
    result.reserve(moveIds.size());
    for (const std::string& id : moveIds) result.push_back(move(id));
    return result;
}

std::vector<std::unique_ptr<core::ICardEffect>> AiBuildContext::effects(const std::vector<core::EffectSpec>& specs) const {
    return effects_.createAll(specs);
}

std::unique_ptr<core::IEnemyAI> AiBuildContext::ai(const AiSpec& spec) const { return ais_.create(spec, *this); }

std::unique_ptr<core::IEnemyAI> SequenceAiCreator::create(const AiSpec& spec, const AiBuildContext& ctx) const {
    if (spec.loop().empty()) throw std::invalid_argument("sequence AI needs a non-empty \"loop\"");
    return std::make_unique<core::SequenceAI>(ctx.moves(spec.opening()), ctx.moves(spec.loop()));
}

std::unique_ptr<core::IEnemyAI> WeightedRandomAiCreator::create(const AiSpec& spec, const AiBuildContext& ctx) const {
    if (spec.weightedMoves().empty()) throw std::invalid_argument("weightedRandom AI needs \"moves\"");
    if (!spec.maxConsecutive()) throw std::invalid_argument("weightedRandom AI needs \"maxConsecutive\"");
    std::vector<core::EnemyMove> moves;
    std::vector<int> weights;
    for (const WeightedMove& entry : spec.weightedMoves()) {
        moves.push_back(ctx.move(entry.moveId()));
        weights.push_back(entry.weight());
    }
    return std::make_unique<core::WeightedRandomAI>(std::move(moves), std::move(weights), *spec.maxConsecutive(),
                                                    ctx.rng());
}

std::unique_ptr<core::IEnemyAI> PhasedAiCreator::create(const AiSpec& spec, const AiBuildContext& ctx) const {
    if (!spec.thresholdHp()) throw std::invalid_argument("phased AI needs \"thresholdHp\"");
    if (*spec.thresholdHp() < 1 || *spec.thresholdHp() >= ctx.enemy().maxHp())
        throw std::invalid_argument("phased AI thresholdHp must be in 1..maxHp-1");
    if (spec.phases().size() != 2) throw std::invalid_argument("phased AI needs \"phase1\" and \"phase2\"");
    return std::make_unique<core::PhasedAI>(ctx.ai(spec.phases()[0]), ctx.ai(spec.phases()[1]), *spec.thresholdHp(),
                                            ctx.effects(spec.onEnter()));
}

void AiRegistry::add(std::string type, std::unique_ptr<IAiCreator> creator) {
    if (!creator) throw std::invalid_argument("AiRegistry::add: null creator for '" + type + "'");
    if (type.empty()) throw std::invalid_argument("AiRegistry::add: empty type");
    if (has(type)) throw std::invalid_argument("AiRegistry::add: duplicate type '" + type + "'");
    creators_.emplace(std::move(type), std::move(creator));
}

bool AiRegistry::has(const std::string& type) const { return creators_.count(type) != 0; }

std::unique_ptr<core::IEnemyAI> AiRegistry::create(const AiSpec& spec, const AiBuildContext& ctx) const {
    const auto it = creators_.find(spec.type());
    if (it == creators_.end()) throw std::out_of_range("unknown AI type '" + spec.type() + "'");
    return it->second->create(spec, ctx);
}

AiRegistry AiRegistry::withDefaults() {
    AiRegistry registry;
    registry.add("sequence", std::make_unique<SequenceAiCreator>());
    registry.add("weightedRandom", std::make_unique<WeightedRandomAiCreator>());
    registry.add("phased", std::make_unique<PhasedAiCreator>());
    return registry;
}

}  // namespace game::infra
