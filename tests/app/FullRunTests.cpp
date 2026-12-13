// End-to-end runs, headless: the real data files, the real SceneManager and controllers, driven by scripted
// players through the same input the raylib scenes forward (see tests/support/HeadlessGame.h).

#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "doctest/doctest.h"
#include "game/core/Card.h"
#include "game/core/Player.h"
#include "game/core/Potion.h"
#include "game/core/Relic.h"
#include "run/RunTestSupport.h"
#include "support/GreedyBot.h"

using namespace game;
using namespace game::test;
using app::SceneId;

namespace {

constexpr std::uint32_t kWinningSeed = 1;  // tools/balance_sim lists the seeds the greedy bot wins
constexpr float kFrame = 1.0f / 30.0f;     // shorter than every HUD animation: each one is seen at least once

// Everything a run carries between stages (what save.json must hold).
struct RunState {
    int stage = 0;
    int hp = 0;
    int maxHp = 0;
    int gold = 0;
    std::vector<std::pair<std::string, bool>> deck;  // id, upgraded; master-deck order
    std::vector<std::string> relics;
    std::vector<std::string> potionSlots;  // "" = empty slot
    int kills = 0;
    int eliteKills = 0;
};

RunState capture(const core::RunSession& session) {
    RunState state;
    const core::Player& player = session.player();
    state.stage = session.currentStage();
    state.hp = session.currentHp();
    state.maxHp = session.maxHp();
    state.gold = session.gold();
    for (std::size_t i = 0; i < player.deckSize(); ++i)
        state.deck.emplace_back(player.cardAt(i).id(), player.cardAt(i).isUpgraded());
    for (std::size_t i = 0; i < player.relicCount(); ++i) state.relics.push_back(player.relicAt(i).id());
    for (std::size_t slot = 0; slot < static_cast<std::size_t>(player.potionSlots()); ++slot) {
        const core::Potion* potion = player.potionAt(slot);
        state.potionSlots.push_back(potion != nullptr ? potion->id() : std::string());
    }
    state.kills = session.stats().enemiesKilled();
    state.eliteKills = session.stats().elitesKilled();
    return state;
}

void checkSame(const RunState& actual, const RunState& expected) {
    CHECK(actual.stage == expected.stage);
    CHECK(actual.hp == expected.hp);
    CHECK(actual.maxHp == expected.maxHp);
    CHECK(actual.gold == expected.gold);
    CHECK(actual.deck == expected.deck);
    CHECK(actual.relics == expected.relics);
    CHECK(actual.potionSlots == expected.potionSlots);
    CHECK(actual.kills == expected.kills);
    CHECK(actual.eliteKills == expected.eliteKills);
}

// The auto-save on disk describes the session exactly.
void checkSaveMatches(const infra::SaveManager& saves, const core::RunSession& session) {
    const auto snapshot = saves.readSnapshot();
    REQUIRE(snapshot);
    const RunState state = capture(session);
    CHECK(snapshot->currentStage() == state.stage);
    CHECK(snapshot->currentHp() == state.hp);
    CHECK(snapshot->maxHp() == state.maxHp);
    CHECK(snapshot->gold() == state.gold);
    REQUIRE(snapshot->deck().size() == state.deck.size());
    for (std::size_t i = 0; i < state.deck.size(); ++i) {
        CHECK(snapshot->deck()[i].cardId() == state.deck[i].first);
        CHECK(snapshot->deck()[i].upgraded() == state.deck[i].second);
    }
    CHECK(snapshot->relicIds() == state.relics);
    std::vector<std::string> belt = state.potionSlots;  // the save lists the slots up to the last held potion
    while (!belt.empty() && belt.back().empty()) belt.pop_back();
    CHECK(snapshot->potionIds() == belt);
    CHECK(snapshot->stats().enemiesKilled() == state.kills);
    CHECK(snapshot->seed() == session.seed());
}

auto atMapOfStage(sim::HeadlessGame& game, int stage) {
    return [&game, stage] {
        return game.current() == SceneId::Map && game.run().has() && game.run().session().currentStage() == stage;
    };
}

void checkSameSummary(const core::RunSummary& actual, const core::RunSummary& expected) {
    CHECK(actual.won() == expected.won());
    CHECK(actual.floorsCleared() == expected.floorsCleared());
    CHECK(actual.enemiesKilled() == expected.enemiesKilled());
    CHECK(actual.elitesKilled() == expected.elitesKilled());
    CHECK(actual.bossDefeated() == expected.bossDefeated());
    CHECK(actual.score() == expected.score());
    CHECK(actual.deckTitles() == expected.deckTitles());
}

core::RunSummary uninterruptedSummary(std::uint32_t seed) {
    TempDir dir;
    sim::GreedyBot bot(services().content());
    sim::HeadlessGame game(services(), dataDir(), dir.path(), seed, bot, kFrame);
    REQUIRE(game.playRun());
    return *game.log().summary;
}

}  // namespace

TEST_CASE("FullRun_GreedyBotWinsWithSeed_1") {
    TempDir dir;
    sim::GreedyBot bot(services().content());
    sim::HeadlessGame game(services(), dataDir(), dir.path(), kWinningSeed, bot, kFrame);

    // Every return to the map follows an auto-save of the finished stage (spec §4.3).
    std::vector<RunState> atMap;
    game.nav().listener = [&](const sim::NavCall& call) {
        if (call.op != "replace" || call.id != SceneId::Map) return;
        checkSaveMatches(game.saves(), game.run().session());
        atMap.push_back(capture(game.run().session()));
    };
    REQUIRE(game.playRun());
    const sim::RunLog& log = game.log();

    // Stages in order, each in its scene (UC02 step 4).
    const std::vector<std::pair<int, SceneId>> expectedNodes{
        {1, SceneId::Battle}, {2, SceneId::Battle},   {3, SceneId::Event}, {4, SceneId::Battle},
        {5, SceneId::RestSite}, {6, SceneId::Battle}, {7, SceneId::Shop},  {8, SceneId::Battle},
        {9, SceneId::RestSite}, {10, SceneId::Battle}};
    CHECK(log.nodeScenes == expectedNodes);
    const std::vector<SceneId> expectedScenes{
        SceneId::MainMenu, SceneId::Map,      SceneId::Battle, SceneId::Result, SceneId::Map,    SceneId::Battle,
        SceneId::Result,   SceneId::Map,      SceneId::Event,  SceneId::Map,    SceneId::Battle, SceneId::Result,
        SceneId::Map,      SceneId::RestSite, SceneId::Map,    SceneId::Battle, SceneId::Result, SceneId::Map,
        SceneId::Shop,     SceneId::Map,      SceneId::Battle, SceneId::Result, SceneId::Map,    SceneId::RestSite,
        SceneId::Map,      SceneId::Battle,   SceneId::Result, SceneId::Result, SceneId::MainMenu};
    CHECK(log.entered == expectedScenes);
    CHECK(log.rejectedCommands == 0);  // the bot only sends legal commands

    // One auto-save per map visit: the new run, then after stages 1..9.
    REQUIRE(atMap.size() == 10);
    for (std::size_t i = 0; i < atMap.size(); ++i) CHECK(atMap[i].stage == static_cast<int>(i) + 1);
    CHECK(atMap[0].hp == 80);
    CHECK(atMap[0].gold == 99);
    CHECK(atMap[0].deck.size() == 10);
    CHECK(atMap[1].deck.size() == 11);  // reward card after stage 1 (UC06)
    CHECK(atMap[1].gold > atMap[0].gold);
    CHECK(atMap[3].relics.size() == atMap[2].relics.size() + 1);  // treasure relic (UC08)
    CHECK(atMap[6].relics.size() == atMap[5].relics.size() + 1);  // elite relic (UC06)
    CHECK(atMap[6].eliteKills == 1);

    CHECK(log.bossPhase2);  // UC05 <<extend>>: the boss changed phase at <= 75 HP

    // Result screen: victory summary; the finished run leaves nothing to continue.
    REQUIRE(log.summary);
    const core::RunSummary& summary = *log.summary;
    CHECK(log.finalStatus == core::RunStatus::Won);
    CHECK(summary.won());
    CHECK(summary.floorsCleared() == 10);
    CHECK(summary.enemiesKilled() == 7);  // slime, cultist, 2 goblins, knight, mage, boss
    CHECK(summary.elitesKilled() == 1);
    CHECK(summary.bossDefeated());
    const core::ScoreRules& score = services().content().config().score();
    CHECK(summary.score() ==
          10 * score.perFloor() + 7 * score.perEnemy() + 1 * score.perElite() + score.bossBonus());
    CHECK(summary.deckTitles().size() == atMap.back().deck.size());  // the boss gives no card
    CHECK(game.saves().probe().status == infra::SaveStatus::Missing);
    CHECK_FALSE(game.run().has());
}

TEST_CASE("FullRun_ContinueMidRunRestoresExactState") {
    TempDir dir;
    sim::GreedyBot bot(services().content());
    std::optional<sim::HeadlessGame> game;

    // Play to the map of stage 5, then quit (every app object is destroyed).
    game.emplace(services(), dataDir(), dir.path(), kWinningSeed, bot, kFrame);
    REQUIRE(game->runUntil(atMapOfStage(*game, 5)));
    const RunState atFive = capture(game->run().session());
    CHECK(atFive.relics.size() == 1);  // the treasure relic is part of what must come back
    game.reset();

    // Restart: another seed for "new run" proves the state comes from save.json.
    game.emplace(services(), dataDir(), dir.path(), kWinningSeed + 1000, bot, kFrame);
    REQUIRE(game->runUntil([&] { return game->current() == SceneId::Map; }));
    CHECK(game->log().entered == std::vector<SceneId>{SceneId::MainMenu, SceneId::Map});
    REQUIRE(game->run().has());
    checkSame(capture(game->run().session()), atFive);
    CHECK(game->run().session().seed() == kWinningSeed);
    CHECK(game->run().session().node(4).isCompleted());
    CHECK_FALSE(game->run().session().node(5).isCompleted());

    // Again before the boss: smithed cards, shop purchases and a second relic must survive too.
    REQUIRE(game->runUntil(atMapOfStage(*game, 10)));
    const RunState atTen = capture(game->run().session());
    bool anyUpgraded = false;
    for (const auto& card : atTen.deck) anyUpgraded = anyUpgraded || card.second;
    CHECK(anyUpgraded);
    game.reset();

    game.emplace(services(), dataDir(), dir.path(), kWinningSeed + 2000, bot, kFrame);
    REQUIRE(game->runUntil([&] { return game->current() == SceneId::Map; }));
    REQUIRE(game->run().has());
    checkSame(capture(game->run().session()), atTen);

    // A continued run plays out exactly like the uninterrupted one (battles are seeded per stage).
    REQUIRE(game->playRun());
    checkSameSummary(*game->log().summary, uninterruptedSummary(kWinningSeed));
}

TEST_CASE("FullRun_DefeatErasesSaveAndShowsSummary") {
    TempDir dir;
    sim::PassiveBot bot(services().content());
    sim::HeadlessGame game(services(), dataDir(), dir.path(), kWinningSeed, bot, kFrame);
    std::vector<infra::SaveStatus> saveWhen;  // save.json status as each scene is requested
    game.nav().listener = [&](const sim::NavCall&) { saveWhen.push_back(game.saves().probe().status); };

    REQUIRE(game.playRun());
    const sim::RunLog& log = game.log();
    CHECK(log.entered ==
          std::vector<SceneId>{SceneId::MainMenu, SceneId::Map, SceneId::Battle, SceneId::Result, SceneId::MainMenu});
    // Map and Battle open with a valid auto-save; the defeat erases it before Result opens.
    CHECK(saveWhen == std::vector<infra::SaveStatus>{infra::SaveStatus::Valid, infra::SaveStatus::Valid,
                                                     infra::SaveStatus::Missing, infra::SaveStatus::Missing});

    REQUIRE(log.summary);
    CHECK(log.finalStatus == core::RunStatus::Lost);
    CHECK(log.finalStage == 1);
    const core::RunSummary& summary = *log.summary;
    CHECK_FALSE(summary.won());
    CHECK(summary.floorsCleared() == 0);
    CHECK(summary.enemiesKilled() == 0);
    CHECK_FALSE(summary.bossDefeated());
    CHECK(summary.score() == 0);
    CHECK(summary.deckTitles().size() == 10);
    CHECK_FALSE(game.run().has());
    CHECK(game.saves().probe().status == infra::SaveStatus::Missing);  // Continue stays disabled
}

namespace {

// Before each real choice on the map, clicks a locked node and every completed node (UC02 exception flow).
class MapProbingBot final : public sim::GreedyBot {
public:
    using GreedyBot::GreedyBot;
    const sim::RunLog* log = nullptr;
    int probedVisits = 0;

    void onMap(app::MapController& map) override {
        const int stage = map.session().currentStage();
        const std::size_t calls = log->calls.size();
        if (stage < map.session().stageCount()) CHECK(map.select(stage + 1) == core::EnterResult::Locked);
        for (int done = 1; done < stage; ++done) CHECK(map.select(done) == core::EnterResult::AlreadyCompleted);
        CHECK(log->calls.size() == calls);  // rejected clicks keep the map open
        CHECK(map.session().currentStage() == stage);
        ++probedVisits;
        GreedyBot::onMap(map);
    }
};

// In the shop, first tries an item it cannot afford (UC08 exception flow), then shops as usual.
class ShopProbingBot final : public sim::GreedyBot {
public:
    using GreedyBot::GreedyBot;
    bool probed = false;

    void onShop(app::ShopController& shop) override {
        while (!probed && buyCheapestAffordable(shop)) {}
        if (!probed && shop.removalAvailable() && shop.gold() < shop.removalPrice()) {
            const RunState before = capture(shop.session());
            CHECK(shop.removeCard(0) == core::ShopResult::NotEnoughGold);
            checkUnchanged(shop, before);
        }
        GreedyBot::onShop(shop);
    }

private:
    // Probes the first unsold offer priced above the gold; otherwise buys the cheapest affordable one.
    // False once neither is possible.
    bool buyCheapestAffordable(app::ShopController& shop) {
        std::optional<std::size_t> cheapest;
        for (std::size_t i = 0; i < shop.offerCount(); ++i) {
            const core::ShopOffer& offer = shop.offer(i);
            if (offer.isSold() || tried_.count(i) != 0) continue;
            if (offer.price() > shop.gold()) {
                const RunState before = capture(shop.session());
                CHECK(shop.buy(i) == core::ShopResult::NotEnoughGold);
                CHECK_FALSE(shop.offer(i).isSold());
                checkUnchanged(shop, before);
                probed = true;
                return false;
            }
            if (!cheapest || offer.price() < shop.offer(*cheapest).price()) cheapest = i;
        }
        if (!cheapest) return false;
        tried_.insert(*cheapest);  // a full potion belt refuses it; never retry
        shop.buy(*cheapest);
        return true;
    }

    void checkUnchanged(const app::ShopController& shop, const RunState& before) {
        CHECK(shop.message() == "Không đủ Vàng");
        checkSame(capture(shop.session()), before);
    }

    std::set<std::size_t> tried_;
};

}  // namespace

TEST_CASE("FullRun_MapRejectsLockedAndCompletedNodesDuringRun") {
    TempDir dir;
    MapProbingBot bot(services().content());
    sim::HeadlessGame game(services(), dataDir(), dir.path(), kWinningSeed, bot, kFrame);
    bot.log = &game.log();
    REQUIRE(game.playRun());
    CHECK(bot.probedVisits == 10);
    CHECK(game.log().finalStatus == core::RunStatus::Won);  // the rejected clicks changed nothing
}

TEST_CASE("FullRun_ShopRejectsPurchaseWithoutEnoughGold") {
    TempDir dir;
    ShopProbingBot bot(services().content());
    sim::HeadlessGame game(services(), dataDir(), dir.path(), kWinningSeed, bot, kFrame);
    std::optional<int> goldAfterShop;
    game.nav().listener = [&](const sim::NavCall& call) {
        if (call.op == "replace" && call.id == SceneId::Map && call.stage == 8) {
            checkSaveMatches(game.saves(), game.run().session());
            goldAfterShop = game.run().session().gold();
        }
    };
    REQUIRE(game.runUntil(atMapOfStage(game, 8)));
    CHECK(bot.probed);
    REQUIRE(goldAfterShop);
    CHECK(game.saves().readSnapshot()->gold() == *goldAfterShop);
}
