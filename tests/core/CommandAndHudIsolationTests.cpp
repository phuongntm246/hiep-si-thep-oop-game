// TV1's logic (commands, engine events) against stand-ins for TV2's parts: a stub battle state instead of
// PlayerTurnState / EnemyTurnState and a mock HUD instead of BattleHUDView. No Scene, no JSON.
#include <memory>
#include <optional>
#include <vector>

#include "doctest/doctest.h"
#include "game/core/CombatEngine.h"
#include "support/FakeRandom.h"
#include "support/TestBuilders.h"

using namespace game::core;
using namespace game::test;

namespace {

// Replaces TV2's states: remembers the request it was handed and gives a scripted answer.
class StubBattleState final : public IBattleState {
public:
    BattlePhase phase() const override { return BattlePhase::PlayerTurn; }
    void enter() override {}
    CommandResult handlePlayCard(const PlayCardCommand& cmd) override {
        ++playCalls;
        index = cmd.handIndex();
        target = cmd.targetEnemy();
        return answer;
    }
    CommandResult handleUsePotion(const UsePotionCommand& cmd) override {
        ++potionCalls;
        index = cmd.slot();
        target = cmd.targetEnemy();
        return answer;
    }
    CommandResult endTurn() override {
        ++endTurnCalls;
        return answer;
    }

    CommandResult answer = CommandResult::Ok;
    int playCalls = 0;
    int potionCalls = 0;
    int endTurnCalls = 0;
    std::size_t index = 0;
    std::optional<std::size_t> target;
};

// Replaces TV2's BattleHUDView: rebuilds the enemy's HP bar purely from the events it receives.
class MockHud final : public ICombatObserver {
public:
    explicit MockHud(int enemyHp) : shownEnemyHp(enemyHp) {}
    void onHpChanged(const Combatant& who, int oldHp, int newHp) override {
        if (who.name() != "Slime") return;
        CHECK(oldHp == shownEnemyHp);  // events must chain, or the bar would jump
        shownEnemyHp = newHp;
    }
    void onCommandRejected(CommandResult reason) override { rejections.push_back(reason); }
    void onBattleEnded(BattleOutcome outcome) override { outcomes.push_back(outcome); }

    int shownEnemyHp;
    std::vector<CommandResult> rejections;
    std::vector<BattleOutcome> outcomes;
};

struct HudBattle {
    explicit HudBattle(int enemyHp) : player(makePlayer()), enemy(slime(enemyHp)), hud(enemyHp) {
        for (int i = 0; i < 5; ++i) player.addCard(strike());
        engine = std::make_unique<CombatEngine>(player, std::vector<Enemy*>{enemy.get()}, rng, standardRules());
        engine->attach(hud);
        engine->startBattle();
    }
    FakeRandom rng;
    Player player;
    std::unique_ptr<Enemy> enemy;
    MockHud hud;
    std::unique_ptr<CombatEngine> engine;
};

}  // namespace

TEST_CASE("ISO-TV1 PlayCardCommand hands its card and target to the state and returns the state's answer") {
    StubBattleState state;
    state.answer = CommandResult::NotEnoughEnergy;

    const CommandResult result = PlayCardCommand(3, 1).execute(state);

    CHECK(result == CommandResult::NotEnoughEnergy);
    CHECK(state.playCalls == 1);
    CHECK(state.potionCalls + state.endTurnCalls == 0);
    CHECK(state.index == 3);
    CHECK(state.target == std::optional<std::size_t>(1));
}

TEST_CASE("ISO-TV1 UsePotionCommand and EndTurnCommand reach only their own handler") {
    StubBattleState state;
    state.answer = CommandResult::NoPotion;

    CHECK(UsePotionCommand(2).execute(state) == CommandResult::NoPotion);
    CHECK(state.potionCalls == 1);
    CHECK(state.index == 2);
    CHECK_FALSE(state.target.has_value());

    state.answer = CommandResult::Ok;
    CHECK(EndTurnCommand().execute(state) == CommandResult::Ok);
    CHECK(state.endTurnCalls == 1);
    CHECK(state.playCalls == 0);
}

TEST_CASE("ISO-TV1 a HUD that only listens to events shows the enemy's real HP down to exactly 0") {
    HudBattle b(12);

    REQUIRE(b.engine->execute(PlayCardCommand(0, 0)) == CommandResult::Ok);
    CHECK(b.hud.shownEnemyHp == 6);
    CHECK(b.hud.outcomes.empty());

    REQUIRE(b.engine->execute(PlayCardCommand(0, 0)) == CommandResult::Ok);
    CHECK(b.hud.shownEnemyHp == 0);
    CHECK(b.enemy->currentHp() == 0);
    CHECK(b.hud.outcomes == std::vector<BattleOutcome>{BattleOutcome::Victory});
}

TEST_CASE("ISO-TV1 a rejected command tells the HUD once and leaves the battle unchanged") {
    HudBattle b(30);

    CHECK(b.engine->execute(PlayCardCommand(5, 0)) == CommandResult::InvalidCard);  // hand holds 0..4

    CHECK(b.hud.rejections == std::vector<CommandResult>{CommandResult::InvalidCard});
    CHECK(b.hud.shownEnemyHp == 30);
    CHECK(b.engine->player().currentEnergy() == 3);
    CHECK(b.engine->deck().size(Pile::Hand) == 5);
}
