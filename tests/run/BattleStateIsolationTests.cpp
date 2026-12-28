// TV2's battle states against stand-ins for TV1's parts: FakeBattleStateHost instead of CombatEngine,
// StubEnemyAI instead of the real AIs, SpyEffect instead of the real card effects. No Scene, no JSON.
#include <memory>
#include <vector>

#include "doctest/doctest.h"
#include "game/core/Commands.h"
#include "game/core/IEnemyAI.h"
#include "game/core/states/DefeatState.h"
#include "game/core/states/EnemyTurnState.h"
#include "game/core/states/PlayerTurnState.h"
#include "game/core/states/VictoryState.h"
#include "support/FakeBattleStateHost.h"
#include "support/TestBuilders.h"

using namespace game::core;
using namespace game::test;

namespace {

struct AiCalls {
    int decided = 0;
    int executed = 0;
};

class StubEnemyAI final : public IEnemyAI {
public:
    explicit StubEnemyAI(AiCalls& calls) : calls_(calls), move_(attackMove(1)) {}
    void decideNextMove(const Enemy&) override { ++calls_.decided; }
    const EnemyMove* plannedMove() const noexcept override { return &move_; }
    void executeMove(Enemy&, ICombatContext&) override { ++calls_.executed; }

private:
    AiCalls& calls_;
    EnemyMove move_;
};

class SpyEffect final : public ICardEffect {
public:
    explicit SpyEffect(std::vector<const Combatant*>& targets) : targets_(targets) {}
    void execute(Combatant&, Combatant* target, ICombatContext&) const override { targets_.push_back(target); }

private:
    std::vector<const Combatant*>& targets_;
};

// Two enemies and a hand of three 2-cost spy cards; the player has 3 energy.
struct StateFixture {
    StateFixture()
        : player(makePlayer()),
          first("first", "First", 10, std::make_unique<StubEnemyAI>(firstAi)),
          second("second", "Second", 10, std::make_unique<StubEnemyAI>(secondAi)) {
        for (int i = 0; i < 3; ++i)
            player.addCard(std::make_unique<Card>("spy", "Spy", CardType::Attack, Rarity::Common, Targeting::SingleEnemy,
                                                  CardVersion(2, false, "Spy", effects(std::make_unique<SpyEffect>(hits))),
                                                  std::nullopt));
        host = std::make_unique<FakeBattleStateHost>(player, std::vector<Enemy*>{&first, &second}, standardRules());
        host->hostDeck().draw(3);
    }
    std::size_t hand() const { return host->hostDeck().size(Pile::Hand); }

    AiCalls firstAi;
    AiCalls secondAi;
    std::vector<const Combatant*> hits;
    Player player;
    Enemy first;
    Enemy second;
    std::unique_ptr<FakeBattleStateHost> host;
};

}  // namespace

TEST_CASE("ISO-TV2 PlayerTurnState enter: refill, every living enemy plans, relic moments, then draw 5") {
    StateFixture f;
    f.player.trySpendEnergy(3);
    f.second.loseHp(10);  // dead: must not plan
    PlayerTurnState state(*f.host);

    state.enter();
    CHECK(f.player.currentEnergy() == 3);
    CHECK(f.firstAi.decided == 1);
    CHECK(f.secondAi.decided == 0);
    CHECK(f.host->relicMoments == std::vector<RelicTrigger>{RelicTrigger::OnBattleStart, RelicTrigger::OnTurnStart});
    CHECK(f.host->fakeContext().cardsRequested() == 5);

    f.host->relicMoments.clear();
    state.enter();  // turn 2: the battle-start moment must not repeat
    CHECK(f.host->relicMoments == std::vector<RelicTrigger>{RelicTrigger::OnTurnStart});
}

TEST_CASE("ISO-TV2 PlayerTurnState enter: a relic that ends the battle stops the turn before drawing") {
    StateFixture f;
    f.host->battleEnds = [] { return true; };

    PlayerTurnState(*f.host).enter();

    CHECK(f.host->fakeContext().cardsRequested() == 0);
    CHECK_FALSE(f.host->hud.has("TurnStarted:Player:1"));
}

TEST_CASE("ISO-TV2 PlayCard energy boundary: cost == energy is played, cost == energy + 1 is refused") {
    StateFixture f;
    PlayerTurnState state(*f.host);

    f.player.trySpendEnergy(1);  // 2 left for a 2-cost card
    CHECK(state.handlePlayCard(PlayCardCommand(0, 1)) == CommandResult::Ok);
    CHECK(f.hits == std::vector<const Combatant*>{&f.second});
    CHECK(f.player.currentEnergy() == 0);
    CHECK(f.hand() == 2);

    f.player.gainEnergy(1);  // 1 left for a 2-cost card
    CHECK(state.handlePlayCard(PlayCardCommand(0, 1)) == CommandResult::NotEnoughEnergy);
    CHECK(f.hits.size() == 1);
    CHECK(f.player.currentEnergy() == 1);
    CHECK(f.hand() == 2);
}

TEST_CASE("ISO-TV2 PlayCard on a dead, missing or unchosen enemy is refused without cost") {
    StateFixture f;
    f.first.loseHp(10);
    PlayerTurnState state(*f.host);

    CHECK(state.handlePlayCard(PlayCardCommand(0, 0)) == CommandResult::InvalidTarget);
    CHECK(state.handlePlayCard(PlayCardCommand(0, 2)) == CommandResult::InvalidTarget);
    CHECK(state.handlePlayCard(PlayCardCommand(0)) == CommandResult::InvalidTarget);
    CHECK(f.hits.empty());
    CHECK(f.player.currentEnergy() == 3);
    CHECK(f.hand() == 3);
}

TEST_CASE("ISO-TV2 End turn discards the hand and asks the engine for the enemy turn") {
    StateFixture f;

    CHECK(PlayerTurnState(*f.host).endTurn() == CommandResult::Ok);

    CHECK(f.hand() == 0);
    CHECK(f.host->hostDeck().size(Pile::Discard) == 3);
    CHECK(f.host->transitions == std::vector<BattlePhase>{BattlePhase::EnemyTurn});
}

TEST_CASE("ISO-TV2 EnemyTurnState: living enemies act once each, then the player's turn is requested") {
    StateFixture f;
    f.first.loseHp(10);

    EnemyTurnState(*f.host).enter();

    CHECK(f.firstAi.executed == 0);
    CHECK(f.secondAi.executed == 1);
    CHECK(f.host->transitions == std::vector<BattlePhase>{BattlePhase::PlayerTurn});
}

TEST_CASE("ISO-TV2 EnemyTurnState: once the battle ends the remaining enemies do not act") {
    StateFixture f;
    f.host->battleEnds = [] { return true; };  // the first enemy's move killed the player

    EnemyTurnState(*f.host).enter();

    CHECK(f.firstAi.executed == 1);
    CHECK(f.secondAi.executed == 0);
    CHECK(f.host->transitions.empty());
}

TEST_CASE("ISO-TV2 forbidden states: every request is refused outside the player's turn") {
    StateFixture f;
    EnemyTurnState enemyTurn(*f.host);
    VictoryState victory(*f.host);
    DefeatState defeat(*f.host);
    struct Row {
        IBattleState& state;
        CommandResult expected;
    };
    for (const Row& row : {Row{enemyTurn, CommandResult::NotPlayerTurn}, Row{victory, CommandResult::BattleOver},
                           Row{defeat, CommandResult::BattleOver}}) {
        CHECK(row.state.handlePlayCard(PlayCardCommand(0, 0)) == row.expected);
        CHECK(row.state.handleUsePotion(UsePotionCommand(0)) == row.expected);
        CHECK(row.state.endTurn() == row.expected);
    }
    CHECK(f.hits.empty());
    CHECK(f.hand() == 3);
    CHECK(f.host->transitions.empty());
}

TEST_CASE("ISO-TV2 VictoryState: after-battle relics fire, battle-only Block is dropped, victory is announced once") {
    StateFixture f;
    f.player.addBlock(7);

    VictoryState(*f.host).enter();

    CHECK(f.host->relicMoments == std::vector<RelicTrigger>{RelicTrigger::OnBattleWon});
    CHECK(f.player.block() == 0);
    CHECK(f.host->hud.count("BattleEnded:Victory") == 1);
}
