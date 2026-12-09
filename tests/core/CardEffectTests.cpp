#include "doctest/doctest.h"
#include "support/FakeCombatContext.h"
#include "support/TestBuilders.h"

using namespace game::core;
using namespace game::test;

TEST_CASE("Card_PlaysEffectsInOrder") {
    Player player = makePlayer();
    auto enemy = slime();
    FakeCombatContext ctx(player, {enemy.get()}, standardRules());

    ironWave()->play(player, enemy.get(), ctx);

    CHECK(ctx.log() == std::vector<std::string>{"block", "attack"});
    CHECK(player.block() == 5);
    CHECK(enemy->currentHp() == 25);
}

TEST_CASE("Card_UpgradeSwapsVersion_TitlePlus_OnlyOnce") {
    Player player = makePlayer();
    auto enemy = slime(100);
    FakeCombatContext ctx(player, {enemy.get()}, standardRules());
    auto card = strike();

    CHECK(card->canUpgrade());
    CHECK(card->title() == "Strike");
    card->play(player, enemy.get(), ctx);
    CHECK(enemy->currentHp() == 94);

    CHECK(card->upgrade());
    CHECK(card->isUpgraded());
    CHECK(card->title() == "Strike+");
    CHECK(card->description() == "Deal 9");
    card->play(player, enemy.get(), ctx);
    CHECK(enemy->currentHp() == 85);

    CHECK_FALSE(card->canUpgrade());
    CHECK_FALSE(card->upgrade());
    CHECK(card->title() == "Strike+");

    auto noUpgrade = bash();
    CHECK_FALSE(noUpgrade->canUpgrade());
    CHECK_FALSE(noUpgrade->upgrade());
}

TEST_CASE("Card_ExhaustsWhenFlagOrPower") {
    CHECK(hutMau()->exhausts());   // flag
    CHECK(inflame()->exhausts());  // Power type
    CHECK_FALSE(strike()->exhausts());
    CHECK(strike()->requiresTarget());
    CHECK_FALSE(defend()->requiresTarget());
    CHECK_FALSE(cleave()->requiresTarget());
}

TEST_CASE("Card_RejectsEmptyEffects") {
    CHECK_THROWS_AS(CardVersion(1, false, "empty", {}), std::invalid_argument);
    CHECK_THROWS_AS(CardVersion(-1, false, "neg", effects(std::make_unique<DamageEffect>(1, EffectTarget::Enemy))),
                    std::invalid_argument);
    std::vector<std::unique_ptr<ICardEffect>> withNull;
    withNull.push_back(nullptr);
    CHECK_THROWS_AS(CardVersion(1, false, "null", std::move(withNull)), std::invalid_argument);
    CHECK_THROWS_AS(DamageEffect(-1, EffectTarget::Enemy), std::invalid_argument);
    CHECK_THROWS_AS(DamageEffect(1, EffectTarget::Enemy, 0), std::invalid_argument);
}

TEST_CASE("DamageEffect_MultiHitStopsWhenTargetDies") {
    Player player = makePlayer();
    auto enemy = slime(5);
    FakeCombatContext ctx(player, {enemy.get()}, standardRules());

    DamageEffect(3, EffectTarget::Enemy, 3).execute(player, enemy.get(), ctx);

    CHECK_FALSE(enemy->isAlive());
    CHECK(ctx.log().size() == 2);  // the third hit never happens
}

TEST_CASE("DamageEffect_AllEnemiesHitsOnlyLiving") {
    Player player = makePlayer();
    auto a = slime(20), b = slime(20), c = slime(20);
    b->takeDamage(20);
    FakeCombatContext ctx(player, {a.get(), b.get(), c.get()}, standardRules());

    DamageEffect(8, EffectTarget::AllEnemies).execute(player, nullptr, ctx);

    CHECK(ctx.log().size() == 2);
    CHECK(a->currentHp() == 12);
    CHECK(b->currentHp() == 0);
    CHECK(c->currentHp() == 12);
}

TEST_CASE("Lifesteal_HealsHpLostNotBlocked") {
    Player player = makePlayer(50);
    auto enemy = slime();
    enemy->addBlock(4);
    FakeCombatContext ctx(player, {enemy.get()}, standardRules());

    LifestealEffect(10, EffectTarget::Enemy).execute(player, enemy.get(), ctx);

    CHECK(enemy->currentHp() == 24);
    CHECK(player.currentHp() == 56);
}

TEST_CASE("ApplyStatus_SelfVsEnemy") {
    Player player = makePlayer();
    auto enemy = slime();
    FakeCombatContext ctx(player, {enemy.get()}, standardRules());

    ApplyStatusEffect(StatusType::Strength, 2, EffectTarget::Self).execute(player, enemy.get(), ctx);
    ApplyStatusEffect(StatusType::Vulnerable, 2, EffectTarget::Enemy).execute(player, enemy.get(), ctx);

    CHECK(player.strength() == 2);
    CHECK(enemy->strength() == 0);
    REQUIRE(enemy->findStatus(StatusType::Vulnerable) != nullptr);
    CHECK(enemy->findStatus(StatusType::Vulnerable)->stacks() == 2);
    CHECK(player.findStatus(StatusType::Vulnerable) == nullptr);
}

TEST_CASE("Effect_ContributeToIntent") {
    const Intent attack = attackMove(3, 2).intent();
    CHECK(attack.type() == IntentType::Attack);
    CHECK(attack.hasAttack());
    CHECK(attack.baseDamage() == 3);
    CHECK(attack.hits() == 2);

    const Intent defend = defendMove(5).intent();
    CHECK_FALSE(defend.hasAttack());
    CHECK(defend.block() == 5);

    const Intent debuff = weakenMove(1).intent();
    REQUIRE(debuff.statuses().size() == 1);
    CHECK(debuff.statuses()[0].type() == StatusType::Weak);
    CHECK_FALSE(debuff.statuses()[0].onSelf());

    const Intent buff = buffMove(2).intent();
    REQUIRE(buff.statuses().size() == 1);
    CHECK(buff.statuses()[0].onSelf());
}

TEST_CASE("Effect_DrawEnergyHealLoseHp") {
    Player player = makePlayer(50);
    auto enemy = slime();
    enemy->addBlock(10);
    FakeCombatContext ctx(player, {enemy.get()}, standardRules());

    DrawCardsEffect(2).execute(player, nullptr, ctx);
    GainEnergyEffect(2).execute(player, nullptr, ctx);
    HealEffect(20, EffectTarget::Self).execute(player, nullptr, ctx);
    LoseHpEffect(4, EffectTarget::Enemy).execute(player, enemy.get(), ctx);

    CHECK(ctx.cardsRequested() == 2);
    CHECK(player.currentEnergy() == 5);
    CHECK(player.currentHp() == 70);
    CHECK(enemy->currentHp() == 26);
    CHECK(enemy->block() == 10);
}

TEST_CASE("Relic_TriggersOnlyOnItsMoment") {
    Player player = makePlayer();
    auto enemy = slime();
    FakeCombatContext ctx(player, {enemy.get()}, standardRules());
    auto charm = relic("bua_suc_manh", RelicTrigger::OnBattleStart,
                       std::make_unique<ApplyStatusEffect>(StatusType::Strength, 1, EffectTarget::Self));

    charm->onTrigger(RelicTrigger::OnTurnStart, player, ctx);
    CHECK(player.strength() == 0);
    charm->onTrigger(RelicTrigger::OnBattleStart, player, ctx);
    CHECK(player.strength() == 1);
}
