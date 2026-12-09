#pragma once

#include <memory>
#include <string>

#include "game/core/run/IContentCatalog.h"
#include "game/core/run/IItemFactories.h"
#include "game/infra/factories/EffectRegistry.h"

namespace game::infra {

// Factory Method (§7.1B): builds a Card and its ICardEffect strategies from a CardDefinition.
// Dependency on Card/CardVersion/effects; the catalog and registry are borrowed and must outlive it.
class CardFactory final : public core::ICardFactory {
public:
    CardFactory(const core::IContentCatalog& catalog, const EffectRegistry& effects) noexcept
        : catalog_(catalog), effects_(effects) {}
    // upgraded == true runs Card::upgrade(), the same path as the Smith, so there is one upgrade rule.
    std::unique_ptr<core::Card> createCard(const std::string& id, bool upgraded) const override;

private:
    const core::IContentCatalog& catalog_;
    const EffectRegistry& effects_;
};

class RelicFactory final : public core::IRelicFactory {
public:
    RelicFactory(const core::IContentCatalog& catalog, const EffectRegistry& effects) noexcept
        : catalog_(catalog), effects_(effects) {}
    std::unique_ptr<core::Relic> createRelic(const std::string& id) const override;

private:
    const core::IContentCatalog& catalog_;
    const EffectRegistry& effects_;
};

class PotionFactory final : public core::IPotionFactory {
public:
    PotionFactory(const core::IContentCatalog& catalog, const EffectRegistry& effects) noexcept
        : catalog_(catalog), effects_(effects) {}
    std::unique_ptr<core::Potion> createPotion(const std::string& id) const override;

private:
    const core::IContentCatalog& catalog_;
    const EffectRegistry& effects_;
};

}  // namespace game::infra
