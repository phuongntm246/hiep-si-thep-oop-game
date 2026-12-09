#include <stdexcept>

#include "doctest/doctest.h"
#include "game/core/Random.h"
#include "run/RunTestSupport.h"

using namespace game::core;
using namespace game::test;

namespace {

infra::RunBundle treasureRun(RunSetup setup = {}) {
    setup.stage = 3;
    return makeRun(setup);
}

TreasureEvent openChest(const RunSession& session, unsigned seed = 21) {
    Random rng(seed);
    return services().treasures().generate(session, rng);
}

const RelicOption* relicOption(const TreasureEvent& event) {
    for (const auto& option : event.options())
        if (const auto* relic = dynamic_cast<const RelicOption*>(option.get())) return relic;
    return nullptr;
}

}  // namespace

TEST_CASE("Treasure_OffersOneStarterRelicAndGoldUpFront") {
    for (unsigned seed = 0; seed < 20; ++seed) {
        infra::RunBundle run = treasureRun();
        const TreasureEvent event = openChest(run.session(), seed);
        REQUIRE(event.options().size() == 2);
        const RelicOption* relic = relicOption(event);
        REQUIRE(relic != nullptr);
        CHECK(services().content().relic(relic->relicId()).tier() == RelicTier::Starter);
        CHECK(relic->label() == "Nhận Di vật: " + services().content().relic(relic->relicId()).name());
        CHECK_FALSE(relic->description().empty());
        CHECK(event.options()[1]->label() == "Nhận 50 Vàng");
        CHECK_FALSE(event.isDone());
    }
}

TEST_CASE("Treasure_GoldOptionAdds50") {
    infra::RunBundle run = treasureRun();
    TreasureEvent event = openChest(run.session());
    CHECK(event.choose(run.session(), 1));
    CHECK(run.session().gold() == 99 + 50);
    CHECK(run.session().player().relicCount() == 0);
    CHECK(event.isDone());
    CHECK(event.chosenIndex() == std::optional<std::size_t>(1));
}

TEST_CASE("Treasure_RelicOptionAddsNamedStarterRelic") {
    infra::RunBundle run = treasureRun();
    TreasureEvent event = openChest(run.session());
    const RelicOption* relic = relicOption(event);
    REQUIRE(relic != nullptr);
    const std::string id = relic->relicId();
    CHECK(event.choose(run.session(), 0));
    CHECK(run.session().player().hasRelic(id));
    CHECK(run.session().gold() == 99);
}

TEST_CASE("Treasure_ChooseTwiceRejected") {
    infra::RunBundle run = treasureRun();
    TreasureEvent event = openChest(run.session());
    CHECK_FALSE(event.choose(run.session(), 5));
    CHECK_FALSE(event.isDone());
    CHECK(event.choose(run.session(), 1));
    CHECK_FALSE(event.choose(run.session(), 1));
    CHECK_FALSE(event.choose(run.session(), 0));
    CHECK(run.session().gold() == 149);
    CHECK(run.session().player().relicCount() == 0);
}

TEST_CASE("Treasure_RelicOptionOmittedWhenEveryStarterOwned") {
    RunSetup setup;
    setup.relics = {"demon_blood", "strength_charm", "iron_anchor"};
    infra::RunBundle run = treasureRun(setup);
    const TreasureEvent event = openChest(run.session());
    REQUIRE(event.options().size() == 1);
    CHECK(relicOption(event) == nullptr);
}

TEST_CASE("Treasure_SameStageSeedSameRelic") {
    infra::RunBundle a = treasureRun();
    infra::RunBundle b = treasureRun();
    const TreasureEvent ea = openChest(a.session(), a.session().stageSeed(3));
    const TreasureEvent eb = openChest(b.session(), b.session().stageSeed(3));
    CHECK(relicOption(ea)->relicId() == relicOption(eb)->relicId());
}

TEST_CASE("Treasure_OnlyAtEventNode") {
    infra::RunBundle run = makeRun({});
    Random rng(1);
    CHECK_THROWS_AS(services().treasures().generate(run.session(), rng), std::logic_error);
}
