#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>

#include "doctest/doctest.h"
#include "game/core/Random.h"
#include "run/RunTestSupport.h"

using namespace game::core;
using namespace game::test;

namespace {

infra::RunBundle shopRun(RunSetup setup = {}) {
    setup.stage = 7;
    return makeRun(setup);
}

Shop openShop(const RunSession& session, unsigned seed = 11) {
    Random rng(seed);
    return services().shops().generate(session, rng);
}

std::vector<const ShopOffer*> offersOf(const Shop& shop) {
    std::vector<const ShopOffer*> offers;
    for (std::size_t i = 0; i < shop.offerCount(); ++i) offers.push_back(&shop.offer(i));
    return offers;
}

std::size_t firstOffer(const Shop& shop, ItemKind kind) {
    for (std::size_t i = 0; i < shop.offerCount(); ++i)
        if (shop.offer(i).kind() == kind) return i;
    FAIL("no offer of the requested kind");
    return 0;
}

}  // namespace

TEST_CASE("Shop_StockCountsMatchStage7") {
    for (unsigned seed = 0; seed < 30; ++seed) {
        infra::RunBundle run = shopRun();
        const Shop shop = openShop(run.session(), seed);
        std::map<ItemKind, std::set<std::string>> ids;
        std::map<ItemKind, int> counts;
        for (const ShopOffer* offer : offersOf(shop)) {
            ids[offer->kind()].insert(offer->id());
            ++counts[offer->kind()];
            CHECK_FALSE(offer->isSold());
        }
        CHECK(counts[ItemKind::Card] == 5);
        CHECK(counts[ItemKind::Potion] == 2);
        CHECK(counts[ItemKind::Relic] == 2);
        CHECK(ids[ItemKind::Card].size() == 5);
        CHECK(ids[ItemKind::Potion].size() == 2);
        CHECK(ids[ItemKind::Relic].size() == 2);
        for (const std::string& id : ids[ItemKind::Card]) CHECK(services().content().card(id).rarity() != Rarity::Basic);
        CHECK(shop.removalAvailable());
        CHECK(shop.removalPrice() == 75);
    }
}

TEST_CASE("Shop_PricesComeFromConfig") {
    infra::RunBundle run = shopRun();
    const Shop shop = openShop(run.session());
    const ShopRules& rules = services().content().config().shop();
    for (const ShopOffer* offer : offersOf(shop)) {
        switch (offer->kind()) {
            case ItemKind::Card: CHECK(offer->price() == rules.cardPrice(services().content().card(offer->id()).rarity())); break;
            case ItemKind::Potion: CHECK(offer->price() == rules.potionPrice(services().content().potion(offer->id()).rarity())); break;
            case ItemKind::Relic: CHECK(offer->price() == rules.relicPrice(services().content().relic(offer->id()).tier())); break;
        }
    }
}

// Each offer resolves its own display text, so no caller has to switch on the kind (regression for review F9).
TEST_CASE("Shop_OffersCarryCatalogNameAndDescription") {
    infra::RunBundle run = shopRun();
    const Shop shop = openShop(run.session());
    const IContentCatalog& content = services().content();
    for (const ShopOffer* offer : offersOf(shop)) {
        switch (offer->kind()) {
            case ItemKind::Card:
                CHECK(offer->name() == content.card(offer->id()).title());
                CHECK(offer->description() == content.card(offer->id()).base().description());
                break;
            case ItemKind::Potion:
                CHECK(offer->name() == content.potion(offer->id()).name());
                CHECK(offer->description() == content.potion(offer->id()).description());
                break;
            case ItemKind::Relic:
                CHECK(offer->name() == content.relic(offer->id()).name());
                CHECK(offer->description() == content.relic(offer->id()).description());
                break;
        }
    }
}

TEST_CASE("Shop_RelicStockExcludesOwnedAndStarter") {
    RunSetup setup;
    setup.relics = {"prep_bag", "lantern", "war_drum"};
    for (unsigned seed = 0; seed < 30; ++seed) {
        infra::RunBundle run = shopRun(setup);
        const Shop shop = openShop(run.session(), seed);
        for (const ShopOffer* offer : offersOf(shop)) {
            if (offer->kind() != ItemKind::Relic) continue;
            CHECK(services().content().relic(offer->id()).tier() != RelicTier::Starter);
            CHECK_FALSE(run.session().player().hasRelic(offer->id()));
        }
    }
}

TEST_CASE("Shop_BuyCardDeductsGoldAndAddsEntry") {
    RunSetup setup;
    setup.gold = 500;
    infra::RunBundle run = shopRun(setup);
    Shop shop = openShop(run.session());
    const std::size_t index = firstOffer(shop, ItemKind::Card);
    const ShopOffer& offer = shop.offer(index);

    CHECK(shop.buy(run.session(), index) == ShopResult::Ok);
    CHECK(run.session().gold() == 500 - offer.price());
    REQUIRE(run.session().player().deckSize() == 11);
    CHECK(run.session().player().cardAt(10).id() == offer.id());
    CHECK(shop.offer(index).isSold());
}

TEST_CASE("Shop_BuyPotionAndRelicGrantItems") {
    RunSetup setup;
    setup.gold = 1000;
    infra::RunBundle run = shopRun(setup);
    Shop shop = openShop(run.session());
    const std::size_t potion = firstOffer(shop, ItemKind::Potion);
    const std::size_t relic = firstOffer(shop, ItemKind::Relic);
    CHECK(shop.buy(run.session(), potion) == ShopResult::Ok);
    CHECK(shop.buy(run.session(), relic) == ShopResult::Ok);
    CHECK(potionIds(run.session().player()).size() == 2);
    CHECK(run.session().player().hasRelic(shop.offer(relic).id()));
    CHECK(run.session().gold() == 1000 - shop.offer(potion).price() - shop.offer(relic).price());
}

TEST_CASE("Shop_NotEnoughGoldLeavesStateUnchanged") {
    RunSetup setup;
    setup.gold = 10;
    infra::RunBundle run = shopRun(setup);
    Shop shop = openShop(run.session());
    for (std::size_t i = 0; i < shop.offerCount(); ++i) {
        CHECK(shop.buy(run.session(), i) == ShopResult::NotEnoughGold);
        CHECK_FALSE(shop.offer(i).isSold());
    }
    CHECK(shop.removeCard(run.session(), 0) == ShopResult::NotEnoughGold);
    CHECK(run.session().gold() == 10);
    CHECK(run.session().player().deckSize() == 10);
    CHECK(run.session().player().relicCount() == 0);
    CHECK(potionIds(run.session().player()).size() == 1);
    CHECK(shop.removalAvailable());
}

TEST_CASE("Shop_ExactGoldIsEnough") {
    infra::RunBundle run = shopRun();
    Shop shop = openShop(run.session());
    const std::size_t index = firstOffer(shop, ItemKind::Card);
    RunSetup setup;
    setup.gold = shop.offer(index).price();
    infra::RunBundle exact = shopRun(setup);
    CHECK(shop.buy(exact.session(), index) == ShopResult::Ok);
    CHECK(exact.session().gold() == 0);
}

TEST_CASE("Shop_SoldOutRejected") {
    RunSetup setup;
    setup.gold = 1000;
    infra::RunBundle run = shopRun(setup);
    Shop shop = openShop(run.session());
    const std::size_t index = firstOffer(shop, ItemKind::Card);
    REQUIRE(shop.buy(run.session(), index) == ShopResult::Ok);
    const int gold = run.session().gold();
    CHECK(shop.buy(run.session(), index) == ShopResult::SoldOut);
    CHECK(run.session().gold() == gold);
    CHECK(run.session().player().deckSize() == 11);
    CHECK(shop.buy(run.session(), shop.offerCount()) == ShopResult::InvalidIndex);
}

TEST_CASE("Shop_PotionSlotsFullRejected") {
    RunSetup setup;
    setup.gold = 1000;
    setup.potions = {"health_potion", "fire_potion", "block_potion"};
    infra::RunBundle run = shopRun(setup);
    Shop shop = openShop(run.session());
    const std::size_t index = firstOffer(shop, ItemKind::Potion);
    CHECK(shop.buy(run.session(), index) == ShopResult::PotionSlotsFull);
    CHECK(run.session().gold() == 1000);
    CHECK_FALSE(shop.offer(index).isSold());
}

TEST_CASE("Shop_RemovalOncePerVisit") {
    RunSetup setup;
    setup.gold = 500;
    infra::RunBundle run = shopRun(setup);
    Shop shop = openShop(run.session());
    CHECK(shop.removeCard(run.session(), 42) == ShopResult::InvalidIndex);
    CHECK(shop.removeCard(run.session(), 9) == ShopResult::Ok);  // the Bash
    CHECK(run.session().gold() == 500 - 75);
    CHECK(run.session().player().deckSize() == 9);
    const std::vector<std::string> ids = deckIds(run.session());
    CHECK(std::count(ids.begin(), ids.end(), "bash") == 0);
    CHECK_FALSE(shop.removalAvailable());
    CHECK(shop.removeCard(run.session(), 0) == ShopResult::RemovalUsed);
    CHECK(run.session().player().deckSize() == 9);
}

TEST_CASE("Shop_RemovalRespectsMinDeckSize") {
    RunSetup setup;
    setup.gold = 500;
    setup.deck.erase(setup.deck.begin() + 5, setup.deck.end());  // == minDeckSize
    infra::RunBundle run = shopRun(setup);
    Shop shop = openShop(run.session());
    CHECK(shop.removeCard(run.session(), 0) == ShopResult::DeckTooSmall);
    CHECK(run.session().player().deckSize() == 5);
    CHECK(run.session().gold() == 500);
    CHECK(shop.removalAvailable());
}

TEST_CASE("Shop_OnlyAtShopNode") {
    infra::RunBundle run = makeRun({});
    Random rng(1);
    CHECK_THROWS_AS(services().shops().generate(run.session(), rng), std::logic_error);
}
