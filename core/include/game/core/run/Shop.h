#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "game/core/run/IItemFactories.h"
#include "game/core/run/RunSession.h"

namespace game::core {

enum class ItemKind { Card, Potion, Relic };

// One shelf item. Only the owning Shop marks it sold (it hands out const views only).
class ShopOffer final {
public:
    ShopOffer(ItemKind kind, std::string id, int price);  // id non-empty, price >= 0

    ItemKind kind() const noexcept { return kind_; }
    const std::string& id() const noexcept { return id_; }
    int price() const noexcept { return price_; }
    bool isSold() const noexcept { return sold_; }

private:
    friend class Shop;
    ItemKind kind_;
    std::string id_;
    int price_;
    bool sold_ = false;
};

// UI maps NotEnoughGold to "Không đủ Vàng".
enum class ShopResult { Ok, InvalidIndex, SoldOut, NotEnoughGold, PotionSlotsFull, RemovalUnavailable, RemovalUsed,
                        DeckTooSmall };

// State of one shop visit (UC08). Encapsulation: every failed purchase leaves gold, deck and items unchanged;
// card removal at most once. The factories are borrowed and must outlive the shop.
class Shop final {
public:
    Shop(std::vector<ShopOffer> offers, int removalPrice, bool removalOffered, int minDeckSize, const ICardFactory& cards,
         const IRelicFactory& relics, const IPotionFactory& potions);

    const std::vector<ShopOffer>& offers() const noexcept { return offers_; }
    int removalPrice() const noexcept { return removalPrice_; }
    bool removalAvailable() const noexcept { return removalOffered_ && !removalUsed_; }
    int minDeckSize() const noexcept { return minDeckSize_; }

    // Checks InvalidIndex -> SoldOut -> PotionSlotsFull (potions) -> NotEnoughGold, then pays and grants.
    ShopResult buy(RunSession& session, std::size_t offerIndex);
    // Checks RemovalUnavailable -> RemovalUsed -> InvalidIndex -> DeckTooSmall (deck <= min) -> NotEnoughGold.
    ShopResult removeCard(RunSession& session, std::size_t deckIndex);

private:
    std::vector<ShopOffer> offers_;
    int removalPrice_;
    bool removalOffered_;
    bool removalUsed_ = false;
    int minDeckSize_;
    const ICardFactory* cards_;    // association (pointers keep Shop movable)
    const IRelicFactory* relics_;
    const IPotionFactory* potions_;
};

}  // namespace game::core
