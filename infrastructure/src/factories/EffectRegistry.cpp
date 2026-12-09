#include "game/infra/factories/EffectRegistry.h"

#include "game/core/effects/ApplyStatusEffect.h"
#include "game/core/effects/BlockEffect.h"
#include "game/core/effects/DamageEffect.h"
#include "game/core/effects/DrawCardsEffect.h"
#include "game/core/effects/GainEnergyEffect.h"
#include "game/core/effects/HealEffect.h"
#include "game/core/effects/LifestealEffect.h"
#include "game/core/effects/LoseHpEffect.h"
#include "game/core/effects/PureDamageEffect.h"

namespace game::infra {

std::unique_ptr<core::ICardEffect> StatusEffectCreator::create(const core::EffectSpec& spec) const {
    detail::requireSingleApplication(spec);
    return std::make_unique<core::ApplyStatusEffect>(status_, spec.value(), spec.target());
}

void EffectRegistry::add(std::string type, std::unique_ptr<IEffectCreator> creator) {
    if (!creator) throw std::invalid_argument("EffectRegistry::add: null creator for '" + type + "'");
    if (type.empty()) throw std::invalid_argument("EffectRegistry::add: empty type");
    if (has(type)) throw std::invalid_argument("EffectRegistry::add: duplicate type '" + type + "'");
    creators_.emplace(std::move(type), std::move(creator));
}

bool EffectRegistry::has(const std::string& type) const { return creators_.count(type) != 0; }

const IEffectCreator& EffectRegistry::creator(const std::string& type) const {
    const auto it = creators_.find(type);
    if (it == creators_.end()) throw std::out_of_range("unknown effect type '" + type + "'");
    return *it->second;
}

bool EffectRegistry::usesTarget(const std::string& type) const { return creator(type).usesTarget(); }

std::unique_ptr<core::ICardEffect> EffectRegistry::create(const core::EffectSpec& spec) const {
    return creator(spec.type()).create(spec);
}

std::vector<std::unique_ptr<core::ICardEffect>> EffectRegistry::createAll(
    const std::vector<core::EffectSpec>& specs) const {
    std::vector<std::unique_ptr<core::ICardEffect>> effects;
    effects.reserve(specs.size());
    for (const core::EffectSpec& spec : specs) effects.push_back(create(spec));
    return effects;
}

EffectRegistry EffectRegistry::withDefaults() {
    using namespace core;
    EffectRegistry registry;
    registry.add("damage", std::make_unique<MultiHitEffectCreator<DamageEffect>>());
    registry.add("pureDamage", std::make_unique<MultiHitEffectCreator<PureDamageEffect>>());
    registry.add("block", std::make_unique<TargetedEffectCreator<BlockEffect>>());
    registry.add("heal", std::make_unique<TargetedEffectCreator<HealEffect>>());
    registry.add("lifesteal", std::make_unique<TargetedEffectCreator<LifestealEffect>>());
    registry.add("loseHp", std::make_unique<TargetedEffectCreator<LoseHpEffect>>());
    registry.add("strength", std::make_unique<StatusEffectCreator>(StatusType::Strength));
    registry.add("weak", std::make_unique<StatusEffectCreator>(StatusType::Weak));
    registry.add("vulnerable", std::make_unique<StatusEffectCreator>(StatusType::Vulnerable));
    registry.add("draw", std::make_unique<UntargetedEffectCreator<DrawCardsEffect>>());
    registry.add("energy", std::make_unique<UntargetedEffectCreator<GainEnergyEffect>>());
    return registry;
}

}  // namespace game::infra
