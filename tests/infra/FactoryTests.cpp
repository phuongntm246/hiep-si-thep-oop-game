#include <memory>
#include <optional>
#include <string>
#include <stdexcept>
#include <vector>

#include "doctest/doctest.h"
#include "game/core/CombatEngine.h"
#include "game/core/Random.h"
#include "run/RunTestSupport.h"
#include "support/FakeCombatContext.h"
#include "support/RecordingObserver.h"

using namespace game::core;
using namespace game::infra;
using namespace game::test;

namespace {

// Test-only effect: grants twice its value as Block. Registered without touching CardFactory (OCP).
class DoubleBlockEffect final : public ICardEffect {
public:
    explicit DoubleBlockEffect(int amount) : amount_(amount) {}
    void execute(Combatant& source, Combatant* /*target*/, ICombatContext& ctx) const override {
        ctx.gainBlock(source, 2 * amount_);
    }

private:
    int amount_;
};

class DoubleBlockCreator final : public IEffectCreator {
public:
    std::unique_ptr<ICardEffect> create(const EffectSpec& spec) const override {
        return std::make_unique<DoubleBlockEffect>(spec.value());
    }
};

// A player + enemies + engine for one battle with real content; the rng outlives the enemies.
struct RealBattle {
    explicit RealBattle(int stage) : run(makeRun(stageSetup(stage))) {
        enemies = services().enemies().createEncounter(run.session().node(stage), rng);
        std::vector<Enemy*> raw;
        for (auto& enemy : enemies) raw.push_back(enemy.get());
        engine = std::make_unique<CombatEngine>(run.session().player(), raw, rng, services().content().config().combat());
    }
    static RunSetup stageSetup(int stage) {
        RunSetup setup;
        setup.stage = stage;
        return setup;
    }
    const Player& player() const { return run.session().player(); }

    infra::RunBundle run;
    Random rng{7};
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::unique_ptr<CombatEngine> engine;
};

}  // namespace

TEST_CASE("Registry_CustomTypeAddedWithoutEditingFactory") {
    TempDir dir;
    for (const auto& entry : std::filesystem::directory_iterator(dataDir()))
        std::filesystem::copy_file(entry.path(), dir / entry.path().filename().string());
    std::string cards = readFile(dir / "cards.json");
    const std::string from = R"({"type": "block", "value": 5, "target": "self"})";
    cards.replace(cards.find(from), from.size(), R"({"type": "doubleBlock", "value": 5, "target": "self"})");
    writeFile(dir / "cards.json", cards);

    CHECK_THROWS_AS(ContentDatabase::loadFrom(dir.path()), DataLoadError);  // unknown to the default registry

    EffectRegistry effects = EffectRegistry::withDefaults();
    effects.add("doubleBlock", std::make_unique<DoubleBlockCreator>());
    const AiRegistry ais = AiRegistry::withDefaults();
    const std::unique_ptr<ContentDatabase> db = ContentDatabase::loadFrom(dir.path(), effects, ais);
    const CardFactory factory(*db, effects);

    std::unique_ptr<Card> defend = factory.createCard("defend", false);
    Player player("Hero", 80, 80, 3, 0, 0);
    FakeCombatContext ctx(player, {}, db->config().combat());
    defend->play(player, nullptr, ctx);
    CHECK(player.block() == 10);
}

TEST_CASE("Registry_RejectsDuplicateAndUnknownTypes") {
    EffectRegistry effects = EffectRegistry::withDefaults();
    CHECK(effects.has("damage"));
    CHECK_FALSE(effects.has("doubleBlock"));
    CHECK_THROWS_AS(effects.add("damage", std::make_unique<DoubleBlockCreator>()), std::invalid_argument);
    CHECK_THROWS_AS(effects.create(EffectSpec("doubleBlock", 1, 1, EffectTarget::Self)), std::out_of_range);
    CHECK_THROWS_AS(effects.create(EffectSpec("block", 1, 2, EffectTarget::Self)), std::invalid_argument);
    CHECK_FALSE(effects.usesTarget("draw"));
    CHECK(effects.usesTarget("damage"));

    AiRegistry ais = AiRegistry::withDefaults();
    CHECK(ais.has("phased"));
    CHECK_THROWS_AS(ais.add("sequence", std::make_unique<SequenceAiCreator>()), std::invalid_argument);
}

TEST_CASE("CardFactory_UpgradedFlagAppliesUpgradedVersion") {
    const CardFactory& cards = services().cards();
    const std::unique_ptr<Card> base = cards.createCard("seeing_red", false);
    const std::unique_ptr<Card> plus = cards.createCard("seeing_red", true);
    CHECK_FALSE(base->isUpgraded());
    CHECK(base->cost() == 1);
    CHECK(base->title() == "Seeing Red");
    CHECK(plus->isUpgraded());
    CHECK(plus->cost() == 0);
    CHECK(plus->title() == "Seeing Red+");
    CHECK_FALSE(plus->canUpgrade());
    CHECK(base->exhausts());
    CHECK(base->targeting() == Targeting::Self);
    CHECK(base->rarity() == Rarity::Uncommon);

    Player player("Hero", 80, 80, 3, 0, 0);
    Random rng(1);
    std::unique_ptr<Enemy> slime = services().enemies().create("slime_small", rng);
    FakeCombatContext ctx(player, {slime.get()}, services().content().config().combat());
    cards.createCard("bash", false)->play(player, slime.get(), ctx);
    CHECK(slime->currentHp() == 22);
    CHECK(slime->findStatus(StatusType::Vulnerable)->stacks() == 2);

    std::unique_ptr<Enemy> other = services().enemies().create("slime_small", rng);
    cards.createCard("bash", true)->play(player, other.get(), ctx);
    CHECK(other->currentHp() == 20);
    CHECK(other->findStatus(StatusType::Vulnerable)->stacks() == 3);
    CHECK_THROWS_AS(cards.createCard("nope", false), std::out_of_range);
}

TEST_CASE("ItemFactories_BuildRelicsAndPotionsFromData") {
    const std::unique_ptr<Relic> relic = services().relics().createRelic("demon_blood");
    CHECK(relic->name() == "Máu Quỷ");
    CHECK(relic->trigger() == RelicTrigger::OnBattleWon);

    Player player("Hero", 80, 50, 3, 0, 0);
    FakeCombatContext ctx(player, {}, services().content().config().combat());
    relic->onTrigger(RelicTrigger::OnBattleWon, player, ctx);
    CHECK(player.currentHp() == 56);

    const std::unique_ptr<Potion> potion = services().potions().createPotion("health_potion");
    CHECK(potion->name() == "Bình Máu");
    potion->use(player, nullptr, ctx);
    CHECK(player.currentHp() == 76);
    CHECK_THROWS_AS(services().relics().createRelic("nope"), std::out_of_range);
    CHECK_THROWS_AS(services().potions().createPotion("nope"), std::out_of_range);
}

TEST_CASE("EnemyFactory_BuildsEncounterFromStage") {
    Random rng(3);
    const infra::RunBundle run = services().runs().newRun(1);
    const auto goblins = services().enemies().createEncounter(run.session().node(4), rng);
    REQUIRE(goblins.size() == 2);
    for (const auto& goblin : goblins) {
        CHECK(goblin->name() == "Goblin Trinh Sát");
        CHECK(goblin->maxHp() == 22);
    }
    CHECK_THROWS_AS(services().enemies().createEncounter(run.session().node(5), rng), std::invalid_argument);
}

TEST_CASE("EnemyFactory_SlimeAlternatesAttackAndBlock") {
    RealBattle battle(1);
    battle.engine->startBattle();
    CHECK(battle.enemies[0]->nextIntent().baseDamage() == 6);
    battle.engine->execute(game::core::EndTurnCommand{});
    CHECK(battle.player().currentHp() == 74);
    CHECK(battle.enemies[0]->nextIntent().type() == IntentType::Defend);
}

TEST_CASE("EnemyFactory_CultistAttacksGrow7_9_11") {
    RealBattle battle(2);
    battle.engine->startBattle();
    const std::vector<int> expectedHp{80, 73, 64, 53};  // ritual, then 5+2, 5+4, 5+6
    for (int expected : expectedHp) {
        battle.engine->execute(game::core::EndTurnCommand{});
        CHECK(battle.player().currentHp() == expected);
    }
}

TEST_CASE("EnemyFactory_BuildsPhasedBossWithThreshold75") {
    RealBattle battle(10);
    Enemy& boss = *battle.enemies[0];
    CHECK(boss.maxHp() == 150);
    battle.engine->startBattle();
    CHECK(boss.nextIntent().baseDamage() == 14);  // phase 1 opens with Hắc Kiếm

    boss.takeDamage(74);  // 76 HP: still phase 1
    battle.engine->execute(game::core::EndTurnCommand{});
    CHECK(battle.player().currentHp() == 80 - 14);
    CHECK(boss.strength() == 0);

    battle.engine->execute(game::core::EndTurnCommand{});  // phase 1 shadow wall
    boss.clearBlock();
    boss.takeDamage(1);  // 75 HP: phase 2 starts on its next move
    battle.engine->execute(game::core::EndTurnCommand{});
    CHECK(boss.strength() == 4);
    CHECK(battle.player().currentHp() == 80 - 14 - 24);  // Cuồng Nộ: 20 base + 4 Strength
}

// UC05 extend through the real engine, EnemyTurnState and the shipped dark_lord data: at HP <= 75 the boss gains
// 4 Strength once, its planned move is replaced, observers hear the phase change and then the new intent, and
// the Strength carries into later turns (24, 24, then 15 Block).
TEST_CASE("Engine_BossPhaseTwo_RealData_StrengthOnceIntentReplacedEventsRaised") {
    RealBattle battle(10);
    RecordingObserver observer;
    battle.engine->attach(observer);
    Enemy& boss = *battle.enemies[0];
    battle.engine->startBattle();
    REQUIRE(boss.nextIntent().baseDamage() == 14);  // phase 1 planned Hắc Kiếm

    std::optional<int> intentAtPhaseEvent;
    observer.hook = [&](const std::string& event) {
        if (event == "Phase:" + boss.name() + ":2") intentAtPhaseEvent = boss.nextIntent().baseDamage();
    };
    boss.takeDamage(75);  // HP 75: inclusive threshold
    battle.engine->execute(EndTurnCommand{});

    REQUIRE(observer.count("Phase:" + boss.name() + ":2") == 1);
    CHECK(intentAtPhaseEvent == 20);  // Cuồng Nộ replaced Hắc Kiếm before observers were told
    const long phaseAt = observer.indexOf("Phase:" + boss.name() + ":2");
    CHECK(observer.events().at(static_cast<std::size_t>(phaseAt) + 1) == "Intent:" + boss.name());
    CHECK(phaseAt < observer.indexOf("Hp:" + battle.player().name() + ":80->56"));
    CHECK(boss.strength() == 4);
    CHECK(battle.player().currentHp() == 56);  // 20 + 4, not the planned 14

    CHECK(battle.engine->previewIntentDamage(0) == 24);  // second Cuồng Nộ, Strength included
    battle.engine->execute(EndTurnCommand{});
    CHECK(battle.player().currentHp() == 32);
    CHECK(boss.nextIntent().type() == IntentType::Defend);
    battle.engine->execute(EndTurnCommand{});
    CHECK(boss.block() == 15);
    CHECK(battle.player().currentHp() == 32);
    CHECK(boss.strength() == 4);  // granted once only
    CHECK(observer.count("Phase:" + boss.name() + ":2") == 1);
    CHECK(battle.engine->previewIntentDamage(0) == 24);
}

TEST_CASE("RunFactory_RestorePreservesDeckOrderAndUpgradeFlags") {
    RunSetup setup;
    setup.deck = {DeckEntry("bash", true), DeckEntry("strike", false), DeckEntry("twin_strike", true),
                  DeckEntry("defend", false), DeckEntry("strike", true)};
    setup.relics = {"iron_anchor", "lantern"};
    setup.potions = {"fire_potion", "health_potion"};
    setup.stage = 6;
    setup.hp = 33;
    setup.maxHp = 80;
    setup.gold = 7;
    const infra::RunBundle run = makeRun(setup);
    const RunSession& session = run.session();

    REQUIRE(session.player().deckSize() == 5);
    for (std::size_t i = 0; i < 5; ++i) {
        CHECK(session.player().cardAt(i).id() == setup.deck[i].cardId());
        CHECK(session.player().cardAt(i).isUpgraded() == setup.deck[i].upgraded());
    }
    CHECK(session.player().cardAt(2).title() == "Twin Strike+");
    CHECK(session.player().relicAt(0).id() == "iron_anchor");
    CHECK(session.player().relicAt(1).id() == "lantern");
    CHECK(potionIds(session.player()) == setup.potions);
    CHECK(session.currentStage() == 6);
    CHECK(session.currentHp() == 33);
    CHECK(session.gold() == 7);
    CHECK(session.seed() == setup.seed);
}

TEST_CASE("RunFactory_RestoreRejectsWhatTheConfigCannotHold") {
    RunSetup tooMany;
    tooMany.potions = {"health_potion", "health_potion", "health_potion", "health_potion"};
    CHECK_THROWS_AS(makeRun(tooMany), std::invalid_argument);

    RunSetup duplicate;
    duplicate.relics = {"lantern", "lantern"};
    CHECK_THROWS_AS(makeRun(duplicate), std::invalid_argument);

    RunSetup unknown;
    unknown.deck = {DeckEntry("ghost", false)};
    CHECK_THROWS_AS(makeRun(unknown), std::out_of_range);

    RunSetup stage;
    stage.stage = 11;
    CHECK_THROWS_AS(makeRun(stage), std::out_of_range);
}

TEST_CASE("RunBundle_MoveAssignmentReplacesRun") {
    infra::RunBundle current = services().runs().newRun(1);
    current = services().runs().newRun(2);
    CHECK(current.session().seed() == 2);
    CHECK(current.session().node(1).stageIndex() == 1);
}
