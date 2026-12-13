// Logic-bug hunting: seeded full runs with scripted players, checking the battle and run invariants after EVERY
// command, plus determinism and save/load equivalence. Case names start with LOGIC-FUZZ / LOGIC-DET / LOGIC-SAVE.
//
// The players draw their choices from their own generator (Dice), so a run is a pure function of
// (game seed, choice seed): any failure message names both and can be replayed.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "acceptance/AcceptanceSupport.h"
#include "doctest/doctest.h"
#include "game/app/EventController.h"
#include "game/app/MainMenuController.h"
#include "game/app/MapController.h"
#include "game/app/RestSiteController.h"
#include "game/app/RewardController.h"
#include "game/app/ShopController.h"
#include "game/core/ICombatObserver.h"
#include "support/GreedyBot.h"

using namespace game;
using namespace game::accept;
using app::SceneId;
using core::BattlePhase;
using core::CommandResult;
using core::NodeType;
using core::Pile;

namespace {

// Choice source of the scripted players. Raw mt19937 output, so it is identical on every platform.
class Dice final {
public:
    explicit Dice(std::uint32_t seed) : gen_(seed) {}
    std::size_t below(std::size_t n) { return static_cast<std::size_t>(gen_() % static_cast<std::uint32_t>(n)); }
    bool chance(int percent) { return static_cast<int>(gen_() % 100u) < percent; }

private:
    std::mt19937 gen_;
};

// Collects failures as text and reports the first few: a broken invariant must not bury the log under
// thousands of identical lines.
class Findings final {
public:
    void add(const std::string& what) {
        ++count_;
        if (count_ <= 5) FAIL_CHECK(what);
    }
    bool any() const noexcept { return count_ > 0; }
    int count() const noexcept { return count_; }

private:
    int count_ = 0;
};

std::string statusText(const core::Combatant& who) {
    std::ostringstream out;
    for (const core::StatusEffect* status : who.statuses())
        out << static_cast<int>(status->type()) << 'x' << status->stacks() << ' ';
    return out.str();
}

// Complete observable battle state: a refused command must leave this text unchanged.
std::string battleSignature(const core::CombatEngine& engine) {
    const core::Player& player = engine.player();
    std::ostringstream out;
    out << static_cast<int>(engine.phase()) << " t" << engine.turnCount() << " hp" << player.currentHp() << " b"
        << player.block() << " e" << player.currentEnergy() << " g" << player.gold() << " [" << statusText(player)
        << "] potions:";
    for (std::size_t slot = 0; slot < static_cast<std::size_t>(player.potionSlots()); ++slot)
        out << (player.potionAt(slot) != nullptr ? player.potionAt(slot)->id() : std::string("-")) << ',';
    for (const Pile pile : {Pile::Draw, Pile::Hand, Pile::Discard, Pile::Exhaust}) {
        out << " |";
        for (const core::Card* card : engine.deck().cards(pile)) out << card << ',';
    }
    for (std::size_t i = 0; i < engine.enemyCount(); ++i) {
        const core::Enemy& enemy = engine.enemy(i);
        out << " E" << i << ':' << enemy.currentHp() << '/' << enemy.block() << '[' << statusText(enemy) << ']'
            << static_cast<int>(enemy.nextIntent().type());
    }
    out << " k" << engine.enemiesDefeated();
    return out.str();
}

// Observer that knows which enemies are dead and what phase the engine is in: catches a dead enemy acting, a
// turn counter that skips, a battle that ends twice, and a command accepted while the enemies are moving.
class Watchdog final : public core::ICombatObserver {
public:
    explicit Watchdog(core::CombatEngine& engine) noexcept : engine_(engine) {}

    void onHpChanged(const core::Combatant& who, int oldHp, int newHp) override {
        if (dead_.count(&who) != 0) note("HP of a dead combatant changed: " + who.name());
        if (oldHp == newHp) note("HP event without a change");
        if (newHp < 0 || newHp > who.maxHp()) note("HP event out of range: " + std::to_string(newHp));
        if (ended_ > 0 && engine_.phase() == BattlePhase::Defeat) note("HP changed after the defeat");
    }
    void onBlockChanged(const core::Combatant& who, int newBlock) override {
        if (dead_.count(&who) != 0 && newBlock > 0) note("a dead enemy gained Block: " + who.name());
        if (newBlock < 0) note("negative Block event");
    }
    void onIntentChanged(const core::Enemy& enemy) override {
        if (!enemy.isAlive()) note("a dead enemy planned a move: " + enemy.name());
    }
    void onEnemyDefeated(const core::Enemy& enemy) override {
        if (enemy.isAlive()) note("defeated event for a living enemy");
        if (!dead_.insert(&enemy).second) note("enemy defeated twice: " + enemy.name());
    }
    void onTurnStarted(core::Side side, int turnNumber) override {
        if (side == core::Side::Player) {
            if (turnNumber != playerTurn_ + 1) note("player turn number jumped to " + std::to_string(turnNumber));
            playerTurn_ = turnNumber;
            return;
        }
        if (turnNumber != playerTurn_) note("enemy turn number does not match the player's turn");
        probeLockedCommands();
    }
    void onEnemyPhaseChanged(const core::Enemy& enemy, int phase) override {
        if (!enemy.isAlive()) note("a dead enemy changed phase");
        if (phase != 2 || !phased_.insert(&enemy).second) note("unexpected phase change to " + std::to_string(phase));
    }
    void onBattleEnded(core::BattleOutcome /*outcome*/) override {
        if (++ended_ > 1) note("battle ended twice");
    }

    std::string take() {
        std::string out;
        out.swap(notes_);
        return out;
    }
    int lockedProbes() const noexcept { return lockedProbes_; }

private:
    void note(const std::string& what) { notes_ += what + "; "; }

    // UC05 step 3: while the enemies act, every player command is refused and changes nothing.
    void probeLockedCommands() {
        if (engine_.phase() != BattlePhase::EnemyTurn) {
            note("enemy turn announced outside EnemyTurn");
            return;
        }
        const std::string before = battleSignature(engine_);
        for (std::size_t i = 0; i < 3; ++i) {
            if (engine_.execute(core::PlayCardCommand(i, 0)) != CommandResult::NotPlayerTurn)
                note("card accepted during the enemy turn");
            if (engine_.execute(core::UsePotionCommand(i, 0)) != CommandResult::NotPlayerTurn)
                note("potion accepted during the enemy turn");
        }
        if (engine_.execute(core::EndTurnCommand()) != CommandResult::NotPlayerTurn)
            note("End Turn accepted during the enemy turn");
        if (battleSignature(engine_) != before) note("a refused command changed the battle");
        ++lockedProbes_;
    }

    core::CombatEngine& engine_;
    std::set<const core::Combatant*> dead_;
    std::set<const core::Enemy*> phased_;
    std::string notes_;
    int playerTurn_ = 0;
    int ended_ = 0;
    int lockedProbes_ = 0;
};

// Application context whose saves stay in memory (the run still goes through snapshot + restore on reload).
struct MemoryApp {
    MemoryApp()
        : store(dir / "settings.json", dataDir() / "settings.default.json"),
          settings(store.load()),
          app{services(), saves, store, settings, [this] { return seed; }} {}

    std::optional<core::RunSnapshot> saved() const { return saves.stored; }

    std::uint32_t seed = 1;
    TempDir dir;
    FakeSaveRepository saves;
    infra::SettingsStore store;
    infra::GameSettings settings;
    app::AppServices app;
    app::ActiveRun run;
    RecordingNavigator nav;
};

// The same over a real save.json.
struct DiskApp {
    DiskApp() { fx.app.newSeed = [this] { return seed; }; }
    std::optional<core::RunSnapshot> saved() const { return fx.saves.readSnapshot(); }

    std::uint32_t seed = 1;
    AppFixture fx;
    infra::SaveManager& saves = fx.saves;
    app::AppServices& app = fx.app;
    app::ActiveRun& run = fx.run;
    RecordingNavigator& nav = fx.nav;
};

enum class Style {
    RandomLegal,  // only commands the rules allow, chosen at random
    Chaos,        // half legal, half garbage (bad indices, bad targets, empty slots)
};

struct RunReport {
    std::vector<std::string> log;  // every battle event and every offer, in order
    core::RunStatus status = core::RunStatus::InProgress;
    int lastStage = 0;
    long commands = 0;
    long rejected = 0;
    long lockedProbes = 0;
    int reloads = 0;
};

struct Action {
    enum class Kind { Card, Potion, EndTurn } kind = Kind::EndTurn;
    std::size_t index = 0;
    std::optional<std::size_t> target;
    bool legal = true;  // listed by legalActions: the engine must accept it
};

std::vector<Action> legalActions(const core::CombatEngine& engine) {
    std::vector<std::size_t> living;
    for (std::size_t i = 0; i < engine.enemyCount(); ++i)
        if (engine.enemy(i).isAlive()) living.push_back(i);
    std::vector<Action> actions;
    for (std::size_t i = 0; i < engine.deck().size(Pile::Hand); ++i) {
        if (!engine.canPlay(i)) continue;
        if (!engine.deck().cardAt(Pile::Hand, i).requiresTarget()) {
            actions.push_back({Action::Kind::Card, i, std::nullopt, true});
            continue;
        }
        for (const std::size_t target : living) actions.push_back({Action::Kind::Card, i, target, true});
    }
    // Potions in id order, not slot order: which slot a potion sits in must not change what a player can do.
    const core::Player& player = engine.player();
    std::vector<std::pair<std::string, std::size_t>> potions;
    for (std::size_t slot = 0; slot < static_cast<std::size_t>(player.potionSlots()); ++slot)
        if (player.potionAt(slot) != nullptr) potions.emplace_back(player.potionAt(slot)->id(), slot);
    std::sort(potions.begin(), potions.end());
    for (const auto& [potionId, slot] : potions) {
        const core::Potion* potion = player.potionAt(slot);
        if (potion->targeting() != core::Targeting::SingleEnemy) {
            actions.push_back({Action::Kind::Potion, slot, std::nullopt, true});
            continue;
        }
        for (const std::size_t target : living) actions.push_back({Action::Kind::Potion, slot, target, true});
    }
    return actions;
}

Action garbage(const core::CombatEngine& engine, Dice& dice) {
    const std::size_t wild[] = {0, 1, 2, 3, 9, 10, 11, 255, static_cast<std::size_t>(-1)};
    Action action;
    action.legal = false;
    action.kind = dice.chance(60) ? Action::Kind::Card : Action::Kind::Potion;
    action.index = dice.chance(50) ? dice.below(engine.deck().size(Pile::Hand) + 2) : wild[dice.below(9)];
    if (dice.chance(70)) action.target = dice.chance(60) ? dice.below(engine.enemyCount() + 1) : wild[dice.below(9)];
    return action;
}

Action choose(const core::CombatEngine& engine, Dice& dice, Style style, bool mustEnd) {
    if (mustEnd) return {};
    if (style == Style::Chaos && dice.chance(50)) return garbage(engine, dice);
    const std::vector<Action> legal = legalActions(engine);
    if (legal.empty() || dice.chance(12)) return {};
    return legal[dice.below(legal.size())];
}

CommandResult run(core::CombatEngine& engine, const Action& action) {
    switch (action.kind) {
        case Action::Kind::Card: return engine.execute(core::PlayCardCommand(action.index, action.target));
        case Action::Kind::Potion: return engine.execute(core::UsePotionCommand(action.index, action.target));
        case Action::Kind::EndTurn: break;
    }
    return engine.execute(core::EndTurnCommand());
}

template <class App>
core::BattleOutcome playBattle(App& f, Dice& dice, Style style, RunReport& report, Findings& findings,
                               const std::string& where) {
    core::RunSession& session = f.run.session();
    const auto deckBefore = deckSignature(session.player());
    const int goldBefore = session.gold();
    const int stage = session.currentStage();

    RecordingObserver events;
    app::BattleSession battle(session, f.run.stageRandom(), services());
    core::CombatEngine& engine = battle.engine();
    Watchdog watchdog(engine);
    engine.attach(events);
    engine.attach(watchdog);

    if (engine.execute(core::EndTurnCommand()) != CommandResult::NotPlayerTurn)
        findings.add(where + ": command accepted before the battle started");
    engine.startBattle();

    int commandsThisBattle = 0;
    while (!engine.outcome() && !findings.any()) {
        if (engine.phase() != BattlePhase::PlayerTurn) {
            findings.add(where + ": engine waits for input outside PlayerTurn");
            break;
        }
        const Action action = choose(engine, dice, style, ++commandsThisBattle > 600);
        const std::string before = battleSignature(engine);
        const CommandResult result = run(engine, action);
        ++report.commands;

        std::string bad = battleViolations(engine) + watchdog.take();
        if (action.legal && result != CommandResult::Ok)
            bad += "legal command refused (" + std::to_string(static_cast<int>(result)) + "); ";
        if (result != CommandResult::Ok) {
            ++report.rejected;
            if (battleSignature(engine) != before) bad += "a refused command changed the battle; ";
        }
        if (deckSignature(session.player()) != deckBefore) bad += "the battle changed the master deck; ";
        if (session.gold() != goldBefore) bad += "gold changed during the battle; ";
        if (session.currentStage() != stage) bad += "stage changed during the battle; ";
        if (!bad.empty())
            findings.add(where + " command #" + std::to_string(commandsThisBattle) + ": " + bad + " state: " +
                         battleSignature(engine));
        if (commandsThisBattle > 5000) {
            findings.add(where + ": battle does not end");
            break;
        }
    }
    report.lockedProbes += watchdog.lockedProbes();
    for (const std::string& event : events.events()) report.log.push_back(event);
    if (!engine.outcome()) return core::BattleOutcome::Defeat;  // only after a finding; the run stops

    // UC06 owns the battle now: nothing is accepted, nothing changes.
    const std::string after = battleSignature(engine);
    for (const Action& late : {Action{Action::Kind::Card, 0, 0, false}, Action{Action::Kind::Potion, 0, 0, false},
                               Action{Action::Kind::EndTurn, 0, std::nullopt, false}})
        if (run(engine, late) != CommandResult::BattleOver) findings.add(where + ": command accepted after the end");
    if (battleSignature(engine) != after) findings.add(where + ": state changed after the battle ended");
    if (!watchdog.take().empty()) findings.add(where + ": event raised after the battle ended");

    const core::BattleOutcome outcome = *engine.outcome();
    app::StageFlow(f.run, f.saves, f.nav).finishBattle(engine);
    return outcome;
}

template <class App>
void takeReward(App& f, Dice& dice, RunReport& report) {
    app::RewardController reward(f.app, f.run, f.nav);
    std::string line = "reward gold=" + std::to_string(reward.reward().gold()) + " cards=";
    for (const std::string& id : reward.reward().cardChoices()) line += id + ",";
    line += " relic=" + reward.reward().relicId().value_or("-");
    report.log.push_back(line);
    if (!reward.cardChoices().empty() && dice.chance(75)) reward.chooseCard(dice.below(reward.cardChoices().size()));
    reward.confirm();
}

template <class App>
void visitEvent(App& f, Dice& dice, RunReport& report) {
    app::EventController event(f.app, f.run, f.nav);
    std::string line = "event";
    for (const std::string& label : event.optionLabels()) line += " | " + label;
    report.log.push_back(line);
    event.choose(dice.below(event.optionLabels().size()));
    event.continueToMap();
}

template <class App>
void visitRestSite(App& f, Dice& dice, Findings& findings) {
    app::RestSiteController rest(f.app, f.run, f.nav);
    const core::RunSession& session = f.run.session();
    const std::vector<std::size_t> upgradable = rest.upgradableIndices();
    if (upgradable.empty() || dice.chance(50)) {
        const int expected = session.currentHp() + rest.healAmount();
        if (rest.rest() != core::RestResult::Ok) findings.add("rest refused");
        if (session.currentHp() != expected || expected > session.maxHp()) findings.add("rest healed a wrong amount");
    } else if (rest.smith(upgradable[dice.below(upgradable.size())]) != core::RestResult::Ok) {
        findings.add("smith refused an upgradable card");
    }
    rest.continueToMap();
}

template <class App>
void visitShop(App& f, Dice& dice, RunReport& report, Findings& findings) {
    app::ShopController shop(f.app, f.run, f.nav);
    const core::RunSession& session = f.run.session();
    std::string line = "shop";
    for (std::size_t i = 0; i < shop.offerCount(); ++i)
        line += " " + shop.offer(i).id() + "@" + std::to_string(shop.offer(i).price());
    report.log.push_back(line);

    for (int attempt = 0; attempt < 8; ++attempt) {
        const std::string before = describeRun(session);
        const int gold = session.gold();
        if (dice.chance(20)) {
            const std::size_t index = dice.below(session.player().deckSize() + 2);
            const core::ShopResult result = shop.removeCard(index);
            if (result == core::ShopResult::Ok ? session.gold() != gold - shop.removalPrice()
                                               : describeRun(session) != before)
                findings.add("shop removal left an inconsistent run: " + describeRun(session));
            continue;
        }
        const std::size_t index = dice.below(shop.offerCount() + 2);
        const core::ShopResult result = shop.buy(index);
        if (result == core::ShopResult::Ok ? session.gold() != gold - shop.offer(index).price()
                                           : describeRun(session) != before)
            findings.add("shop purchase left an inconsistent run: " + describeRun(session));
    }
    if (session.gold() < 0) findings.add("negative gold after shopping");
    if (session.player().deckSize() < static_cast<std::size_t>(config().shop().minDeckSize()))
        findings.add("the shop removed below the minimum deck size");
    shop.leave();
}

// One whole run. With reloadEveryStage the application "quits" after every stage transition and continues
// from the save, so comparing its log with an uninterrupted run proves the save holds the whole future.
// `start` (optional) replaces "Chơi mới" by a run restored at a later stage, to reach the late fights often.
template <class App>
RunReport playRun(App& f, std::uint32_t gameSeed, std::uint32_t choiceSeed, Style style, bool reloadEveryStage,
                  Findings& findings, const RunSetup* start = nullptr) {
    RunReport report;
    Dice dice(choiceSeed);
    f.seed = gameSeed;
    const std::string id = "seed " + std::to_string(gameSeed) + "/" + std::to_string(choiceSeed);
    if (start != nullptr) {
        RunSetup setup = *start;
        setup.seed = gameSeed;
        app::StageFlow(f.run, f.saves, f.nav).startRun(makeRun(setup));
    } else {
        app::MainMenuController(f.app, f.run, f.nav).newRun();
    }
    const int firstStage = start != nullptr ? start->stage : 1;
    if (!f.saved() || f.saved()->currentStage() != firstStage) findings.add(id + ": the run was not saved at its start");

    while (!findings.any()) {
        const int stage = f.run.session().currentStage();
        const NodeType type = f.run.session().currentNode().nodeType();
        const std::string where = id + " stage " + std::to_string(stage);
        report.lastStage = stage;
        report.log.push_back("== " + describeRun(f.run.session()));

        app::MapController map(f.run, f.nav);
        if (map.select(stage + 1) != core::EnterResult::Locked && stage < 10) findings.add(where + ": next node open");
        if (map.select(stage) != core::EnterResult::Ok) findings.add(where + ": current node refused");

        if (core::isCombat(type)) {
            if (playBattle(f, dice, style, report, findings, where) == core::BattleOutcome::Defeat) {
                if (findings.any()) break;
                if (f.run.session().status() != core::RunStatus::Lost) findings.add(where + ": defeat not recorded");
                if (f.saved()) findings.add(where + ": the save survived a defeat");
                break;
            }
            if (f.run.session().currentStage() != stage) findings.add(where + ": stage moved before the reward");
            takeReward(f, dice, report);
        } else if (type == NodeType::EventTreasure) {
            visitEvent(f, dice, report);
        } else if (type == NodeType::RestSite) {
            visitRestSite(f, dice, findings);
        } else {
            visitShop(f, dice, report, findings);
        }

        const core::RunSession& session = f.run.session();
        if (!session.node(stage).isCompleted()) findings.add(where + ": node not marked completed");
        if (session.currentHp() < 1 || session.currentHp() > session.maxHp() || session.gold() < 0)
            findings.add(where + ": run left the stage with " + describeRun(session));
        if (session.isFinished()) {
            if (stage != 10 || session.status() != core::RunStatus::Won) findings.add(where + ": run ended early");
            if (f.saved()) findings.add(where + ": the save survived the final victory");
            break;
        }
        if (session.currentStage() != stage + 1)
            findings.add(where + ": stage went to " + std::to_string(session.currentStage()));

        // §4.3: the transition wrote exactly this run.
        const auto saved = f.saved();
        if (!saved) {
            findings.add(where + ": no save after the transition");
            break;
        }
        const std::string live = describeRun(session);  // potion slots included
        if (describeRun(services().runs().restore(*saved).session()) != live)
            findings.add(where + ": save differs from the run: " + live);

        if (reloadEveryStage) {
            f.run.end();
            app::MainMenuController menu(f.app, f.run, f.nav);
            menu.refresh();
            if (!menu.canContinue()) {
                findings.add(where + ": Continue disabled after an auto-save");
                break;
            }
            menu.continueRun();
            ++report.reloads;
            if (describeRun(f.run.session()) != live) findings.add(where + ": continued run differs: " + live);
        }
    }
    if (f.run.has()) {
        report.status = f.run.session().status();
        if (f.run.session().isFinished()) {
            const core::RunSummary summary = services().score().summarize(f.run.session());
            report.log.push_back("summary score=" + std::to_string(summary.score()) + " floors=" +
                                 std::to_string(summary.floorsCleared()) + " kills=" +
                                 std::to_string(summary.enemiesKilled()));
            if (summary.floorsCleared() != (summary.won() ? 10 : report.lastStage - 1))
                findings.add(id + ": summary floors do not match the map");
        }
    }
    return report;
}

// GreedyBot that audits the battle before each of its inputs, i.e. after every command the UI sent.
class AuditingGreedyBot final : public sim::GreedyBot {
public:
    using GreedyBot::GreedyBot;

    void onMap(app::MapController& map) override {
        const int stage = map.session().currentStage();
        if (stage != lastStage_ + 1) problems.push_back("map opened at stage " + std::to_string(stage));
        lastStage_ = stage;
        GreedyBot::onMap(map);
    }
    void onBattleStart() override {
        GreedyBot::onBattleStart();
        freshBattle_ = true;
    }
    app::InputSnapshot battleInput(const app::BattleController& battle, const core::RunSession& session) override {
        if (freshBattle_) deck_ = deckSignature(session.player());
        freshBattle_ = false;
        ++audits;
        std::string bad = battleViolations(battle.engine());
        if (deckSignature(session.player()) != deck_) bad += "the battle changed the master deck; ";
        if (battle.engine().phase() != BattlePhase::PlayerTurn) bad += "input requested outside PlayerTurn; ";
        if (!bad.empty()) problems.push_back("stage " + std::to_string(session.currentStage()) + ": " + bad);
        return GreedyBot::battleInput(battle, session);
    }

    std::vector<std::string> problems;
    long audits = 0;

private:
    int lastStage_ = 0;
    bool freshBattle_ = false;
    std::vector<std::pair<std::string, bool>> deck_;
};

}  // namespace

TEST_CASE("LOGIC-FUZZ 200 lượt chơi với bot đánh ngẫu nhiên hợp lệ: bất biến trận đấu và hành trình giữ sau MỌI lệnh") {
    Findings findings;
    long commands = 0;
    long lockedProbes = 0;
    std::map<int, int> endedAt;
    int won = 0;
    for (std::uint32_t seed = 1; seed <= 200 && !findings.any(); ++seed) {
        MemoryApp f;
        const RunReport report = playRun(f, seed, seed * 7919u, Style::RandomLegal, false, findings);
        commands += report.commands;
        lockedProbes += report.lockedProbes;
        ++endedAt[report.lastStage];
        won += report.status == core::RunStatus::Won ? 1 : 0;
        if (report.rejected != 0) findings.add("seed " + std::to_string(seed) + ": a legal command was refused");
    }
    CHECK_FALSE(findings.any());
    // The fuzz is only worth its name if it went deep: many commands, enemy turns, late stages, both endings.
    CHECK(commands > 20000);
    CHECK(lockedProbes > 2000);
    int reachedStage7 = 0;
    for (const auto& [stage, runs] : endedAt) reachedStage7 += stage >= 7 ? runs : 0;
    MESSAGE("random-legal bot: " << commands << " commands, " << won << "/200 wins, " << reachedStage7
                                 << " runs reached stage 7+");
    CHECK(reachedStage7 > 0);
    CHECK(endedAt.size() >= 3);
}

TEST_CASE("LOGIC-FUZZ 200 lượt chơi với bot phá rối (chỉ số sai - mục tiêu sai - ô trống): không crash - lệnh bị từ chối không đổi trạng thái") {
    Findings findings;
    long commands = 0;
    long rejected = 0;
    for (std::uint32_t seed = 1; seed <= 200 && !findings.any(); ++seed) {
        MemoryApp f;
        RunReport report;
        CHECK_NOTHROW(report = playRun(f, seed + 5000, seed * 104729u, Style::Chaos, false, findings));
        commands += report.commands;
        rejected += report.rejected;
    }
    CHECK_FALSE(findings.any());
    CHECK(commands > 20000);
    CHECK(rejected > 5000);
    MESSAGE("chaos bot: " << commands << " commands, " << rejected << " refused");
}

TEST_CASE("LOGIC-FUZZ 100 lượt chơi trọn vẹn với GreedyBot qua đúng luồng nhập liệu của giao diện: bất biến giữ ở mọi khung hình") {
    int won = 0;
    long audits = 0;
    for (std::uint32_t seed = 1; seed <= 100; ++seed) {
        CAPTURE(seed);
        TempDir dir;
        AuditingGreedyBot bot(services().content());
        // 0.45 s per frame: shorter than the phase banner, so the HUD still shows it for at least one frame.
        sim::HeadlessGame game(services(), dataDir(), dir.path(), seed, bot, 0.45f);
        int transitions = 0;
        std::string saveProblem;
        game.nav().listener = [&](const sim::NavCall& call) {
            if (call.op != "replace" || call.id != SceneId::Map) return;
            ++transitions;
            const auto saved = game.saves().readSnapshot();
            if (!saved || describeRun(services().runs().restore(*saved).session()) != describeRun(game.run().session()))
                saveProblem = "save.json differs from the run at stage " + std::to_string(call.stage);
        };
        REQUIRE(game.playRun(400000));
        audits += bot.audits;
        for (const std::string& problem : bot.problems) FAIL_CHECK(problem);
        CHECK(saveProblem.empty());
        const sim::RunLog& log = game.log();
        REQUIRE(log.summary);
        const bool victory = log.finalStatus == core::RunStatus::Won;
        won += victory ? 1 : 0;
        CHECK(log.summary->won() == victory);
        CHECK(log.summary->floorsCleared() == (victory ? 10 : log.finalStage - 1));
        CHECK(log.summary->bossDefeated() == victory);
        CHECK(transitions == (victory ? 10 : log.finalStage));  // new run + one per completed stage short of the end
        CHECK(game.saves().probe().status == infra::SaveStatus::Missing);  // a finished run leaves no save
        CHECK(log.rejectedCommands == 0);
        if (victory) CHECK(log.bossPhase2);
    }
    MESSAGE("GreedyBot: " << won << "/100 wins, " << audits << " audited inputs");
    CHECK(won >= 50);
    CHECK(won < 100);  // both endings are covered
    CHECK(audits > 10000);
}

TEST_CASE("LOGIC-FUZZ 120 lượt chơi từ tầng 8 với bộ bài mạnh: trận Boss 2 pha dưới bot ngẫu nhiên và bot phá rối") {
    RunSetup late = setupAt(8);
    late.hp = 70;
    late.gold = 150;
    late.deck = deckOf("quick_jab", 5, true);
    for (const char* id : {"bludgeon", "bludgeon", "iron_skin", "iron_skin", "shrug_it_off", "cleave", "blood_drain",
                           "inflame", "uppercut", "impervious"})
        late.deck.emplace_back(id, true);
    late.relics = {"lantern", "bronze_shield", "iron_anchor", "demon_blood"};
    late.potions = {"block_potion", "strength_potion", "fire_potion"};
    late.stats = core::RunStats(5, 1, false);

    Findings findings;
    int won = 0;
    int reachedBoss = 0;
    int sawPhase2 = 0;
    long commands = 0;
    for (std::uint32_t seed = 1; seed <= 120 && !findings.any(); ++seed) {
        MemoryApp f;
        const Style style = seed % 2 == 0 ? Style::Chaos : Style::RandomLegal;
        const RunReport report = playRun(f, seed + 900, seed * 2654435761u, style, seed % 3 == 0, findings, &late);
        commands += report.commands;
        won += report.status == core::RunStatus::Won ? 1 : 0;
        reachedBoss += report.lastStage == 10 ? 1 : 0;
        // A burst from above 75 HP to 0 inside one player turn legitimately skips phase 2 (the phase is
        // checked on the Boss's own turn), so phase 2 is counted, not demanded.
        int phaseEvents = 0;
        for (const std::string& event : report.log) phaseEvents += event.rfind("Phase:", 0) == 0 ? 1 : 0;
        if (phaseEvents > 1) findings.add("seed " + std::to_string(seed) + ": the Boss changed phase more than once");
        sawPhase2 += phaseEvents;
    }
    CHECK_FALSE(findings.any());
    MESSAGE("late-game bots: " << commands << " commands, " << won << "/120 wins, " << reachedBoss
                               << " Boss fights, " << sawPhase2 << " phase changes");
    CHECK(won > 0);
    CHECK(reachedBoss > 60);  // the Boss fight itself is what this case is for
    CHECK(sawPhase2 > 30);
}

TEST_CASE("LOGIC-FUZZ save.json bị sửa ngẫu nhiên 250 kiểu: hoặc bị coi là hỏng (Tiếp tục tắt) hoặc nạp ra một hành trình hợp lệ - không bao giờ crash") {
    const std::string valid = readFile(fixtureDir() / "saves" / "valid_stage4.json");
    REQUIRE_FALSE(valid.empty());
    const std::string alphabet = "{}[]\",:.-0123456789eE truefalsnl";
    Dice dice(20261214);
    int loaded = 0;
    int refused = 0;
    for (int round = 0; round < 250; ++round) {
        std::string text = valid;
        const std::size_t edits = 1 + dice.below(3);
        for (std::size_t edit = 0; edit < edits && !text.empty(); ++edit) {
            const std::size_t at = dice.below(text.size());
            switch (dice.below(6)) {
                case 0: text.erase(at, 1); break;
                case 1: text[at] = alphabet[dice.below(alphabet.size())]; break;
                case 2: text.insert(at, 1, alphabet[dice.below(alphabet.size())]); break;
                case 3: {  // grow a number: the most plausible way to get absurd but well-formed values
                    const std::size_t digit = text.find_first_of("0123456789", at);
                    if (digit != std::string::npos) text.insert(digit, 1, static_cast<char>('0' + dice.below(10)));
                    break;
                }
                case 4: {  // make a number negative
                    const std::size_t digit = text.find_first_of("0123456789", at);
                    if (digit != std::string::npos) text.insert(digit, 1, '-');
                    break;
                }
                default: {  // drop one line (a whole field or array element)
                    const std::size_t begin = text.rfind('\n', at);
                    const std::size_t end = text.find('\n', at);
                    if (begin != std::string::npos && end != std::string::npos && end > begin)
                        text.erase(begin, end - begin);
                    break;
                }
            }
        }
        CAPTURE(round);
        CAPTURE(text);
        AppFixture f;
        writeFile(f.saves.file(), text);
        app::MainMenuController menu(f.app, f.run, f.nav);
        REQUIRE_NOTHROW(menu.refresh());
        if (!menu.canContinue()) {
            ++refused;
            REQUIRE_NOTHROW(menu.continueRun());
            CHECK_FALSE(f.run.has());
            continue;
        }
        ++loaded;
        REQUIRE_NOTHROW(menu.continueRun());
        REQUIRE(f.run.has());
        // Whatever was accepted must be a run the game can actually play and save again.
        const core::RunSession& session = f.run.session();
        CHECK(session.currentStage() >= 1);
        CHECK(session.currentStage() <= 10);
        CHECK(session.currentHp() >= 1);
        CHECK(session.currentHp() <= session.maxHp());
        CHECK(session.gold() >= 0);
        CHECK(session.player().deckSize() >= 1);
        CHECK(session.stats().enemiesKilled() >= session.stats().elitesKilled());
        CHECK(f.saves.probe().status == infra::SaveStatus::Valid);
        if (session.currentNode().isCombat()) {
            app::BattleSession battle(f.run.session(), f.run.stageRandom(), services());
            REQUIRE_NOTHROW(battle.engine().startBattle());
            REQUIRE_NOTHROW(battle.engine().execute(core::EndTurnCommand()));
            CHECK(battleViolations(battle.engine()).empty());
        }
    }
    MESSAGE("mutated saves: " << loaded << " accepted, " << refused << " refused");
    CHECK(refused > 100);
    CHECK(loaded > 10);
}

TEST_CASE("LOGIC-DET cùng seed + cùng chuỗi hành động => nhật ký sự kiện giống hệt nhau") {
    Findings findings;
    for (std::uint32_t seed = 1; seed <= 25; ++seed) {
        CAPTURE(seed);
        MemoryApp first;
        MemoryApp second;
        const RunReport a = playRun(first, seed, seed + 31337u, Style::RandomLegal, false, findings);
        const RunReport b = playRun(second, seed, seed + 31337u, Style::RandomLegal, false, findings);
        CHECK(a.log.size() > 50);
        CHECK(a.log == b.log);
        CHECK(a.commands == b.commands);
        CHECK(a.status == b.status);
    }
    CHECK_FALSE(findings.any());
}

TEST_CASE("LOGIC-DET seed khác nhau => trận đấu và phần thưởng khác nhau (nhật ký thật sự phụ thuộc seed)") {
    Findings findings;
    std::set<std::vector<std::string>> logs;
    for (std::uint32_t seed = 1; seed <= 10; ++seed) {
        MemoryApp f;
        logs.insert(playRun(f, seed, 99u, Style::RandomLegal, false, findings).log);
    }
    CHECK_FALSE(findings.any());
    CHECK(logs.size() == 10);
}

TEST_CASE("LOGIC-SAVE thoát và Tiếp tục ở MỌI lần chuyển màn cho ra đúng trạng thái và đúng tương lai của lượt chơi liền mạch") {
    Findings findings;
    int reloads = 0;
    int deepest = 0;
    for (std::uint32_t seed = 1; seed <= 60; ++seed) {
        CAPTURE(seed);
        MemoryApp straight;
        MemoryApp resumed;
        const RunReport a = playRun(straight, seed, seed * 13u + 5u, Style::RandomLegal, false, findings);
        const RunReport b = playRun(resumed, seed, seed * 13u + 5u, Style::RandomLegal, true, findings);
        CHECK(b.reloads == (b.status == core::RunStatus::Won ? 9 : b.lastStage - 1));
        // Same encounters, same shuffles, same enemy moves, same rewards, same shop, same treasure, same ending.
        CHECK(a.log == b.log);
        CHECK(a.status == b.status);
        CHECK(a.lastStage == b.lastStage);
        reloads += b.reloads;
        deepest = deepest > b.lastStage ? deepest : b.lastStage;
    }
    CHECK_FALSE(findings.any());
    CHECK(reloads > 100);
    CHECK(deepest >= 7);
}

TEST_CASE("LOGIC-SAVE bình thuốc qua lưu / nạp: không mất - không nhân đôi - ở lại đúng ô dù có ô trống ở giữa") {
    RunSetup setup = setupAt(1, jabDeck());
    setup.potions = {"block_potion", "strength_potion", "fire_potion"};
    AppBattle b(setup);
    REQUIRE(b.engine().execute(core::UsePotionCommand(1)) == CommandResult::Ok);  // leaves a hole in the middle
    REQUIRE(b.fightToEnd() == core::BattleOutcome::Victory);
    b.finish();
    app::RewardController(b.fx.app, b.fx.run, b.fx.nav).confirm();
    const std::vector<std::string> carried = potionIds(b.session().player());
    REQUIRE(carried == std::vector<std::string>{"block_potion", "fire_potion"});
    REQUIRE(b.session().player().potionAt(1) == nullptr);
    const std::string before = describeRun(b.session());

    b.battle.reset();
    b.fx.run.end();
    app::MainMenuController menu(b.fx.app, b.fx.run, b.fx.nav);
    menu.refresh();
    REQUIRE(menu.canContinue());
    menu.continueRun();
    const core::Player& player = b.fx.run.session().player();
    CHECK(potionIds(player) == carried);
    CHECK(describeRun(b.fx.run.session()) == before);
    REQUIRE(player.potionAt(0) != nullptr);
    CHECK(player.potionAt(0)->id() == "block_potion");
    CHECK(player.potionAt(1) == nullptr);  // the hole stays where the player left it
    REQUIRE(player.potionAt(2) != nullptr);
    CHECK(player.potionAt(2)->id() == "fire_potion");
    CHECK(player.potionSlots() == 3);
    // Both potions still work after the reload, and the third slot can be filled again.
    app::BattleSession next(b.fx.run.session(), b.fx.run.stageRandom(), services());
    next.engine().startBattle();
    std::size_t used = 0;
    for (std::size_t slot = 0; slot < 3; ++slot) {
        if (player.potionAt(slot) == nullptr) continue;
        const bool targeted = player.potionAt(slot)->targeting() == core::Targeting::SingleEnemy;
        CHECK(next.engine().execute(core::UsePotionCommand(slot, targeted ? std::optional<std::size_t>(0)
                                                                          : std::nullopt)) == CommandResult::Ok);
        ++used;
    }
    CHECK(used == 2);
    CHECK(potionIds(player).empty());
}

TEST_CASE("LOGIC-SAVE cùng phép thử trên tệp save.json thật: ghi - đọc - tiếp tục ở mỗi lần chuyển màn") {
    Findings findings;
    int reloads = 0;
    for (std::uint32_t seed = 101; seed <= 112; ++seed) {
        CAPTURE(seed);
        DiskApp straight;
        DiskApp resumed;
        const RunReport a = playRun(straight, seed, seed * 3u, Style::RandomLegal, false, findings);
        const RunReport b = playRun(resumed, seed, seed * 3u, Style::RandomLegal, true, findings);
        CHECK(a.log == b.log);
        CHECK(a.status == b.status);
        reloads += b.reloads;
        // Whatever the ending, a finished run leaves no save.json behind.
        CHECK(straight.fx.saves.probe().status == infra::SaveStatus::Missing);
        CHECK_FALSE(std::filesystem::exists(resumed.fx.saves.file()));
    }
    CHECK_FALSE(findings.any());
    CHECK(reloads > 12);
}

TEST_CASE("LOGIC-DET cùng seed và cùng tầng => cùng quái - cùng thưởng - cùng cửa hàng - cùng rương dù mở lại bao nhiêu lần") {
    for (std::uint32_t seed = 1; seed <= 10; ++seed) {
        CAPTURE(seed);
        std::vector<std::string> first;
        for (int round = 0; round < 2; ++round) {
            std::vector<std::string> seen;
            {
                AppFixture f;
                RunSetup setup = setupAt(7);
                setup.seed = seed;
                setup.gold = round * 500;  // gold must not influence the stock
                f.startAt(setup);
                app::ShopController shop(f.app, f.run, f.nav);
                std::string line = "shop";
                for (std::size_t i = 0; i < shop.offerCount(); ++i)
                    line += " " + shop.offer(i).id() + "@" + std::to_string(shop.offer(i).price());
                seen.push_back(line);
            }
            {
                AppFixture f;
                RunSetup setup = setupAt(3);
                setup.seed = seed;
                f.startAt(setup);
                app::EventController event(f.app, f.run, f.nav);
                seen.push_back(event.optionLabels().at(0));
            }
            for (const int stage : {1, 6}) {
                AppFixture f;
                RunSetup setup = setupAt(stage);
                setup.seed = seed;
                setup.hp = 80 - round * 30;  // nor may the player's HP influence the loot
                f.startAt(setup);
                f.run.session().recordVictory(1);
                app::RewardController reward(f.app, f.run, f.nav);
                app::RewardController reopened(f.app, f.run, f.nav);  // the screen rebuilt: no reroll
                CHECK(reward.reward().cardChoices() == reopened.reward().cardChoices());
                CHECK(reward.reward().gold() == reopened.reward().gold());
                CHECK(reward.reward().relicId() == reopened.reward().relicId());
                std::string line = std::to_string(reward.reward().gold());
                for (const std::string& id : reward.reward().cardChoices()) line += "," + id;
                seen.push_back(line + "," + reward.reward().relicId().value_or("-"));
            }
            {
                RunSetup setup = setupAt(4, deckOf("defend", 10));
                setup.seed = seed;
                StageBattle b(setup);
                for (int turn = 0; turn < 4; ++turn) REQUIRE(b.endTurn() == CommandResult::Ok);
                std::string line;
                for (const std::string& event : b.observer.events()) line += event + ";";
                seen.push_back(line);
            }
            if (round == 0)
                first = seen;
            else
                CHECK(seen == first);
        }
    }
}

// ---------------------------------------------------------------- announced intent = real damage ----------------

TEST_CASE("LOGIC-INTENT ý định hiển thị trước lượt quái bằng đúng sát thương thực nhận - kể cả lượt Vulnerable của người chơi sắp hết") {
    StageBattle b(setupAt(8, deckOf("defend", 10)));
    REQUIRE(b.endTurn() == CommandResult::Ok);  // Lời nguyền độc: Vulnerable 2 on the player
    // Two stacks: one is left when Tia độc lands, so 8 x 1.5 = 12 is both announced and dealt.
    CHECK(b.engine().previewIntentDamage(0) == 12);
    CHECK(b.hpLostOverEnemyTurn() == 12);
    // One stack: it runs out at the end of the player's own turn, before the bolt lands. The bolt deals 8,
    // so the intent shown during this turn must say 8 as well.
    REQUIRE(stacksOf(b.player(), core::StatusType::Vulnerable) == 1);
    const int announced = b.engine().previewIntentDamage(0);
    const int dealt = b.hpLostOverEnemyTurn();
    CHECK(dealt == 8);
    CHECK(announced == dealt);
}

TEST_CASE("LOGIC-INTENT mọi màn chiến đấu x 25 seed x bot ngẫu nhiên: tổng ý định tấn công đã báo = máu thực mất sau Giáp") {
    int checkedTurns = 0;
    int mismatches = 0;
    std::string firstMismatch;
    for (const int stage : {1, 2, 4, 6, 8, 10}) {
        for (std::uint32_t seed = 1; seed <= 25; ++seed) {
            RunSetup setup = setupAt(stage);
            setup.seed = seed;
            StageBattle b(setup);
            Dice dice(seed * 31u + static_cast<std::uint32_t>(stage));
            for (int step = 0; step < 400 && !b.engine().outcome(); ++step) {
                const Action action = choose(b.engine(), dice, Style::RandomLegal, false);
                if (action.kind != Action::Kind::EndTurn) {
                    REQUIRE(run(b.engine(), action) == CommandResult::Ok);
                    continue;
                }
                int announced = 0;
                for (std::size_t i = 0; i < b.engine().enemyCount(); ++i)
                    if (b.enemy(i).isAlive())
                        announced += b.engine().previewIntentDamage(i) * b.enemy(i).nextIntent().hits();
                const int hp = b.player().currentHp();
                const int expectedLoss = announced > b.player().block() ? announced - b.player().block() : 0;
                const std::size_t phaseEvents = b.observer.count("Phase:" + b.enemy(0).name() + ":2");
                REQUIRE(run(b.engine(), action) == CommandResult::Ok);
                // The Boss replaces its announced move when it enrages: that turn is announced by the banner.
                if (b.observer.count("Phase:" + b.enemy(0).name() + ":2") != phaseEvents) continue;
                ++checkedTurns;
                const int lost = hp - b.player().currentHp();
                const bool matches = b.player().isAlive() ? lost == expectedLoss : expectedLoss >= hp;
                if (matches) continue;
                ++mismatches;
                if (firstMismatch.empty())
                    firstMismatch = "stage " + std::to_string(stage) + " seed " + std::to_string(seed) + " turn " +
                                    std::to_string(b.engine().turnCount() - 1) + ": announced HP loss " +
                                    std::to_string(expectedLoss) + ", real " + std::to_string(lost);
            }
        }
    }
    CHECK(checkedTurns > 500);
    CHECK_MESSAGE(mismatches == 0, firstMismatch);
}
