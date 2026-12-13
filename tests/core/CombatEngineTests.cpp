#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "doctest/doctest.h"
#include "game/core/CombatEngine.h"
#include "support/FakeRandom.h"
#include "support/RecordingObserver.h"
#include "support/TestBuilders.h"

using namespace game::core;
using namespace game::test;

namespace {

// One battle: owns the player, enemies, rng and observer; the engine is destroyed first.
// FakeRandom is unscripted, so every shuffle is the identity and draws take the LAST added card first.
struct Battle {
    explicit Battle(int hp = 80) : player("Hero", 80, hp, 3, 99, 3) {}

    template <class Factory>
    void addCards(int n, Factory make) {
        for (int i = 0; i < n; ++i) player.addCard(make());
    }

    CombatEngine& start() {
        std::vector<Enemy*> raw;
        for (auto& e : enemies) raw.push_back(e.get());
        engine = std::make_unique<CombatEngine>(player, raw, rng, standardRules());
        engine->attach(observer);
        engine->startBattle();
        return *engine;
    }

    std::size_t hand() const { return engine->deck().size(Pile::Hand); }
    std::size_t pile(Pile p) const { return engine->deck().size(p); }

    FakeRandom rng;
    Player player;
    std::vector<std::unique_ptr<Enemy>> enemies;
    RecordingObserver observer;
    std::unique_ptr<CombatEngine> engine;
};

}  // namespace

TEST_CASE("Start_TurnOne_Draws5_Energy3_IntentsSet_EventsOrder") {
    Battle b;
    b.addCards(5, strike);
    b.addCards(4, defend);
    b.addCards(1, bash);
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    CHECK(engine.phase() == BattlePhase::PlayerTurn);
    CHECK(engine.turnCount() == 1);
    CHECK(b.hand() == 5);
    CHECK(b.pile(Pile::Draw) == 5);
    CHECK(engine.player().currentEnergy() == 3);
    CHECK(engine.deck().cardAt(Pile::Hand, 0).id() == "bash");
    CHECK(engine.enemy(0).nextIntent().type() == IntentType::Attack);
    CHECK(engine.previewIntentDamage(0) == 6);
    CHECK_FALSE(engine.outcome().has_value());

    const RecordingObserver& o = b.observer;
    const long energy = o.indexOf("Energy:3/3");
    const long intent = o.indexOf("Intent:Slime");
    const long hand = o.indexOf("Hand");
    const long turn = o.indexOf("TurnStarted:Player:1");
    REQUIRE(energy >= 0);
    CHECK(energy < intent);
    CHECK(intent < hand);
    CHECK(hand < turn);
    CHECK(turn == static_cast<long>(o.events().size()) - 1);
}

TEST_CASE("PlayCard_NotEnoughEnergy_Rejected_HandUnchanged") {
    Battle b;
    b.addCards(5, [] { return costly(4); });
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    CHECK_FALSE(engine.canPlay(0));
    CHECK(engine.execute(PlayCardCommand(0, 0)) == CommandResult::NotEnoughEnergy);
    CHECK(b.hand() == 5);
    CHECK(engine.player().currentEnergy() == 3);
    CHECK(engine.enemy(0).currentHp() == 30);
    CHECK(b.observer.has("Rejected:" + std::to_string(static_cast<int>(CommandResult::NotEnoughEnergy))));
}

TEST_CASE("PlayCard_InvalidTarget_DeadEnemy_Rejected") {
    Battle b;
    b.addCards(10, strike);
    b.enemies.push_back(slime(6));
    b.enemies.push_back(slime(30));
    CombatEngine& engine = b.start();

    REQUIRE(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);
    REQUIRE_FALSE(engine.enemy(0).isAlive());

    CHECK(engine.execute(PlayCardCommand(0, 0)) == CommandResult::InvalidTarget);  // dead
    CHECK(engine.execute(PlayCardCommand(0, 7)) == CommandResult::InvalidTarget);  // no such enemy
    CHECK(engine.execute(PlayCardCommand(0)) == CommandResult::InvalidTarget);     // no target
    CHECK(engine.execute(PlayCardCommand(9, 1)) == CommandResult::InvalidCard);
    CHECK(b.hand() == 4);
    CHECK(engine.player().currentEnergy() == 2);
}

TEST_CASE("PlayCard_SpendsEnergy_MovesToDiscard") {
    Battle b;
    b.addCards(10, strike);
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    CHECK(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);
    CHECK(engine.player().currentEnergy() == 2);
    CHECK(b.hand() == 4);
    CHECK(b.pile(Pile::Discard) == 1);
    CHECK(engine.enemy(0).currentHp() == 24);
    CHECK(b.observer.has("CardPlayed:strike"));
    CHECK(b.observer.has("Hp:Slime:30->24"));
}

TEST_CASE("PlayCard_PowerExhausts") {
    Battle b;
    b.addCards(9, strike);
    b.addCards(1, inflame);
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    REQUIRE(engine.deck().cardAt(Pile::Hand, 0).id() == "inflame");
    CHECK(engine.execute(PlayCardCommand(0)) == CommandResult::Ok);
    CHECK(engine.player().strength() == 2);
    CHECK(b.pile(Pile::Exhaust) == 1);
    CHECK(b.pile(Pile::Discard) == 0);
}

TEST_CASE("PlayCard_KillsLastEnemy_VictoryAndRelicHeal") {
    Battle b(50);
    b.addCards(10, strike);
    b.player.addRelic(relic("mau_quy", RelicTrigger::OnBattleWon, std::make_unique<HealEffect>(6, EffectTarget::Self)));
    b.enemies.push_back(slime(6));
    CombatEngine& engine = b.start();

    CHECK(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);

    CHECK(engine.phase() == BattlePhase::Victory);
    CHECK(engine.outcome() == std::optional<BattleOutcome>(BattleOutcome::Victory));
    CHECK(engine.player().currentHp() == 56);
    CHECK(engine.enemiesDefeated() == 1);
    CHECK(b.observer.indexOf("Defeated:Slime") < b.observer.indexOf("BattleEnded:Victory"));
}

// UC03 + UC06: a self-damaging card that kills the player ends the battle on the player's own turn. The card's
// later effects still run (effects resolve in order), then the end check turns it into a Defeat.
TEST_CASE("PlayCard_SelfDamageKillsPlayer_DefeatOnOwnTurn") {
    Battle b(5);
    b.addCards(10, [] {
        return std::make_unique<Card>("offering", "Offering", CardType::Skill, Rarity::Rare, Targeting::Self,
                                      CardVersion(0, true, "Lose 6 HP, gain 2 energy",
                                                  effects(std::make_unique<LoseHpEffect>(6, EffectTarget::Self),
                                                          std::make_unique<GainEnergyEffect>(2))),
                                      std::nullopt);
    });
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    CHECK(engine.execute(PlayCardCommand(0)) == CommandResult::Ok);

    CHECK_FALSE(engine.player().isAlive());
    CHECK(engine.player().currentEnergy() == 5);  // the effect after the lethal one still ran
    CHECK(engine.phase() == BattlePhase::Defeat);
    CHECK(engine.outcome() == std::optional<BattleOutcome>(BattleOutcome::Defeat));
    CHECK(b.observer.indexOf("Hp:Hero:5->0") < b.observer.indexOf("BattleEnded:Defeat"));
    CHECK_FALSE(b.observer.has("TurnStarted:Enemy:1"));  // the enemies never act
    CHECK(engine.enemy(0).currentHp() == 30);
    CHECK(engine.execute(PlayCardCommand(0)) == CommandResult::BattleOver);
}

TEST_CASE("PlayCard_DuringEnemyOrOver_Rejected") {
    Battle b;
    b.addCards(10, strike);
    b.enemies.push_back(slime(6));
    std::vector<Enemy*> raw{b.enemies[0].get()};
    CombatEngine engine(b.player, raw, b.rng, standardRules());

    CHECK(engine.execute(PlayCardCommand(0, 0)) == CommandResult::NotPlayerTurn);  // not started
    CHECK_FALSE(engine.canUsePotions());

    std::vector<CommandResult> duringEnemyTurn;
    RecordingObserver reentrant;
    reentrant.hook = [&](const std::string& event) {
        if (event != "TurnStarted:Enemy:1") return;
        duringEnemyTurn.push_back(engine.execute(PlayCardCommand(0, 0)));
        duringEnemyTurn.push_back(engine.execute(UsePotionCommand(0)));
        duringEnemyTurn.push_back(engine.execute(EndTurnCommand{}));
        duringEnemyTurn.push_back(engine.canUsePotions() ? CommandResult::Ok : CommandResult::NotPlayerTurn);
    };
    engine.attach(reentrant);
    engine.startBattle();
    REQUIRE(engine.execute(EndTurnCommand{}) == CommandResult::Ok);

    CHECK(duringEnemyTurn == std::vector<CommandResult>(4, CommandResult::NotPlayerTurn));
    CHECK(engine.phase() == BattlePhase::PlayerTurn);
    CHECK(engine.turnCount() == 2);

    REQUIRE(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);  // kills the slime
    REQUIRE(engine.phase() == BattlePhase::Victory);
    CHECK(engine.execute(PlayCardCommand(0, 0)) == CommandResult::BattleOver);
    CHECK(engine.execute(UsePotionCommand(0)) == CommandResult::BattleOver);
    CHECK(engine.execute(EndTurnCommand{}) == CommandResult::BattleOver);
    CHECK_FALSE(engine.canPlay(0));
    engine.detach(reentrant);
}

TEST_CASE("DrawEffect_DoesNotReshufflePlayedCard") {
    Battle b;
    b.addCards(4, strike);
    b.addCards(1, [] { return drawCard(1); });  // hand: draw, strike x4; draw pile empty
    b.enemies.push_back(slime(100));
    CombatEngine& engine = b.start();
    REQUIRE(b.pile(Pile::Draw) == 0);

    SUBCASE("nothing to reshuffle") {
        CHECK(engine.execute(PlayCardCommand(0)) == CommandResult::Ok);
        CHECK(b.hand() == 4);
        CHECK(b.pile(Pile::Draw) == 0);
        CHECK(b.pile(Pile::Discard) == 1);
        CHECK(engine.deck().cardAt(Pile::Discard, 0).id() == "draw");
    }
    SUBCASE("reshuffle holds only the earlier discard") {
        REQUIRE(engine.execute(PlayCardCommand(1, 0)) == CommandResult::Ok);  // a strike to discard
        CHECK(engine.execute(PlayCardCommand(0)) == CommandResult::Ok);
        CHECK(b.hand() == 4);  // 3 strikes + the reshuffled strike
        for (std::size_t i = 0; i < b.hand(); ++i) CHECK(engine.deck().cardAt(Pile::Hand, i).id() == "strike");
        REQUIRE(b.pile(Pile::Discard) == 1);
        CHECK(engine.deck().cardAt(Pile::Discard, 0).id() == "draw");
        CHECK(b.observer.has("Reshuffle"));
    }
}

TEST_CASE("EndTurn_DiscardsHand_TicksPlayerStatuses_EnemiesAct_NewTurn") {
    Battle b;
    b.addCards(9, strike);
    b.addCards(1, [] { return statusCard(StatusType::Weak, 2, EffectTarget::Self); });
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    REQUIRE(engine.execute(PlayCardCommand(0)) == CommandResult::Ok);
    REQUIRE(engine.player().findStatus(StatusType::Weak)->stacks() == 2);

    CHECK(engine.execute(EndTurnCommand{}) == CommandResult::Ok);

    CHECK(engine.player().findStatus(StatusType::Weak)->stacks() == 1);
    CHECK(engine.player().currentHp() == 74);
    CHECK(engine.phase() == BattlePhase::PlayerTurn);
    CHECK(engine.turnCount() == 2);
    CHECK(b.hand() == 5);
    CHECK(b.pile(Pile::Draw) == 0);
    CHECK(b.pile(Pile::Discard) == 5);
    CHECK(engine.player().currentEnergy() == 3);
    CHECK(engine.enemy(0).nextIntent().type() == IntentType::Defend);
    CHECK(b.observer.indexOf("TurnStarted:Enemy:1") < b.observer.indexOf("TurnStarted:Player:2"));
}

TEST_CASE("EnemyTurn_ClearsEnemyBlockBeforeMove") {
    Battle b;
    b.addCards(10, strike);
    b.enemies.push_back(loopEnemy("Wall", 40, moves(defendMove(5))));
    CombatEngine& engine = b.start();

    engine.execute(EndTurnCommand{});
    CHECK(engine.enemy(0).block() == 5);  // kept through the player's turn
    engine.execute(EndTurnCommand{});
    CHECK(engine.enemy(0).block() == 5);  // cleared, then 5 again (not 10)
}

TEST_CASE("EnemyTurn_PlayerBlockPersistsThroughEnemyTurn_ClearedNextTurn") {
    Battle b;
    b.addCards(10, defend);
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    REQUIRE(engine.execute(PlayCardCommand(0)) == CommandResult::Ok);
    REQUIRE(engine.player().block() == 5);
    engine.execute(EndTurnCommand{});

    CHECK(engine.player().currentHp() == 79);  // 6 damage, 5 blocked
    CHECK(engine.player().block() == 0);
    CHECK(b.observer.has("Block:Hero:0"));
}

TEST_CASE("EnemyLoop_BreaksOnPlayerDeath_SecondEnemyDoesNotAct_Defeat") {
    Battle b(5);
    b.addCards(10, strike);
    b.enemies.push_back(loopEnemy("Brute", 30, moves(attackMove(10))));
    b.enemies.push_back(loopEnemy("Shaman", 30, moves(buffMove(2))));
    CombatEngine& engine = b.start();

    CHECK(engine.execute(EndTurnCommand{}) == CommandResult::Ok);

    CHECK(engine.phase() == BattlePhase::Defeat);
    CHECK(engine.outcome() == std::optional<BattleOutcome>(BattleOutcome::Defeat));
    CHECK(engine.enemy(1).strength() == 0);
    CHECK(b.observer.has("BattleEnded:Defeat"));
    CHECK_FALSE(b.observer.has("TurnStarted:Player:2"));
    CHECK(engine.execute(EndTurnCommand{}) == CommandResult::BattleOver);
}

TEST_CASE("EnemyVulnerableFromBash_LastsTwoPlayerTurns") {
    Battle b;
    b.addCards(9, strike);
    b.addCards(1, bash);
    b.enemies.push_back(loopEnemy("Target", 100, moves(attackMove(1))));
    CombatEngine& engine = b.start();

    REQUIRE(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);  // bash: 8, then Vulnerable 2
    CHECK(engine.enemy(0).currentHp() == 92);
    engine.execute(EndTurnCommand{});

    REQUIRE(engine.enemy(0).findStatus(StatusType::Vulnerable) != nullptr);
    CHECK(engine.enemy(0).findStatus(StatusType::Vulnerable)->stacks() == 1);
    REQUIRE(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);
    CHECK(engine.enemy(0).currentHp() == 83);  // 9
    engine.execute(EndTurnCommand{});

    CHECK(engine.enemy(0).findStatus(StatusType::Vulnerable) == nullptr);
    REQUIRE(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);
    CHECK(engine.enemy(0).currentHp() == 77);  // 6
}

TEST_CASE("Potion_Heal20_NoEnergyCost_Removed") {
    Battle b(50);
    b.addCards(10, strike);
    b.player.addPotion(potion("binh_mau", Targeting::Self, std::make_unique<HealEffect>(20, EffectTarget::Self)));
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    CHECK(engine.canUsePotions());
    CHECK(engine.execute(UsePotionCommand(0)) == CommandResult::Ok);
    CHECK(engine.player().currentHp() == 70);
    CHECK(engine.player().currentEnergy() == 3);
    CHECK(engine.player().potionAt(0) == nullptr);
    CHECK(b.observer.has("PotionUsed:binh_mau"));
}

TEST_CASE("Potion_EnergyPlus2") {
    Battle b;
    b.addCards(10, strike);
    b.player.addPotion(potion("binh_nang_luong", Targeting::Self, std::make_unique<GainEnergyEffect>(2)));
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    CHECK(engine.execute(UsePotionCommand(0)) == CommandResult::Ok);
    CHECK(engine.player().currentEnergy() == 5);
    CHECK(b.observer.has("Energy:5/3"));
}

TEST_CASE("Potion_FireKillsLastEnemy_Victory") {
    Battle b;
    b.addCards(10, strike);
    b.player.addPotion(potion("binh_lua", Targeting::SingleEnemy, std::make_unique<PureDamageEffect>(20, EffectTarget::Enemy)));
    b.enemies.push_back(slime(20));
    CombatEngine& engine = b.start();

    CHECK(engine.execute(UsePotionCommand(0)) == CommandResult::InvalidTarget);  // needs a target
    CHECK(engine.player().potionAt(0) != nullptr);
    CHECK(engine.execute(UsePotionCommand(0, 0)) == CommandResult::Ok);
    CHECK(engine.phase() == BattlePhase::Victory);
    CHECK(engine.enemiesDefeated() == 1);
}

TEST_CASE("Potion_EmptySlot_NoPotion") {
    Battle b;
    b.addCards(10, strike);
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    CHECK(engine.execute(UsePotionCommand(1)) == CommandResult::NoPotion);
    CHECK(engine.execute(UsePotionCommand(99)) == CommandResult::NoPotion);
}

TEST_CASE("Relic_BattleStartStrength_AppliedAfterRefill_NotCarriedOver") {
    Battle b;
    b.addCards(10, strike);
    b.player.addRelic(relic("bua_suc_manh", RelicTrigger::OnBattleStart,
                            std::make_unique<ApplyStatusEffect>(StatusType::Strength, 1, EffectTarget::Self)));
    b.enemies.push_back(loopEnemy("Target", 20, moves(attackMove(1))));
    CombatEngine& engine = b.start();

    CHECK(engine.player().strength() == 1);
    REQUIRE(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);
    CHECK(engine.enemy(0).currentHp() == 13);
    engine.execute(EndTurnCommand{});

    CHECK(engine.player().strength() == 1);  // OnBattleStart fires on turn 1 only
    REQUIRE(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);
    REQUIRE(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);
    REQUIRE(engine.phase() == BattlePhase::Victory);
    CHECK(engine.player().strength() == 0);
    CHECK(engine.player().statuses().empty());
}

TEST_CASE("Relic_BattleStartEnergySurvivesFirstRefill") {
    Battle b;
    b.addCards(10, strike);
    b.player.addRelic(relic("den_nang_luong", RelicTrigger::OnBattleStart, std::make_unique<GainEnergyEffect>(1)));
    b.enemies.push_back(slime(100));
    CombatEngine& engine = b.start();

    CHECK(engine.player().currentEnergy() == 4);
    engine.execute(EndTurnCommand{});
    CHECK(engine.player().currentEnergy() == 3);
}

TEST_CASE("Relic_BattleStartVulnerableAllEnemies") {
    Battle b;
    b.addCards(10, strike);
    b.player.addRelic(relic("tui_bi", RelicTrigger::OnBattleStart,
                            std::make_unique<ApplyStatusEffect>(StatusType::Vulnerable, 1, EffectTarget::AllEnemies)));
    b.enemies.push_back(slime());
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    CHECK(engine.enemy(0).findStatus(StatusType::Vulnerable) != nullptr);
    CHECK(engine.enemy(1).findStatus(StatusType::Vulnerable) != nullptr);
    CHECK(engine.player().findStatus(StatusType::Vulnerable) == nullptr);
}

TEST_CASE("PreviewIntentDamage_IncludesWeak") {
    Battle b;
    b.addCards(9, strike);
    b.addCards(1, [] { return statusCard(StatusType::Weak, 1, EffectTarget::Enemy); });
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    CHECK(engine.previewIntentDamage(0) == 6);
    REQUIRE(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);
    CHECK(engine.previewIntentDamage(0) == 4);  // 6 * 0.75
    CHECK(engine.previewDamage(engine.player(), engine.enemy(0), 6) == 6);
}

TEST_CASE("Observer_DetachDuringNotifySafe") {
    Battle b;
    b.addCards(10, strike);
    b.enemies.push_back(slime());
    std::vector<Enemy*> raw{b.enemies[0].get()};
    CombatEngine engine(b.player, raw, b.rng, standardRules());

    RecordingObserver first, second;
    first.hook = [&](const std::string&) {
        engine.detach(second);
        engine.detach(first);
    };
    engine.attach(first);
    engine.attach(second);
    engine.startBattle();

    CHECK(first.events().size() == 1);
    CHECK(second.events().empty());
    CHECK(engine.phase() == BattlePhase::PlayerTurn);
}

TEST_CASE("EnemiesDefeatedCount") {
    Battle b;
    b.addCards(9, strike);
    b.addCards(1, cleave);
    b.enemies.push_back(slime(6));
    b.enemies.push_back(slime(6));
    CombatEngine& engine = b.start();

    CHECK(engine.execute(PlayCardCommand(0)) == CommandResult::Ok);
    CHECK(engine.enemiesDefeated() == 2);
    CHECK(b.observer.count("Defeated:Slime") == 2);
    CHECK(engine.phase() == BattlePhase::Victory);
}

TEST_CASE("StartBattleTwice_Throws") {
    Battle b;
    b.addCards(10, strike);
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();
    CHECK_THROWS_AS(engine.startBattle(), std::logic_error);
}

TEST_CASE("Engine_RejectsNoEnemies") {
    Battle b;
    FakeRandom rng;
    CHECK_THROWS_AS(CombatEngine(b.player, {}, rng, standardRules()), std::invalid_argument);
    CHECK_THROWS_AS(CombatEngine(b.player, {nullptr}, rng, standardRules()), std::invalid_argument);
}

namespace {

// A command the engine has never heard of: proves execute() dispatches through IBattleCommand (polymorphism).
class ProbeCommand final : public IBattleCommand {
public:
    explicit ProbeCommand(std::vector<BattlePhase>& seen) : seen_(seen) {}
    CommandResult execute(IBattleState& state) const override {
        seen_.push_back(state.phase());
        return state.phase() == BattlePhase::PlayerTurn ? CommandResult::Ok : CommandResult::NotPlayerTurn;
    }

private:
    std::vector<BattlePhase>& seen_;
};

}  // namespace

TEST_CASE("Execute_CustomCommand_DispatchedToCurrentState") {
    Battle b;
    b.addCards(10, strike);
    b.enemies.push_back(slime(6));
    std::vector<BattlePhase> seen;
    const ProbeCommand probe(seen);
    std::vector<Enemy*> raw{b.enemies[0].get()};
    CombatEngine engine(b.player, raw, b.rng, standardRules());
    RecordingObserver observer;
    engine.attach(observer);

    CHECK(engine.execute(probe) == CommandResult::NotPlayerTurn);  // no state yet: never reaches the command
    CHECK(seen.empty());

    engine.startBattle();
    CHECK(engine.execute(probe) == CommandResult::Ok);

    std::vector<CommandResult> duringEnemyTurn;
    RecordingObserver reentrant;
    reentrant.hook = [&](const std::string& event) {
        if (event == "TurnStarted:Enemy:1") duringEnemyTurn.push_back(engine.execute(probe));
    };
    engine.attach(reentrant);
    REQUIRE(engine.execute(EndTurnCommand{}) == CommandResult::Ok);
    engine.detach(reentrant);
    CHECK(duringEnemyTurn == std::vector<CommandResult>{CommandResult::NotPlayerTurn});

    REQUIRE(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);  // kills the slime
    REQUIRE(engine.phase() == BattlePhase::Victory);
    observer.clear();
    CHECK(engine.execute(probe) == CommandResult::NotPlayerTurn);
    CHECK(observer.count("Rejected:" + std::to_string(static_cast<int>(CommandResult::NotPlayerTurn))) == 1);
    CHECK(seen == std::vector<BattlePhase>{BattlePhase::PlayerTurn, BattlePhase::EnemyTurn, BattlePhase::Victory});
    engine.detach(observer);
}

// UC06: one card kills the last enemy and the player together -> the run is lost (defeat is checked first), and
// the after-battle relic does not revive the player.
TEST_CASE("PlayCard_KillsLastEnemyAndPlayerTogether_IsDefeat") {
    Battle b(3);
    b.addCards(10, [] {
        return std::make_unique<Card>("pyrrhic", "Pyrrhic", CardType::Attack, Rarity::Rare, Targeting::SingleEnemy,
                                      CardVersion(0, false, "Deal 10, lose 3 HP",
                                                  effects(std::make_unique<DamageEffect>(10, EffectTarget::Enemy),
                                                          std::make_unique<LoseHpEffect>(3, EffectTarget::Self))),
                                      std::nullopt);
    });
    b.player.addRelic(relic("mau_quy", RelicTrigger::OnBattleWon, std::make_unique<HealEffect>(6, EffectTarget::Self)));
    b.enemies.push_back(slime(10));
    CombatEngine& engine = b.start();

    CHECK(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);

    CHECK(engine.phase() == BattlePhase::Defeat);
    CHECK(engine.enemiesDefeated() == 1);
    CHECK_FALSE(engine.player().isAlive());
    CHECK_FALSE(b.observer.has("BattleEnded:Victory"));
}

// UC04: a targeted potion needs a living enemy; a rejected use keeps the potion.
TEST_CASE("Potion_TargetedAtDeadOrMissingEnemy_RejectedAndKept") {
    Battle b;
    b.addCards(10, strike);
    b.player.addPotion(potion("binh_lua", Targeting::SingleEnemy, std::make_unique<PureDamageEffect>(20, EffectTarget::Enemy)));
    b.enemies.push_back(slime(6));
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();
    REQUIRE(engine.execute(PlayCardCommand(0, 0)) == CommandResult::Ok);  // kills the first slime

    CHECK(engine.execute(UsePotionCommand(0, 0)) == CommandResult::InvalidTarget);
    CHECK(engine.execute(UsePotionCommand(0, 5)) == CommandResult::InvalidTarget);
    CHECK(engine.player().potionAt(0) != nullptr);
    CHECK(engine.execute(UsePotionCommand(0, 1)) == CommandResult::Ok);
    CHECK(engine.enemy(1).currentHp() == 10);
    CHECK(engine.player().potionAt(0) == nullptr);
}

// Energy above the maximum (potion, Seeing Red) lasts for the turn only: the next turn starts at MaxEnergy.
TEST_CASE("Energy_AboveMaxIsResetToMaxNextTurn") {
    Battle b;
    b.addCards(10, strike);
    b.player.addPotion(potion("binh_nang_luong", Targeting::Self, std::make_unique<GainEnergyEffect>(2)));
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();
    REQUIRE(engine.execute(UsePotionCommand(0)) == CommandResult::Ok);
    REQUIRE(engine.player().currentEnergy() == 5);

    REQUIRE(engine.execute(EndTurnCommand{}) == CommandResult::Ok);

    CHECK(engine.phase() == BattlePhase::PlayerTurn);
    CHECK(engine.player().currentEnergy() == 3);
}

// A draw effect respects the hand limit: the cards that do not fit stay in the draw pile, none is lost.
TEST_CASE("DrawEffect_StopsAtHandLimit_NoCardLost") {
    Battle b;
    b.addCards(20, [] { return drawCard(3); });
    b.enemies.push_back(slime());
    CombatEngine& engine = b.start();

    for (int i = 0; i < 3; ++i) REQUIRE(engine.execute(PlayCardCommand(0)) == CommandResult::Ok);

    CHECK(b.hand() == 10);  // 5 -> 7 -> 9 -> 8 + 2 (limit)
    CHECK(b.pile(Pile::Draw) + b.hand() + b.pile(Pile::Discard) + b.pile(Pile::Exhaust) == 20);
}

// The shown intent must be the damage that lands. The player's Vulnerable ticks at End Turn, before the enemy
// hits, so on its last stack the preview no longer counts it.
TEST_CASE("PreviewIntentDamage_IgnoresPlayerVulnerableOnItsLastStack") {
    Battle b;
    b.addCards(10, defend);
    auto hex = EnemyMove("hex", "Hex", IntentType::Debuff,
                         effects(std::make_unique<ApplyStatusEffect>(StatusType::Vulnerable, 2, EffectTarget::Enemy)));
    b.enemies.push_back(loopEnemy("Mage", 65, moves(std::move(hex), attackMove(8), attackMove(8))));
    CombatEngine& engine = b.start();
    REQUIRE(engine.execute(EndTurnCommand{}) == CommandResult::Ok);  // hexed: Vulnerable 2

    REQUIRE(engine.player().findStatus(StatusType::Vulnerable)->stacks() == 2);
    CHECK(engine.previewIntentDamage(0) == 12);  // one stack survives the tick: 8 * 1.5
    int hp = engine.player().currentHp();
    REQUIRE(engine.execute(EndTurnCommand{}) == CommandResult::Ok);
    CHECK(hp - engine.player().currentHp() == 12);

    REQUIRE(engine.player().findStatus(StatusType::Vulnerable)->stacks() == 1);
    CHECK(engine.previewIntentDamage(0) == 8);  // the last stack expires before the hit
    hp = engine.player().currentHp();
    REQUIRE(engine.execute(EndTurnCommand{}) == CommandResult::Ok);
    CHECK(hp - engine.player().currentHp() == 8);
}
