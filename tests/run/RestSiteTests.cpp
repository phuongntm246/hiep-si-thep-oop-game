#include <stdexcept>

#include "doctest/doctest.h"
#include "game/core/run/RestSiteVisit.h"
#include "run/RunTestSupport.h"

using namespace game::core;
using namespace game::test;

namespace {

infra::RunBundle restRun(int hp, std::vector<DeckEntry> deck = starterDeck()) {
    RunSetup setup;
    setup.stage = 5;
    setup.hp = hp;
    setup.deck = std::move(deck);
    return makeRun(setup);
}

int healPercent() { return services().content().config().restHealPercent(); }

}  // namespace

TEST_CASE("Rest_Heals30PercentFloor") {
    infra::RunBundle run = restRun(40);
    RestSiteVisit visit(run.session(), healPercent());
    CHECK(visit.healAmount() == 24);  // floor(80 * 30 / 100)
    CHECK(visit.rest() == RestResult::Ok);
    CHECK(run.session().currentHp() == 64);
    CHECK(visit.isDone());
}

TEST_CASE("Rest_CappedAtMaxHp") {
    infra::RunBundle run = restRun(70);
    RestSiteVisit visit(run.session(), healPercent());
    CHECK(visit.healAmount() == 10);
    visit.rest();
    CHECK(run.session().currentHp() == 80);
}

TEST_CASE("Rest_AtFullHpAllowedAndHealsZero") {
    infra::RunBundle run = restRun(80);
    RestSiteVisit visit(run.session(), healPercent());
    CHECK(visit.healAmount() == 0);
    CHECK(visit.rest() == RestResult::Ok);
    CHECK(run.session().currentHp() == 80);
}

TEST_CASE("Smith_UpgradesOnlyChosenEntry") {
    infra::RunBundle run = restRun(50);
    RestSiteVisit visit(run.session(), healPercent());
    CHECK(visit.canSmith());
    CHECK(visit.upgradableIndices().size() == 10);
    CHECK(visit.smith(9) == RestResult::Ok);
    const Player& player = run.session().player();
    for (std::size_t i = 0; i < player.deckSize(); ++i) CHECK(player.cardAt(i).isUpgraded() == (i == 9));
    CHECK(player.cardAt(9).title() == "Bash+");
    CHECK(player.cardAt(9).description() == "Gây 10 sát thương. Gây 3 Dễ tổn thương.");
    CHECK(run.session().currentHp() == 50);  // smithing does not heal
}

TEST_CASE("Smith_RejectsAlreadyUpgradedOrOutOfRangeIndex") {
    std::vector<DeckEntry> deck = starterDeck();
    deck[0] = DeckEntry("strike", true);
    infra::RunBundle run = restRun(50, deck);
    RestSiteVisit visit(run.session(), healPercent());
    CHECK(visit.upgradableIndices().size() == 9);
    CHECK(visit.smith(0) == RestResult::InvalidIndex);
    CHECK(visit.smith(42) == RestResult::InvalidIndex);
    CHECK_FALSE(visit.isDone());
    CHECK(visit.smith(1) == RestResult::Ok);
}

TEST_CASE("Smith_DisabledWhenAllUpgraded") {
    std::vector<DeckEntry> deck;
    for (int i = 0; i < 5; ++i) deck.emplace_back("strike", true);
    infra::RunBundle run = restRun(50, deck);
    RestSiteVisit visit(run.session(), healPercent());
    CHECK_FALSE(visit.canSmith());
    CHECK(visit.upgradableIndices().empty());
    CHECK(visit.smith(0) == RestResult::NothingToUpgrade);
    CHECK(visit.rest() == RestResult::Ok);
}

TEST_CASE("Rest_SecondActionRejected") {
    infra::RunBundle run = restRun(40);
    RestSiteVisit visit(run.session(), healPercent());
    CHECK(visit.rest() == RestResult::Ok);
    CHECK(visit.rest() == RestResult::AlreadyActed);
    CHECK(visit.smith(0) == RestResult::AlreadyActed);
    CHECK_FALSE(visit.canSmith());
    CHECK(run.session().currentHp() == 64);
    CHECK_FALSE(run.session().player().cardAt(0).isUpgraded());
}

TEST_CASE("Rest_OnlyAtRestSiteNode") {
    infra::RunBundle run = makeRun({});
    CHECK_THROWS_AS(RestSiteVisit(run.session(), healPercent()), std::logic_error);
}
