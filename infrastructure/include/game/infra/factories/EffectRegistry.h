#pragma once

#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "game/core/ICardEffect.h"
#include "game/core/Types.h"
#include "game/core/run/EffectSpec.h"

namespace game::infra {

// Factory Method: one creator per effect "type" string. Creators throw std::invalid_argument for a spec
// they cannot build (e.g. `times` on an effect that has no hits).
class IEffectCreator {
public:
    virtual ~IEffectCreator() = default;
    virtual std::unique_ptr<core::ICardEffect> create(const core::EffectSpec& spec) const = 0;
    virtual bool usesTarget() const { return true; }  // false: the spec's target is ignored (draw, energy)
};

namespace detail {
inline void requireSingleApplication(const core::EffectSpec& spec) {
    if (spec.times() != 1) throw std::invalid_argument("effect '" + spec.type() + "' does not support times");
}
}  // namespace detail

// TEffect(value, target); single application.
template <class TEffect>
class TargetedEffectCreator final : public IEffectCreator {
public:
    std::unique_ptr<core::ICardEffect> create(const core::EffectSpec& spec) const override {
        detail::requireSingleApplication(spec);
        return std::make_unique<TEffect>(spec.value(), spec.target());
    }
};

// TEffect(value, target, times); multi-hit attacks.
template <class TEffect>
class MultiHitEffectCreator final : public IEffectCreator {
public:
    std::unique_ptr<core::ICardEffect> create(const core::EffectSpec& spec) const override {
        return std::make_unique<TEffect>(spec.value(), spec.target(), spec.times());
    }
};

// TEffect(value); the player is always the receiver.
template <class TEffect>
class UntargetedEffectCreator final : public IEffectCreator {
public:
    std::unique_ptr<core::ICardEffect> create(const core::EffectSpec& spec) const override {
        detail::requireSingleApplication(spec);
        return std::make_unique<TEffect>(spec.value());
    }
    bool usesTarget() const override { return false; }
};

// ApplyStatusEffect(status, value, target) for one fixed StatusType.
class StatusEffectCreator final : public IEffectCreator {
public:
    explicit StatusEffectCreator(core::StatusType status) noexcept : status_(status) {}
    std::unique_ptr<core::ICardEffect> create(const core::EffectSpec& spec) const override;

private:
    core::StatusType status_;
};

// Registry (OCP): adding an effect = new ICardEffect subclass + one add() call; no switch is edited.
// The same EffectSpec -> ICardEffect path serves cards, enemy moves, relics and potions.
class EffectRegistry final {
public:
    EffectRegistry() = default;
    EffectRegistry(EffectRegistry&&) noexcept = default;
    EffectRegistry& operator=(EffectRegistry&&) noexcept = default;

    void add(std::string type, std::unique_ptr<IEffectCreator> creator);  // throws std::invalid_argument on duplicate/null
    bool has(const std::string& type) const;
    bool usesTarget(const std::string& type) const;  // throws std::out_of_range for unknown type
    std::unique_ptr<core::ICardEffect> create(const core::EffectSpec& spec) const;  // std::out_of_range for unknown type
    std::vector<std::unique_ptr<core::ICardEffect>> createAll(const std::vector<core::EffectSpec>& specs) const;

    // damage, pureDamage, block, strength, weak, vulnerable, heal, lifesteal, loseHp, draw, energy
    static EffectRegistry withDefaults();

private:
    const IEffectCreator& creator(const std::string& type) const;

    std::unordered_map<std::string, std::unique_ptr<IEffectCreator>> creators_;
};

}  // namespace game::infra
