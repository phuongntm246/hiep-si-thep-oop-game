#include "game/core/run/Shop.h"

#include <stdexcept>
#include <utility>

#include "../Require.h"
#include "ContentPicker.h"
#include "game/core/run/ShopGenerator.h"

namespace game::core {

namespace {

bool hasFreePotionSlot(const Player& player) {
    for (std::size_t slot = 0; slot < static_cast<std::size_t>(player.potionSlots()); ++slot)
        if (!player.potionAt(slot)) return true;
    return false;
}

}  // namespace

ShopOffer::ShopOffer(ItemKind kind, std::string id, int price)
    : kind_(kind), id_(std::move(id)), price_(detail::requireNonNegative(price, "ShopOffer price")) {
    if (id_.empty()) throw std::invalid_argument("ShopOffer id must not be empty");
}

Shop::Shop(std::vector<ShopOffer> offers, int removalPrice, bool removalOffered, int minDeckSize,
           const ICardFactory& cards, const IRelicFactory& relics, const IPotionFactory& potions)
    : offers_(std::move(offers)),
      removalPrice_(detail::requireNonNegative(removalPrice, "Shop removalPrice")),
      removalOffered_(removalOffered),
      minDeckSize_(detail::requirePositive(minDeckSize, "Shop minDeckSize")),
      cards_(&cards),
      relics_(&relics),
      potions_(&potions) {}

ShopResult Shop::buy(RunSession& session, std::size_t offerIndex) {
    if (offerIndex >= offers_.size()) return ShopResult::InvalidIndex;
    ShopOffer& offer = offers_[offerIndex];
    if (offer.sold_) return ShopResult::SoldOut;
    Player& player = session.player();
    if (offer.kind() == ItemKind::Potion && !hasFreePotionSlot(player)) return ShopResult::PotionSlotsFull;
    if (player.gold() < offer.price()) return ShopResult::NotEnoughGold;

    switch (offer.kind()) {  // build the item before paying so a factory error changes nothing
        case ItemKind::Card: {
            std::unique_ptr<Card> card = cards_->createCard(offer.id(), false);
            player.trySpendGold(offer.price());
            player.addCard(std::move(card));
            break;
        }
        case ItemKind::Potion: {
            std::unique_ptr<Potion> potion = potions_->createPotion(offer.id());
            player.trySpendGold(offer.price());
            player.addPotion(std::move(potion));
            break;
        }
        case ItemKind::Relic: {
            std::unique_ptr<Relic> relic = relics_->createRelic(offer.id());
            player.trySpendGold(offer.price());
            player.addRelic(std::move(relic));
            break;
        }
    }
    offer.sold_ = true;
    return ShopResult::Ok;
}

ShopResult Shop::removeCard(RunSession& session, std::size_t deckIndex) {
    if (!removalOffered_) return ShopResult::RemovalUnavailable;
    if (removalUsed_) return ShopResult::RemovalUsed;
    Player& player = session.player();
    if (deckIndex >= player.deckSize()) return ShopResult::InvalidIndex;
    if (player.deckSize() <= static_cast<std::size_t>(minDeckSize_)) return ShopResult::DeckTooSmall;
    if (!player.trySpendGold(removalPrice_)) return ShopResult::NotEnoughGold;
    player.removeCard(deckIndex);
    removalUsed_ = true;
    return ShopResult::Ok;
}

ShopGenerator::ShopGenerator(const IContentCatalog& catalog, const ICardFactory& cards, const IRelicFactory& relics,
                             const IPotionFactory& potions)
    : catalog_(catalog), cards_(cards), relics_(relics), potions_(potions) {}

Shop ShopGenerator::generate(const RunSession& session, IRandom& rng) const {
    if (session.isFinished() || session.currentNode().nodeType() != NodeType::Shop)
        throw std::logic_error("ShopGenerator::generate: current node is not a Shop");
    const ShopLayout& layout = catalog_.stage(session.currentStage()).shop();
    const ShopRules& rules = catalog_.config().shop();

    std::vector<ShopOffer> offers;
    for (const std::string& id : detail::pickCards(catalog_, layout.cards(), 0, rules.cardWeights(), rng))
        offers.emplace_back(ItemKind::Card, id, rules.cardPrice(catalog_.card(id).rarity()));

    std::vector<const PotionDefinition*> potionPool;
    for (const PotionDefinition* potion : catalog_.potions())
        if (rules.sellsPotionRarity(potion->rarity())) potionPool.push_back(potion);
    for (const PotionDefinition* potion : detail::pickDistinct(std::move(potionPool), layout.potions(), rng))
        offers.emplace_back(ItemKind::Potion, potion->id(), rules.potionPrice(potion->rarity()));

    std::vector<const RelicDefinition*> relicPool;
    for (const RelicDefinition* relic : detail::unownedRelics(catalog_, session.player()))
        if (rules.sellsRelicTier(relic->tier())) relicPool.push_back(relic);
    for (const RelicDefinition* relic : detail::pickDistinct(std::move(relicPool), layout.relics(), rng))
        offers.emplace_back(ItemKind::Relic, relic->id(), rules.relicPrice(relic->tier()));

    return Shop(std::move(offers), rules.removalPrice(), layout.cardRemoval(), rules.minDeckSize(), cards_, relics_,
                potions_);
}

}  // namespace game::core
