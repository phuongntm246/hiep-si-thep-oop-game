#pragma once

// Fixtures of the acceptance suite. Everything runs on the shipped data/ files through the real factories,
// so a failing case points at a spec requirement AND proves (or disproves) the shipped content.

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "app/AppTestSupport.h"
#include "doctest/doctest.h"
#include "game/app/BattleSession.h"
#include "game/app/StageFlow.h"
#include "game/core/Card.h"
#include "game/core/CombatEngine.h"
#include "game/core/Commands.h"
#include "game/core/DeckManager.h"
#include "game/core/Enemy.h"
#include "game/core/Player.h"
#include "game/core/Potion.h"
#include "game/core/Random.h"
#include "game/core/Relic.h"
#include "game/core/StatusEffect.h"
#include "game/core/run/GameConfig.h"
#include "game/core/run/RunSession.h"
#include "run/RunTestSupport.h"
#include "support/RecordingObserver.h"

namespace game::accept {

using namespace game::test;

inline const core::GameConfig& config() { return services().content().config(); }

inline std::vector<core::DeckEntry> deckOf(const std::string& id, int count, bool upgraded = false) {
    return std::vector<core::DeckEntry>(static_cast<std::size_t>(count), core::DeckEntry(id, upgraded));
}

inline RunSetup setupAt(int stage) {
    RunSetup setup;
    setup.stage = stage;
    return setup;
}

inline RunSetup setupAt(int stage, std::vector<core::DeckEntry> deck) {
    RunSetup setup = setupAt(stage);
    setup.deck = std::move(deck);
    return setup;
}

// Ten upgraded Quick Jabs: 0 cost, 6 damage each, so a test can deal an exact amount per turn.
inline std::vector<core::DeckEntry> jabDeck() { return deckOf("quick_jab", 10, true); }

inline std::vector<std::pair<std::string, bool>> deckSignature(const core::Player& player) {
    std::vector<std::pair<std::string, bool>> deck;
    for (std::size_t i = 0; i < player.deckSize(); ++i)
        deck.emplace_back(player.cardAt(i).id(), player.cardAt(i).isUpgraded());
    return deck;
}

inline int countCard(const core::Player& player, const std::string& id) {
    int n = 0;
    for (std::size_t i = 0; i < player.deckSize(); ++i) n += player.cardAt(i).id() == id ? 1 : 0;
    return n;
}

inline int stacksOf(const core::Combatant& who, core::StatusType type) {
    const core::StatusEffect* status = who.findStatus(type);
    return status != nullptr ? status->stacks() : 0;
}

// Everything a run carries between stages, as one comparable text (what save.json must reproduce).
// exactSlots = false lists the potions without the empty slots (which potions, not where).
inline std::string describeRun(const core::RunSession& session, bool exactSlots = true) {
    const core::Player& player = session.player();
    std::ostringstream out;
    out << "stage=" << session.currentStage() << " hp=" << session.currentHp() << '/' << session.maxHp()
        << " gold=" << session.gold() << " seed=" << session.seed() << " deck=";
    for (const auto& [id, upgraded] : deckSignature(player)) out << id << (upgraded ? "+" : "") << ',';
    out << " relics=";
    for (std::size_t i = 0; i < player.relicCount(); ++i) out << player.relicAt(i).id() << ',';
    out << " potions=";
    for (std::size_t slot = 0; slot < static_cast<std::size_t>(player.potionSlots()); ++slot) {
        const core::Potion* potion = player.potionAt(slot);
        if (potion != nullptr || exactSlots) out << (potion != nullptr ? potion->id() : std::string("-")) << ',';
    }
    out << " kills=" << session.stats().enemiesKilled() << " elites=" << session.stats().elitesKilled()
        << " boss=" << session.stats().bossDefeated();
    return out.str();
}

// Every broken battle invariant as text; empty means the state is sound. Checked after each command by the
// fuzz tests, so it must hold in every phase.
inline std::string battleViolations(const core::CombatEngine& engine) {
    std::ostringstream bad;
    const core::Player& player = engine.player();
    const auto checkCombatant = [&bad](const core::Combatant& who) {
        if (who.currentHp() < 0 || who.currentHp() > who.maxHp())
            bad << who.name() << " HP " << who.currentHp() << '/' << who.maxHp() << "; ";
        if (who.block() < 0) bad << who.name() << " Block " << who.block() << "; ";
        for (const core::StatusEffect* status : who.statuses())
            if (status->stacks() <= 0) bad << who.name() << " status with " << status->stacks() << " stacks; ";
    };
    checkCombatant(player);
    if (player.currentEnergy() < 0) bad << "Energy " << player.currentEnergy() << "; ";
    if (player.gold() < 0) bad << "Gold " << player.gold() << "; ";

    bool anyEnemyAlive = false;
    for (std::size_t i = 0; i < engine.enemyCount(); ++i) {
        checkCombatant(engine.enemy(i));
        anyEnemyAlive = anyEnemyAlive || engine.enemy(i).isAlive();
    }

    const core::DeckManager& deck = engine.deck();
    const std::size_t hand = deck.size(core::Pile::Hand);
    if (hand > static_cast<std::size_t>(engine.rules().maxHandSize())) bad << "hand " << hand << "; ";
    if (engine.phase() != core::BattlePhase::NotStarted) {
        // Conservation: the four piles are exactly the master deck, card for card (no copy, no loss).
        std::vector<const core::Card*> inPiles;
        for (const core::Pile pile : {core::Pile::Draw, core::Pile::Hand, core::Pile::Discard, core::Pile::Exhaust}) {
            const std::vector<const core::Card*> cards = deck.cards(pile);
            inPiles.insert(inPiles.end(), cards.begin(), cards.end());
        }
        std::vector<const core::Card*> master = player.masterDeckView();
        std::sort(inPiles.begin(), inPiles.end());
        std::sort(master.begin(), master.end());
        if (inPiles != master)
            bad << "piles hold " << inPiles.size() << " cards, master deck " << master.size() << " (or differ); ";
        if (deck.masterSize() != player.deckSize()) bad << "masterSize " << deck.masterSize() << "; ";
    }

    switch (engine.phase()) {
        case core::BattlePhase::NotStarted: break;
        case core::BattlePhase::PlayerTurn:
            if (!player.isAlive()) bad << "PlayerTurn with a dead player; ";
            if (!anyEnemyAlive) bad << "PlayerTurn with no living enemy; ";
            break;
        case core::BattlePhase::EnemyTurn: break;
        case core::BattlePhase::Victory:
            if (anyEnemyAlive) bad << "Victory with a living enemy; ";
            if (!player.isAlive()) bad << "Victory with a dead player; ";
            break;
        case core::BattlePhase::Defeat:
            if (player.isAlive()) bad << "Defeat with a living player; ";
            break;
    }
    if (engine.outcome().has_value() !=
        (engine.phase() == core::BattlePhase::Victory || engine.phase() == core::BattlePhase::Defeat))
        bad << "outcome does not match the phase; ";
    return bad.str();
}

// A battle on the run's current stage node, built exactly as the battle screen builds it (BattleSession),
// and driven command by command. Member order = destruction safety: the engine goes before what it borrows.
struct StageBattle {
    explicit StageBattle(const RunSetup& setup, bool startNow = true)
        : bundle(makeRun(setup)),
          battle(bundle.session(), std::make_unique<core::Random>(bundle.session().stageSeed(setup.stage)),
                 services()) {
        battle.engine().attach(observer);
        if (startNow) battle.engine().startBattle();
    }

    core::CombatEngine& engine() { return battle.engine(); }
    core::RunSession& session() { return bundle.session(); }
    const core::Player& player() { return battle.engine().player(); }
    const core::Enemy& enemy(std::size_t index = 0) { return battle.engine().enemy(index); }
    std::size_t pile(core::Pile which) { return battle.engine().deck().size(which); }
    std::size_t hand() { return pile(core::Pile::Hand); }

    core::CommandResult play(std::size_t handIndex, std::optional<std::size_t> target = std::nullopt) {
        return battle.engine().execute(core::PlayCardCommand(handIndex, target));
    }
    core::CommandResult potion(std::size_t slot, std::optional<std::size_t> target = std::nullopt) {
        return battle.engine().execute(core::UsePotionCommand(slot, target));
    }
    core::CommandResult endTurn() { return battle.engine().execute(core::EndTurnCommand()); }

    std::optional<std::size_t> handIndexOf(const std::string& id) {
        for (std::size_t i = 0; i < hand(); ++i)
            if (battle.engine().deck().cardAt(core::Pile::Hand, i).id() == id) return i;
        return std::nullopt;
    }

    // Ends the turn; returns the HP the player lost to the enemies' moves.
    int hpLostOverEnemyTurn() {
        const int before = player().currentHp();
        REQUIRE(endTurn() == core::CommandResult::Ok);
        return before - player().currentHp();
    }

    // Plays hand cards on the first living enemy until `count` were played or none is playable.
    int playCards(int count) {
        int played = 0;
        while (played < count && engine().phase() == core::BattlePhase::PlayerTurn) {
            std::optional<std::size_t> target;
            for (std::size_t i = 0; i < engine().enemyCount() && !target; ++i)
                if (enemy(i).isAlive()) target = i;
            std::optional<std::size_t> card;
            for (std::size_t i = 0; i < hand() && !card; ++i)
                if (engine().canPlay(i)) card = i;
            if (!card || play(*card, target) != core::CommandResult::Ok) break;
            ++played;
        }
        return played;
    }

    // Plays everything every turn until the battle is decided (bounded, so a broken engine cannot hang the suite).
    core::BattleOutcome fightToEnd() {
        for (int turn = 0; turn < 200 && !engine().outcome(); ++turn) {
            playCards(1000);
            if (!engine().outcome()) REQUIRE(endTurn() == core::CommandResult::Ok);
        }
        REQUIRE(engine().outcome().has_value());
        return *engine().outcome();
    }

    infra::RunBundle bundle;
    RecordingObserver observer;
    app::BattleSession battle;
};

// The same battle inside an application context (save.json in a temp dir), for flows that end in StageFlow.
struct AppBattle {
    explicit AppBattle(const RunSetup& setup) {
        fx.startAt(setup);
        battle = std::make_unique<app::BattleSession>(fx.run.session(), fx.run.stageRandom(), services());
        battle->engine().startBattle();
    }

    core::CombatEngine& engine() { return battle->engine(); }
    core::RunSession& session() { return fx.run.session(); }

    core::BattleOutcome fightToEnd() {
        core::CombatEngine& e = engine();
        for (int turn = 0; turn < 200 && !e.outcome(); ++turn) {
            bool played = true;
            while (played && e.phase() == core::BattlePhase::PlayerTurn) {
                played = false;
                std::optional<std::size_t> target;
                for (std::size_t i = 0; i < e.enemyCount() && !target; ++i)
                    if (e.enemy(i).isAlive()) target = i;
                for (std::size_t i = 0; i < e.deck().size(core::Pile::Hand) && !played; ++i)
                    if (e.canPlay(i)) played = e.execute(core::PlayCardCommand(i, target)) == core::CommandResult::Ok;
            }
            if (!e.outcome()) REQUIRE(e.execute(core::EndTurnCommand()) == core::CommandResult::Ok);
        }
        REQUIRE(e.outcome().has_value());
        return *e.outcome();
    }

    // Never plays anything: ends turns until the battle is decided (the defeat path).
    core::BattleOutcome passUntilEnd() {
        core::CombatEngine& e = engine();
        for (int turn = 0; turn < 200 && !e.outcome(); ++turn)
            REQUIRE(e.execute(core::EndTurnCommand()) == core::CommandResult::Ok);
        REQUIRE(e.outcome().has_value());
        return *e.outcome();
    }

    // Hands the decided battle to StageFlow, as BattleController does once the animations drained.
    void finish() { app::StageFlow(fx.run, fx.saves, fx.nav).finishBattle(engine()); }

    AppFixture fx;
    std::unique_ptr<app::BattleSession> battle;  // destroyed before the run it borrows
};

}  // namespace game::accept
