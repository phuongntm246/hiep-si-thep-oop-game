#include <algorithm>
#include <cstdint>
#include <set>
#include <stdexcept>

#include "doctest/doctest.h"
#include "run/RunTestSupport.h"

using namespace game::core;
using namespace game::test;

TEST_CASE("NewRun_HasSpecStartingState") {
    infra::RunBundle run = services().runs().newRun(7);
    const RunSession& session = run.session();

    CHECK(session.currentStage() == 1);
    CHECK(session.stageCount() == 10);
    CHECK(session.currentHp() == 80);
    CHECK(session.maxHp() == 80);
    CHECK(session.gold() == 99);
    CHECK(session.player().maxEnergy() == 3);
    CHECK(session.player().name() == "Hiệp Sĩ Thép");
    CHECK(session.player().potionSlots() == 3);
    CHECK(potionIds(session.player()) == std::vector<std::string>{"health_potion"});
    CHECK(session.player().relicCount() == 0);

    const std::vector<std::string> ids = deckIds(session);
    REQUIRE(ids.size() == 10);
    CHECK(std::count(ids.begin(), ids.end(), "strike") == 5);
    CHECK(std::count(ids.begin(), ids.end(), "defend") == 4);
    CHECK(std::count(ids.begin(), ids.end(), "bash") == 1);
    for (std::size_t i = 0; i < session.player().deckSize(); ++i) CHECK_FALSE(session.player().cardAt(i).isUpgraded());
    CHECK(session.status() == RunStatus::InProgress);
    CHECK(session.floorsCleared() == 0);
}

TEST_CASE("Map_OnlyCurrentStageAvailable") {
    infra::RunBundle run = makeRun({});
    RunSession& session = run.session();
    session.recordVictory(1);
    session.completeCurrentStage();

    CHECK(session.node(1).stateFor(session.currentStage()) == NodeState::Completed);
    CHECK(session.node(2).stateFor(session.currentStage()) == NodeState::Available);
    for (int i = 3; i <= 10; ++i) CHECK(session.node(i).stateFor(session.currentStage()) == NodeState::Locked);
    CHECK(session.canEnter(2) == EnterResult::Ok);
}

TEST_CASE("Map_EnterLockedOrCompletedRejected") {
    RunSetup setup;
    setup.stage = 4;
    infra::RunBundle run = makeRun(setup);
    RunSession& session = run.session();

    CHECK(session.canEnter(4) == EnterResult::Ok);
    CHECK(session.canEnter(3) == EnterResult::AlreadyCompleted);
    CHECK(session.canEnter(1) == EnterResult::AlreadyCompleted);
    CHECK(session.canEnter(5) == EnterResult::Locked);
    CHECK(session.canEnter(10) == EnterResult::Locked);
    CHECK(session.canEnter(0) == EnterResult::Locked);
    CHECK(session.canEnter(11) == EnterResult::Locked);

    session.recordDefeat(0);
    CHECK(session.canEnter(4) == EnterResult::RunOver);
}

TEST_CASE("Complete_AdvancesAndMarksNode") {
    infra::RunBundle run = makeRun({});
    RunSession& session = run.session();

    CHECK_THROWS_AS(session.completeCurrentStage(), std::logic_error);  // combat node needs a won battle first
    session.recordVictory(1);
    session.completeCurrentStage();
    CHECK(session.currentStage() == 2);
    CHECK(session.node(1).isCompleted());
    CHECK_FALSE(session.node(2).isCompleted());
    CHECK(session.floorsCleared() == 1);
    CHECK_FALSE(session.victoryRecorded());
}

TEST_CASE("Complete_NonCombatNodeNeedsNoVictory") {
    RunSetup setup;
    setup.stage = 5;  // Rest Site
    infra::RunBundle run = makeRun(setup);
    CHECK_THROWS_AS(run.session().recordVictory(0), std::logic_error);
    run.session().completeCurrentStage();
    CHECK(run.session().currentStage() == 6);
}

TEST_CASE("CompleteLastStage_SetsWon") {
    RunSetup setup;
    setup.stage = 10;
    infra::RunBundle run = makeRun(setup);
    RunSession& session = run.session();

    session.recordVictory(1);
    CHECK(session.stats().bossDefeated());
    CHECK(session.status() == RunStatus::InProgress);
    session.completeCurrentStage();
    CHECK(session.status() == RunStatus::Won);
    CHECK(session.isFinished());
    CHECK(session.floorsCleared() == 10);
    CHECK_THROWS_AS(session.completeCurrentStage(), std::logic_error);
    CHECK_THROWS_AS(session.toSnapshot(), std::logic_error);
}

TEST_CASE("RecordDefeat_EndsRunAndCountsKills") {
    RunSetup setup;
    setup.stage = 4;
    infra::RunBundle run = makeRun(setup);
    RunSession& session = run.session();
    session.recordDefeat(1);
    CHECK(session.status() == RunStatus::Lost);
    CHECK(session.stats().enemiesKilled() == 1);
    CHECK_THROWS_AS(session.recordVictory(1), std::logic_error);
}

TEST_CASE("Restore_CompletesEarlierNodesOnly") {
    RunSetup setup;
    setup.stage = 7;
    infra::RunBundle run = makeRun(setup);
    for (int i = 1; i <= 10; ++i) CHECK(run.session().node(i).isCompleted() == (i < 7));
    CHECK(run.session().floorsCleared() == 6);
}

TEST_CASE("StageSeed_DiffersPerStageAndIsStable") {
    infra::RunBundle a = services().runs().newRun(99);
    infra::RunBundle b = services().runs().newRun(99);
    std::set<std::uint32_t> seeds;
    for (int i = 1; i <= 10; ++i) {
        seeds.insert(a.session().stageSeed(i));
        CHECK(a.session().stageSeed(i) == b.session().stageSeed(i));
    }
    CHECK(seeds.size() == 10);
    CHECK(services().runs().newRun(100).session().stageSeed(1) != a.session().stageSeed(1));
}

TEST_CASE("Snapshot_DescribesPlayerAndProgress") {
    RunSetup setup;
    setup.stage = 3;
    setup.hp = 50;
    setup.gold = 140;
    setup.relics = {"demon_blood"};
    setup.stats = RunStats(2, 0, false);
    infra::RunBundle run = makeRun(setup);
    run.session().upgradeCard(9);

    const RunSnapshot snap = run.session().toSnapshot();
    CHECK(snap.seed() == setup.seed);
    CHECK(snap.currentStage() == 3);
    CHECK(snap.currentHp() == 50);
    CHECK(snap.gold() == 140);
    REQUIRE(snap.deck().size() == 10);
    CHECK(snap.deck()[9].cardId() == "bash");
    CHECK(snap.deck()[9].upgraded());
    CHECK_FALSE(snap.deck()[0].upgraded());
    CHECK(snap.relicIds() == std::vector<std::string>{"demon_blood"});
    CHECK(snap.potionIds() == std::vector<std::string>{"health_potion"});
    CHECK(snap.stats().enemiesKilled() == 2);
}

TEST_CASE("Score_FormulaMatchesConfig") {
    RunSetup setup;
    setup.stage = 10;
    setup.stats = RunStats(5, 1, false);
    infra::RunBundle run = makeRun(setup);
    RunSession& session = run.session();
    session.recordVictory(1);
    session.completeCurrentStage();

    const ScoreRules& rules = services().content().config().score();
    const RunSummary summary = services().score().summarize(session);
    CHECK(summary.floorsCleared() == 10);
    CHECK(summary.enemiesKilled() == 6);
    CHECK(summary.elitesKilled() == 1);
    CHECK(summary.won());
    CHECK(summary.bossDefeated());
    CHECK(summary.score() == rules.perFloor() * 10 + rules.perEnemy() * 6 + rules.perElite() * 1 + rules.bossBonus());
    CHECK(summary.score() == 1000 + 120 + 50 + 500);  // config.json values
    CHECK(summary.deckTitles().size() == 10);
    CHECK(summary.deckTitles().front() == "Strike");
}

TEST_CASE("Score_DefeatSummaryHasNoBossBonus") {
    RunSetup setup;
    setup.stage = 4;
    setup.stats = RunStats(2, 0, false);
    infra::RunBundle run = makeRun(setup);
    run.session().upgradeCard(0);
    run.session().recordDefeat(1);

    const RunSummary summary = services().score().summarize(run.session());
    CHECK_FALSE(summary.won());
    CHECK(summary.floorsCleared() == 3);
    CHECK(summary.enemiesKilled() == 3);
    CHECK(summary.score() == 300 + 60);
    CHECK(summary.deckTitles().front() == "Strike+");
}
