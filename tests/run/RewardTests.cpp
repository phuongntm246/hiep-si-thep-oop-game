#include <set>
#include <stdexcept>

#include "doctest/doctest.h"
#include "game/core/Random.h"
#include "run/RunTestSupport.h"

using namespace game::core;
using namespace game::test;

namespace {

infra::RunBundle wonRunAt(int stage, RunSetup setup = {}) {
    setup.stage = stage;
    infra::RunBundle run = makeRun(setup);
    run.session().recordVictory(1);
    return run;
}

void checkDistinctNonBasic(const CombatReward& reward) {
    const std::set<std::string> unique(reward.cardChoices().begin(), reward.cardChoices().end());
    CHECK(unique.size() == reward.cardChoices().size());
    for (const std::string& id : reward.cardChoices())
        CHECK(services().content().card(id).rarity() != Rarity::Basic);
}

}  // namespace

TEST_CASE("Reward_NormalGoldInRangeAndThreeDistinctNonBasicCards") {
    const RewardRule& rule = services().content().config().reward(NodeType::NormalCombat);
    for (unsigned seed = 0; seed < 40; ++seed) {
        infra::RunBundle run = wonRunAt(1);
        Random rng(seed);
        const CombatReward reward = services().rewards().generate(run.session(), rng);
        CHECK(reward.gold() >= rule.gold().min());
        CHECK(reward.gold() <= rule.gold().max());
        CHECK(reward.cardChoices().size() == 3);
        checkDistinctNonBasic(reward);
        CHECK_FALSE(reward.relicId().has_value());
        CHECK(reward.stageIndex() == 1);
    }
}

TEST_CASE("Reward_EliteHasRareAndUnownedRelic") {
    for (unsigned seed = 0; seed < 40; ++seed) {
        RunSetup setup;
        setup.relics = {"demon_blood", "prep_bag"};
        infra::RunBundle run = wonRunAt(6, setup);
        Random rng(seed);
        const CombatReward reward = services().rewards().generate(run.session(), rng);
        REQUIRE(reward.cardChoices().size() == 3);
        CHECK(services().content().card(reward.cardChoices()[0]).rarity() == Rarity::Rare);
        checkDistinctNonBasic(reward);
        REQUIRE(reward.relicId().has_value());
        CHECK_FALSE(run.session().player().hasRelic(*reward.relicId()));
        CHECK(services().content().hasRelic(*reward.relicId()));
    }
}

// Regression (review-core #1): starter relics are treasure-only, so an elite never drops one, even when the
// player owns no relic and the starter tier makes up most of the unowned pool.
TEST_CASE("Reward_EliteRelicIsNeverStarterTier") {
    const RewardRule& rule = services().content().config().reward(NodeType::EliteCombat);
    for (unsigned seed = 0; seed < 60; ++seed) {
        infra::RunBundle run = wonRunAt(6);
        Random rng(seed);
        const CombatReward reward = services().rewards().generate(run.session(), rng);
        REQUIRE(reward.relicId().has_value());
        const RelicTier tier = services().content().relic(*reward.relicId()).tier();
        CHECK(tier != RelicTier::Starter);
        CHECK(rule.dropsRelicTier(tier));
    }
}

TEST_CASE("Reward_EliteWithOnlyStarterRelicsLeftHasNoRelic") {
    RunSetup setup;
    for (const RelicDefinition* relic : services().content().relics())
        if (relic->tier() != RelicTier::Starter) setup.relics.push_back(relic->id());
    infra::RunBundle run = wonRunAt(6, setup);
    Random rng(1);
    CHECK_FALSE(services().rewards().generate(run.session(), rng).relicId().has_value());
}

TEST_CASE("Reward_EliteWithEveryRelicOwnedHasNoRelic") {
    RunSetup setup;
    for (const RelicDefinition* relic : services().content().relics()) setup.relics.push_back(relic->id());
    infra::RunBundle run = wonRunAt(6, setup);
    Random rng(1);
    CHECK_FALSE(services().rewards().generate(run.session(), rng).relicId().has_value());
}

TEST_CASE("Reward_BossGivesConfiguredGoldAndNoCards") {
    infra::RunBundle run = wonRunAt(10);
    Random rng(3);
    const CombatReward reward = services().rewards().generate(run.session(), rng);
    CHECK(reward.gold() == 100);
    CHECK(reward.cardChoices().empty());
}

TEST_CASE("Reward_RequiresRecordedVictory") {
    infra::RunBundle run = makeRun({});
    Random rng(1);
    CHECK_THROWS_AS(services().rewards().generate(run.session(), rng), std::logic_error);
}

TEST_CASE("Reward_SkipCardStillGrantsGold") {
    infra::RunBundle run = wonRunAt(1);
    Random rng(5);
    CombatReward reward = services().rewards().generate(run.session(), rng);
    services().rewards().claim(run.session(), reward, std::nullopt);
    CHECK(run.session().gold() == 99 + reward.gold());
    CHECK(run.session().player().deckSize() == 10);
    CHECK(reward.isClaimed());
    run.session().completeCurrentStage();
    CHECK(run.session().currentStage() == 2);
}

TEST_CASE("Reward_ChosenCardIsAddedNotUpgraded") {
    infra::RunBundle run = wonRunAt(1);
    Random rng(8);
    CombatReward reward = services().rewards().generate(run.session(), rng);
    const std::string picked = reward.cardChoices()[1];
    services().rewards().claim(run.session(), reward, 1);
    REQUIRE(run.session().player().deckSize() == 11);
    CHECK(run.session().player().cardAt(10).id() == picked);
    CHECK_FALSE(run.session().player().cardAt(10).isUpgraded());
}

TEST_CASE("Reward_ClaimRejectsBadIndexAndSecondClaim") {
    infra::RunBundle run = wonRunAt(1);
    Random rng(2);
    CombatReward reward = services().rewards().generate(run.session(), rng);
    CHECK_THROWS_AS(services().rewards().claim(run.session(), reward, 3), std::out_of_range);
    CHECK(run.session().gold() == 99);  // nothing granted by the rejected claim
    services().rewards().claim(run.session(), reward, 0);
    CHECK_THROWS_AS(services().rewards().claim(run.session(), reward, 0), std::logic_error);
    CHECK(run.session().player().deckSize() == 11);
}

TEST_CASE("Reward_EliteClaimAddsRelic") {
    infra::RunBundle run = wonRunAt(6);
    Random rng(4);
    CombatReward reward = services().rewards().generate(run.session(), rng);
    REQUIRE(reward.relicId().has_value());
    services().rewards().claim(run.session(), reward, std::nullopt);
    CHECK(run.session().player().hasRelic(*reward.relicId()));
}

TEST_CASE("Reward_SameSeedSameReward") {
    infra::RunBundle a = wonRunAt(6);
    infra::RunBundle b = wonRunAt(6);
    Random rngA(a.session().stageSeed(6));
    Random rngB(b.session().stageSeed(6));
    const CombatReward ra = services().rewards().generate(a.session(), rngA);
    const CombatReward rb = services().rewards().generate(b.session(), rngB);
    CHECK(ra.gold() == rb.gold());
    CHECK(ra.cardChoices() == rb.cardChoices());
    CHECK(ra.relicId() == rb.relicId());
}

TEST_CASE("Reward_EliteKillUpdatesStats") {
    RunSetup setup;
    setup.stage = 6;
    setup.stats = RunStats(4, 0, false);
    infra::RunBundle run = makeRun(setup);
    run.session().recordVictory(1);
    CHECK(run.session().stats().enemiesKilled() == 5);
    CHECK(run.session().stats().elitesKilled() == 1);
    CHECK_FALSE(run.session().stats().bossDefeated());
}
