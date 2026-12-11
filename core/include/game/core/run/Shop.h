#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "game/core/run/RunSession.h"

namespace game::core {

// Display category of a shelf item (label/colour in the view). Buying never branches on it.
enum class ItemKind { Card, Potion, Relic };

// UI maps NotEnoughGold to "Không đủ Vàng".
enum class ShopResult { Ok, InvalidIndex, SoldOut, NotEnoughGold, PotionSlotsFull, RemovalUnavailable, RemovalUsed,
                        DeckTooSmall };

// Abstract shelf item (Polymorphism, OCP): each kind knows its display data, its own purchase precondition and
// how to grant itself, so Shop::buy has no type switch. A new kind of goods is one subclass, one ItemKind value
// (its display category), one ShopGenerator line and one case in the shop view's style switch (-Werror=switch
// makes a missing case a build error). Price and sold flag are the common state; only the owning Shop checks,
// grants and marks sold (NVI: the hooks are private, Shop is a friend), so a view holding a const offer can
// never bypass buy().
class ShopOffer {
public:
    virtual ~ShopOffer() = default;
    ShopOffer(const ShopOffer&) = delete;
    ShopOffer& operator=(const ShopOffer&) = delete;

    virtual ItemKind kind() const noexcept = 0;
    virtual const std::string& id() const noexcept = 0;
    virtual const std::string& name() const noexcept = 0;
    virtual const std::string& description() const noexcept = 0;
    int price() const noexcept { return price_; }
    bool isSold() const noexcept { return sold_; }

protected:
    explicit ShopOffer(int price);  // price >= 0

private:
    friend class Shop;
    virtual ShopResult precheck(const Player& player) const;  // extra precondition besides gold; Ok by default
    virtual void grantTo(Player& player) const = 0;          // builds the item first: a factory error changes nothing

    int price_;
    bool sold_ = false;
};

// State of one shop visit (UC08). Encapsulation: every failed purchase leaves gold, deck and items unchanged;
// card removal at most once. Owns its offers (composition).
class Shop final {
public:
    Shop(std::vector<std::unique_ptr<ShopOffer>> offers, int removalPrice, bool removalOffered,
         int minDeckSize);  // offers non-null

    std::size_t offerCount() const noexcept { return offers_.size(); }
    const ShopOffer& offer(std::size_t index) const;  // throws std::out_of_range
    int removalPrice() const noexcept { return removalPrice_; }
    bool removalAvailable() const noexcept { return removalOffered_ && !removalUsed_; }

    // Checks InvalidIndex -> SoldOut -> the offer's own precheck (e.g. PotionSlotsFull) -> NotEnoughGold,
    // then grants and pays.
    ShopResult buy(RunSession& session, std::size_t offerIndex);
    // Checks RemovalUnavailable -> RemovalUsed -> InvalidIndex -> DeckTooSmall (deck <= min) -> NotEnoughGold.
    ShopResult removeCard(RunSession& session, std::size_t deckIndex);

private:
    std::vector<std::unique_ptr<ShopOffer>> offers_;
    int removalPrice_;
    bool removalOffered_;
    bool removalUsed_ = false;
    int minDeckSize_;
};

}  // namespace game::core
