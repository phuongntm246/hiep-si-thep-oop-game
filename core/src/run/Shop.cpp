#include "game/core/run/Shop.h"

#include <stdexcept>
#include <utility>

#include "../Require.h"
#include "ContentPicker.h"
#include "game/core/run/ShopGenerator.h"
#include "game/core/run/ShopOffers.h"

namespace game::core {

ShopOffer::ShopOffer(int price) : price_(detail::requireNonNegative(price, "ShopOffer price")) {}

ShopResult ShopOffer::precheck(const Player& /*player*/) const { return ShopResult::Ok; }

CardOffer::CardOffer(const CardDefinition& card, int price, const ICardFactory& factory)
    : ShopOffer(price), card_(card), factory_(factory) {}

void CardOffer::grantTo(Player& player) const { player.addCard(factory_.createCard(card_.id(), false)); }

PotionOffer::PotionOffer(const PotionDefinition& potion, int price, const IPotionFactory& factory)
    : ShopOffer(price), potion_(potion), factory_(factory) {}

ShopResult PotionOffer::precheck(const Player& player) const {
    for (std::size_t slot = 0; slot < static_cast<std::size_t>(player.potionSlots()); ++slot)
        if (!player.potionAt(slot)) return ShopResult::Ok;
    return ShopResult::PotionSlotsFull;
}

void PotionOffer::grantTo(Player& player) const { player.addPotion(factory_.createPotion(potion_.id())); }

RelicOffer::RelicOffer(const RelicDefinition& relic, int price, const IRelicFactory& factory)
    : ShopOffer(price), relic_(relic), factory_(factory) {}

void RelicOffer::grantTo(Player& player) const { player.addRelic(factory_.createRelic(relic_.id())); }

Shop::Shop(std::vector<std::unique_ptr<ShopOffer>> offers, int removalPrice, bool removalOffered, int minDeckSize)
    : offers_(std::move(offers)),
      removalPrice_(detail::requireNonNegative(removalPrice, "Shop removalPrice")),
      removalOffered_(removalOffered),
      minDeckSize_(detail::requirePositive(minDeckSize, "Shop minDeckSize")) {
    detail::requireNoNulls(offers_, "Shop offers");
}

const ShopOffer& Shop::offer(std::size_t index) const { return *offers_.at(index); }

ShopResult Shop::buy(RunSession& session, std::size_t offerIndex) {
    if (offerIndex >= offers_.size()) return ShopResult::InvalidIndex;
    ShopOffer& offer = *offers_[offerIndex];
    if (offer.sold_) return ShopResult::SoldOut;
    Player& player = session.player();
    if (const ShopResult check = offer.precheck(player); check != ShopResult::Ok) return check;
    if (player.gold() < offer.price()) return ShopResult::NotEnoughGold;

    offer.grantTo(player);  // may throw before anything changed; paying afterwards cannot fail
    player.trySpendGold(offer.price());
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

    // The only place that maps data kinds to concrete offers (like TreasureGenerator for event options).
    std::vector<std::unique_ptr<ShopOffer>> offers;
    for (const std::string& id : detail::pickCards(catalog_, layout.cards(), 0, rules.cardWeights(), rng)) {
        const CardDefinition& card = catalog_.card(id);
        offers.push_back(std::make_unique<CardOffer>(card, rules.cardPrice(card.rarity()), cards_));
    }

    std::vector<const PotionDefinition*> potionPool;
    for (const PotionDefinition* potion : catalog_.potions())
        if (rules.sellsPotionRarity(potion->rarity())) potionPool.push_back(potion);
    for (const PotionDefinition* potion : detail::pickDistinct(std::move(potionPool), layout.potions(), rng))
        offers.push_back(std::make_unique<PotionOffer>(*potion, rules.potionPrice(potion->rarity()), potions_));

    std::vector<const RelicDefinition*> relicPool;
    for (const RelicDefinition* relic : detail::unownedRelics(catalog_, session.player()))
        if (rules.sellsRelicTier(relic->tier())) relicPool.push_back(relic);
    for (const RelicDefinition* relic : detail::pickDistinct(std::move(relicPool), layout.relics(), rng))
        offers.push_back(std::make_unique<RelicOffer>(*relic, rules.relicPrice(relic->tier()), relics_));

    return Shop(std::move(offers), rules.removalPrice(), layout.cardRemoval(), rules.minDeckSize());
}

}  // namespace game::core
