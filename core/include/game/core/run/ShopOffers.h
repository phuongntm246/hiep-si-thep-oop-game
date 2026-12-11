#pragma once

#include "game/core/run/CardDefinition.h"
#include "game/core/run/IItemFactories.h"
#include "game/core/run/ItemDefinitions.h"
#include "game/core/run/Shop.h"

namespace game::core {

// Concrete shelf items. Each borrows its data definition and the factory that builds it (both outlive the shop).

class CardOffer final : public ShopOffer {
public:
    CardOffer(const CardDefinition& card, int price, const ICardFactory& factory);

    ItemKind kind() const noexcept override { return ItemKind::Card; }
    const std::string& id() const noexcept override { return card_.id(); }
    const std::string& name() const noexcept override { return card_.title(); }
    const std::string& description() const noexcept override { return card_.base().description(); }

private:
    void grantTo(Player& player) const override;

    const CardDefinition& card_;
    const ICardFactory& factory_;
};

class PotionOffer final : public ShopOffer {
public:
    PotionOffer(const PotionDefinition& potion, int price, const IPotionFactory& factory);

    ItemKind kind() const noexcept override { return ItemKind::Potion; }
    const std::string& id() const noexcept override { return potion_.id(); }
    const std::string& name() const noexcept override { return potion_.name(); }
    const std::string& description() const noexcept override { return potion_.description(); }

private:
    ShopResult precheck(const Player& player) const override;  // PotionSlotsFull when every slot is taken
    void grantTo(Player& player) const override;

    const PotionDefinition& potion_;
    const IPotionFactory& factory_;
};

class RelicOffer final : public ShopOffer {
public:
    RelicOffer(const RelicDefinition& relic, int price, const IRelicFactory& factory);

    ItemKind kind() const noexcept override { return ItemKind::Relic; }
    const std::string& id() const noexcept override { return relic_.id(); }
    const std::string& name() const noexcept override { return relic_.name(); }
    const std::string& description() const noexcept override { return relic_.description(); }

private:
    void grantTo(Player& player) const override;

    const RelicDefinition& relic_;
    const IRelicFactory& factory_;
};

}  // namespace game::core
