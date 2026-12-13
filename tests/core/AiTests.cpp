#include "doctest/doctest.h"
#include "game/core/ai/PhasedAI.h"
#include "game/core/ai/WeightedRandomAI.h"
#include "support/FakeCombatContext.h"
#include "support/FakeRandom.h"
#include "support/TestBuilders.h"

using namespace game::core;
using namespace game::test;

namespace {

struct Boss {
    PhasedAI* ai = nullptr;  // observer pointer into the enemy-owned AI
    std::unique_ptr<Enemy> enemy;
};

Boss makeBoss() {
    auto phased = std::make_unique<PhasedAI>(
        std::make_unique<SequenceAI>(std::vector<EnemyMove>{}, moves(attackMove(14), defendMove(15))),
        std::make_unique<SequenceAI>(std::vector<EnemyMove>{}, moves(attackMove(20))), 75,
        effects(std::make_unique<ApplyStatusEffect>(StatusType::Strength, 4, EffectTarget::Self)));
    Boss boss;
    boss.ai = phased.get();
    boss.enemy = std::make_unique<Enemy>("boss", "Boss", 150, std::move(phased));
    return boss;
}

}  // namespace

TEST_CASE("Sequence_OpeningThenLoop") {
    auto enemy = cultist();
    std::vector<IntentType> seen;
    for (int i = 0; i < 3; ++i) {
        enemy->decideNextMove();
        seen.push_back(enemy->nextIntent().type());
    }
    CHECK(seen == std::vector<IntentType>{IntentType::Buff, IntentType::AttackBuff, IntentType::AttackBuff});
}

TEST_CASE("Cultist_DamageGrows7_9_11") {
    Player player = makePlayer();
    auto enemy = cultist();
    FakeCombatContext ctx(player, {enemy.get()}, standardRules());

    std::vector<int> hpLost;
    for (int turn = 0; turn < 4; ++turn) {
        const int before = player.currentHp();
        enemy->decideNextMove();
        enemy->executeMove(ctx);
        hpLost.push_back(before - player.currentHp());
    }
    CHECK(hpLost == std::vector<int>{0, 7, 9, 11});
    CHECK(enemy->strength() == 8);
}

TEST_CASE("Slime_Alternates") {
    auto enemy = slime();
    std::vector<IntentType> seen;
    for (int i = 0; i < 4; ++i) {
        enemy->decideNextMove();
        seen.push_back(enemy->nextIntent().type());
        if (i == 0) CHECK(enemy->nextIntent().baseDamage() == 6);
        if (i == 1) CHECK(enemy->nextIntent().block() == 5);
    }
    CHECK(seen == std::vector<IntentType>{IntentType::Attack, IntentType::Defend, IntentType::Attack, IntentType::Defend});
}

TEST_CASE("WeightedRandom_RespectsMaxConsecutive") {
    FakeRandom rng({1, 1, 1, 1});
    auto ai = std::make_unique<WeightedRandomAI>(moves(attackMove(6), defendMove(5)), std::vector<int>{1, 1}, 2, rng);
    Enemy enemy("w", "Weighted", 30, std::move(ai));

    std::vector<IntentType> seen;
    for (int i = 0; i < 4; ++i) {
        enemy.decideNextMove();
        seen.push_back(enemy.nextIntent().type());
    }
    CHECK(seen == std::vector<IntentType>{IntentType::Attack, IntentType::Attack, IntentType::Defend, IntentType::Attack});
    // third roll leaves the twice-used Attack out of the range
    CHECK(rng.calls() == std::vector<std::pair<int, int>>{{1, 2}, {1, 2}, {1, 1}, {1, 2}});
}

TEST_CASE("WeightedRandom_RejectsBadConfig") {
    FakeRandom rng;
    CHECK_THROWS_AS(WeightedRandomAI(moves(attackMove(6)), std::vector<int>{1, 2}, 1, rng), std::invalid_argument);
    CHECK_THROWS_AS(WeightedRandomAI(moves(attackMove(6)), std::vector<int>{0}, 1, rng), std::invalid_argument);
    CHECK_THROWS_AS(WeightedRandomAI(moves(attackMove(6)), std::vector<int>{1}, 0, rng), std::invalid_argument);
}

TEST_CASE("Phased_SwitchesAtThresholdInclusive") {
    Player player = makePlayer();
    Boss boss = makeBoss();
    FakeCombatContext ctx(player, {boss.enemy.get()}, standardRules());

    boss.enemy->decideNextMove();
    boss.enemy->takeDamage(75);  // HP 75
    boss.enemy->executeMove(ctx);

    CHECK(boss.ai->phase() == 2);
}

TEST_CASE("Phased_NoSwitchAt76") {
    Player player = makePlayer();
    Boss boss = makeBoss();
    FakeCombatContext ctx(player, {boss.enemy.get()}, standardRules());

    boss.enemy->decideNextMove();
    boss.enemy->takeDamage(74);  // HP 76
    boss.enemy->executeMove(ctx);

    CHECK(boss.ai->phase() == 1);
    CHECK(player.currentHp() == 66);  // phase-1 attack 14
    CHECK(ctx.phaseReports().empty());
}

TEST_CASE("Phased_GainsStrength4_Once_ReplacesPlannedMove_Reports") {
    Player player = makePlayer();
    Boss boss = makeBoss();
    FakeCombatContext ctx(player, {boss.enemy.get()}, standardRules());

    boss.enemy->decideNextMove();
    boss.enemy->decideNextMove();  // phase 1 planned Defend 15
    REQUIRE(boss.enemy->nextIntent().type() == IntentType::Defend);
    boss.enemy->takeDamage(80);
    boss.enemy->executeMove(ctx);

    CHECK(boss.enemy->strength() == 4);
    CHECK(boss.enemy->block() == 0);  // the Defend was replaced
    CHECK(boss.enemy->nextIntent().type() == IntentType::Attack);
    CHECK(boss.enemy->nextIntent().baseDamage() == 20);
    CHECK(player.currentHp() == 56);  // 20 + 4 Strength
    REQUIRE(ctx.phaseReports().size() == 1);
    CHECK(ctx.phaseReports()[0].first == boss.enemy.get());
    CHECK(ctx.phaseReports()[0].second == 2);

    boss.enemy->decideNextMove();
    boss.enemy->executeMove(ctx);
    CHECK(boss.enemy->strength() == 4);  // not granted again
    CHECK(player.currentHp() == 32);
    CHECK(ctx.phaseReports().size() == 1);
}

TEST_CASE("Phased_DeadBossNoSwitch") {
    Player player = makePlayer();
    Boss boss = makeBoss();
    FakeCombatContext ctx(player, {boss.enemy.get()}, standardRules());

    boss.enemy->decideNextMove();
    boss.enemy->takeDamage(150);
    boss.enemy->executeMove(ctx);

    CHECK(boss.ai->phase() == 1);
    CHECK(boss.enemy->strength() == 0);
    CHECK(ctx.phaseReports().empty());
    CHECK(player.currentHp() == 80);
}

// The loader accepts an on-enter effect aimed at "the enemy"; like an enemy move's, it must reach the player
// instead of silently doing nothing.
TEST_CASE("Phased_OnEnterEffectAimedAtEnemyHitsThePlayer") {
    Player player = makePlayer();
    auto phased = std::make_unique<PhasedAI>(
        std::make_unique<SequenceAI>(std::vector<EnemyMove>{}, moves(defendMove(15))),
        std::make_unique<SequenceAI>(std::vector<EnemyMove>{}, moves(defendMove(15))), 75,
        effects(std::make_unique<ApplyStatusEffect>(StatusType::Weak, 2, EffectTarget::Enemy)));
    Enemy boss("boss", "Boss", 150, std::move(phased));
    FakeCombatContext ctx(player, {&boss}, standardRules());

    boss.decideNextMove();
    boss.takeDamage(80);
    boss.executeMove(ctx);

    REQUIRE(player.findStatus(StatusType::Weak) != nullptr);
    CHECK(player.findStatus(StatusType::Weak)->stacks() == 2);
    CHECK(boss.findStatus(StatusType::Weak) == nullptr);
}
