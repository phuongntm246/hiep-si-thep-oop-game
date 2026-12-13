// Property test: a player that picks random commands (legal or not) climbs with the shipped data. After every
// command the battle must still satisfy the rules' invariants, and every stage transition must round-trip
// through a snapshot. Seeds are fixed, so a failure is reproducible.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "doctest/doctest.h"
#include "game/core/CombatEngine.h"
#include "game/core/Commands.h"
#include "game/core/Enemy.h"
#include "game/core/Player.h"
#include "game/core/Random.h"
#include "game/core/run/RestSiteVisit.h"
#include "run/RunTestSupport.h"

using namespace game;
using namespace game::test;
using core::CommandResult;
using core::Pile;

namespace {

constexpr std::uint32_t kSeeds = 60;
constexpr int kMaxCommandsPerBattle = 4000;

// What a rejected command must leave untouched.
struct BattleState {
    int hp;
    int block;
    int energy;
    std::size_t hand;
    std::size_t draw;
    std::size_t discard;
    std::size_t exhaust;
    std::vector<int> enemyHp;
    std::vector<std::string> potions;

    bool operator==(const BattleState& o) const {
        return hp == o.hp && block == o.block && energy == o.energy && hand == o.hand && draw == o.draw &&
               discard == o.discard && exhaust == o.exhaust && enemyHp == o.enemyHp && potions == o.potions;
    }
};

BattleState capture(const core::CombatEngine& engine) {
    const core::Player& player = engine.player();
    BattleState state{player.currentHp(),
                      player.block(),
                      player.currentEnergy(),
                      engine.deck().size(Pile::Hand),
                      engine.deck().size(Pile::Draw),
                      engine.deck().size(Pile::Discard),
                      engine.deck().size(Pile::Exhaust),
                      {},
                      potionIds(player)};
    for (std::size_t i = 0; i < engine.enemyCount(); ++i) state.enemyHp.push_back(engine.enemy(i).currentHp());
    return state;
}

void checkInvariants(const core::CombatEngine& engine) {
    const core::Player& player = engine.player();
    const core::DeckManager& deck = engine.deck();
    CHECK(deck.size(Pile::Draw) + deck.size(Pile::Hand) + deck.size(Pile::Discard) + deck.size(Pile::Exhaust) ==
          deck.masterSize());
    CHECK(deck.size(Pile::Hand) <= static_cast<std::size_t>(engine.rules().maxHandSize()));
    CHECK(player.currentHp() >= 0);
    CHECK(player.currentHp() <= player.maxHp());
    CHECK(player.currentEnergy() >= 0);
    CHECK(player.block() >= 0);
    for (std::size_t i = 0; i < engine.enemyCount(); ++i) {
        CHECK(engine.enemy(i).currentHp() >= 0);
        CHECK(engine.enemy(i).currentHp() <= engine.enemy(i).maxHp());
        CHECK(engine.enemy(i).block() >= 0);
    }
    // execute() resolves the whole enemy turn: control always comes back on the player's turn or at the end.
    CHECK((engine.phase() == core::BattlePhase::PlayerTurn || engine.outcome().has_value()));
}

// Index in [0, count + 1]: the last two values are deliberately invalid.
std::size_t sloppyIndex(core::IRandom& dice, std::size_t count) {
    return static_cast<std::size_t>(dice.nextInt(0, static_cast<int>(count) + 1));
}

std::optional<std::size_t> sloppyTarget(core::IRandom& dice, std::size_t enemies) {
    if (dice.nextInt(0, 5) == 0) return std::nullopt;
    return sloppyIndex(dice, enemies);
}

core::BattleOutcome fightRandomly(core::RunSession& session, core::IRandom& dice) {
    core::Random stageRng(session.stageSeed(session.currentStage()));
    const std::vector<std::unique_ptr<core::Enemy>> enemies =
        services().enemies().createEncounter(session.currentNode(), stageRng);
    std::vector<core::Enemy*> raw;
    for (const auto& enemy : enemies) raw.push_back(enemy.get());
    core::CombatEngine engine(session.player(), raw, stageRng, services().content().config().combat());
    engine.startBattle();
    checkInvariants(engine);

    for (int step = 0; step < kMaxCommandsPerBattle && !engine.outcome(); ++step) {
        const BattleState before = capture(engine);
        const int roll = dice.nextInt(0, 99);
        CommandResult result = CommandResult::Ok;
        if (roll < 80) {
            result = engine.execute(core::PlayCardCommand(sloppyIndex(dice, before.hand), sloppyTarget(dice, raw.size())));
        } else if (roll < 88) {
            const auto slots = static_cast<std::size_t>(session.player().potionSlots());
            result = engine.execute(core::UsePotionCommand(sloppyIndex(dice, slots), sloppyTarget(dice, raw.size())));
        } else {
            result = engine.execute(core::EndTurnCommand{});
        }
        if (result != CommandResult::Ok) CHECK(capture(engine) == before);  // a rejection changes nothing
        checkInvariants(engine);
    }
    REQUIRE(engine.outcome().has_value());

    if (*engine.outcome() == core::BattleOutcome::Victory) {
        CHECK(engine.enemiesDefeated() == static_cast<int>(raw.size()));
        CHECK(session.player().isAlive());
        CHECK(session.player().block() == 0);
        CHECK(session.player().statuses().empty());
        CHECK(session.player().currentEnergy() == session.player().maxEnergy());
    } else {
        CHECK_FALSE(session.player().isAlive());
    }
    const core::BattleOutcome outcome = *engine.outcome();
    if (outcome == core::BattleOutcome::Victory)
        session.recordVictory(engine.enemiesDefeated());
    else
        session.recordDefeat(engine.enemiesDefeated());
    return outcome;
}

void claimRandomReward(core::RunSession& session, core::IRandom& dice) {
    core::Random stageRng(session.stageSeed(session.currentStage()));
    core::CombatReward reward = services().rewards().generate(session, stageRng);
    const int goldBefore = session.gold();
    std::optional<std::size_t> choice;
    if (!reward.cardChoices().empty() && dice.nextInt(0, 3) != 0)
        choice = static_cast<std::size_t>(dice.nextInt(0, static_cast<int>(reward.cardChoices().size()) - 1));
    services().rewards().claim(session, reward, choice);
    CHECK(session.gold() == goldBefore + reward.gold());
}

void visitRestSite(core::RunSession& session, core::IRandom& dice) {
    core::RestSiteVisit visit(session, services().content().config().restHealPercent());
    const std::vector<std::size_t> upgradable = visit.upgradableIndices();
    if (!upgradable.empty() && dice.nextInt(0, 1) == 0) {
        const std::size_t pick = upgradable[static_cast<std::size_t>(dice.nextInt(0, static_cast<int>(upgradable.size()) - 1))];
        CHECK(visit.smith(pick) == core::RestResult::Ok);
    } else {
        CHECK(visit.rest() == core::RestResult::Ok);
    }
    CHECK(visit.rest() == core::RestResult::AlreadyActed);
    CHECK(session.currentHp() <= session.maxHp());
}

void visitShop(core::RunSession& session, core::IRandom& dice) {
    core::Random stageRng(session.stageSeed(session.currentStage()));
    core::Shop shop = services().shops().generate(session, stageRng);
    for (int attempt = 0; attempt < 12; ++attempt) {
        const int goldBefore = session.gold();
        const std::size_t index = sloppyIndex(dice, shop.offerCount());
        const core::ShopResult result = shop.buy(session, index);
        if (result == core::ShopResult::Ok)
            CHECK(session.gold() == goldBefore - shop.offer(index).price());
        else
            CHECK(session.gold() == goldBefore);
        CHECK(session.gold() >= 0);
    }
    const std::size_t deckBefore = session.player().deckSize();
    const core::ShopResult removal = shop.removeCard(session, sloppyIndex(dice, deckBefore));
    CHECK(session.player().deckSize() == (removal == core::ShopResult::Ok ? deckBefore - 1 : deckBefore));
    CHECK(session.gold() >= 0);
}

void openTreasure(core::RunSession& session, core::IRandom& dice) {
    core::Random stageRng(session.stageSeed(session.currentStage()));
    core::TreasureEvent event = services().treasures().generate(session, stageRng);
    const auto pick = static_cast<std::size_t>(dice.nextInt(0, static_cast<int>(event.options().size()) - 1));
    CHECK(event.choose(session, pick));
    CHECK_FALSE(event.choose(session, pick));
}

// The run between two stages survives save -> restore unchanged (what Continue relies on).
void checkSnapshotRoundTrip(const core::RunSession& session) {
    const core::RunSnapshot saved = session.toSnapshot();
    const infra::RunBundle restored = services().runs().restore(saved);
    const core::RunSnapshot again = restored.session().toSnapshot();
    CHECK(again.seed() == saved.seed());
    CHECK(again.currentStage() == saved.currentStage());
    CHECK(again.currentHp() == saved.currentHp());
    CHECK(again.maxHp() == saved.maxHp());
    CHECK(again.gold() == saved.gold());
    CHECK(again.relicIds() == saved.relicIds());
    CHECK(again.potionIds() == saved.potionIds());
    REQUIRE(again.deck().size() == saved.deck().size());
    for (std::size_t i = 0; i < saved.deck().size(); ++i) {
        CHECK(again.deck()[i].cardId() == saved.deck()[i].cardId());
        CHECK(again.deck()[i].upgraded() == saved.deck()[i].upgraded());
    }
    CHECK(again.stats().enemiesKilled() == saved.stats().enemiesKilled());
    CHECK(again.stats().elitesKilled() == saved.stats().elitesKilled());
    CHECK(restored.session().floorsCleared() == session.floorsCleared());
}

// Final picture of one random climb, for the determinism check.
struct ClimbResult {
    core::RunStatus status;
    int stage;
    int hp;
    int gold;
    std::size_t deckSize;
    int kills;

    bool operator==(const ClimbResult& o) const {
        return status == o.status && stage == o.stage && hp == o.hp && gold == o.gold && deckSize == o.deckSize &&
               kills == o.kills;
    }
};

// Starts at any stage (as Continue would) so every node kind is reached even though a random player rarely
// survives long. The deck holds every card of the catalog (upgraded on odd seeds) so every effect kind is
// played; the relic and potions rotate with the seed; the purse lets the shop sell something.
ClimbResult climbRandomly(std::uint32_t seed, int startStage) {
    const core::IContentCatalog& catalog = services().content();
    RunSetup setup;
    setup.seed = seed;
    setup.stage = startStage;
    setup.gold = 260;
    setup.deck.clear();
    for (const core::CardDefinition* card : catalog.cards()) setup.deck.emplace_back(card->id(), seed % 2 == 1);
    const std::vector<const core::RelicDefinition*> relics = catalog.relics();
    setup.relics = {relics[seed % relics.size()]->id()};
    const std::vector<const core::PotionDefinition*> potions = catalog.potions();
    setup.potions = {potions[seed % potions.size()]->id(), potions[(seed / 2) % potions.size()]->id()};
    infra::RunBundle bundle = makeRun(setup);
    core::RunSession& session = bundle.session();
    core::Random dice(seed * 7919u + 17u);

    while (!session.isFinished()) {
        const int stage = session.currentStage();
        CHECK(session.canEnter(stage) == core::EnterResult::Ok);
        CHECK(session.canEnter(stage + 1) != core::EnterResult::Ok);
        switch (session.currentNode().nodeType()) {
            case core::NodeType::NormalCombat:
            case core::NodeType::EliteCombat:
            case core::NodeType::Boss:
                if (fightRandomly(session, dice) == core::BattleOutcome::Victory) claimRandomReward(session, dice);
                break;
            case core::NodeType::RestSite: visitRestSite(session, dice); break;
            case core::NodeType::Shop: visitShop(session, dice); break;
            case core::NodeType::EventTreasure: openTreasure(session, dice); break;
        }
        if (session.isFinished()) break;  // defeated
        session.completeCurrentStage();
        CHECK(session.node(stage).isCompleted());
        if (!session.isFinished()) {
            CHECK(session.currentStage() == stage + 1);
            checkSnapshotRoundTrip(session);
        }
    }
    return {session.status(), session.currentStage(), session.currentHp(), session.gold(),
            session.player().deckSize(), session.stats().enemiesKilled()};
}

}  // namespace

TEST_CASE("RandomPlay_EveryCommandKeepsTheBattleInvariants_AndStagesRoundTrip") {
    const int stages = services().content().stageCount();
    int wonRuns = 0;
    int lostRuns = 0;
    int totalKills = 0;
    for (std::uint32_t seed = 1; seed <= kSeeds; ++seed) {
        const int startStage = 1 + static_cast<int>(seed) % stages;
        CAPTURE(seed);
        CAPTURE(startStage);
        const ClimbResult result = climbRandomly(seed, startStage);
        CHECK(result.status != core::RunStatus::InProgress);
        if (result.status == core::RunStatus::Won) CHECK(result.stage == stages);
        wonRuns += result.status == core::RunStatus::Won ? 1 : 0;
        lostRuns += result.status == core::RunStatus::Lost ? 1 : 0;
        totalKills += result.kills;
    }
    // The random player must both win and lose battles, or the properties above were never exercised.
    MESSAGE("random climbs: " << wonRuns << " won, " << lostRuns << " lost, " << totalKills << " enemies killed");
    CHECK(wonRuns > 0);
    CHECK(lostRuns > 0);
    CHECK(totalKills > 0);
}

TEST_CASE("RandomPlay_SameSeedSameClimb") {
    for (const std::uint32_t seed : {3u, 11u, 29u}) {
        for (const int startStage : {1, 6, 10}) {
            CAPTURE(seed);
            CAPTURE(startStage);
            CHECK(climbRandomly(seed, startStage) == climbRandomly(seed, startStage));
        }
    }
}
