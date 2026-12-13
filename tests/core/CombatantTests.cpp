#include "doctest/doctest.h"
#include "support/TestBuilders.h"

using namespace game::core;
using namespace game::test;

TEST_CASE("Combatant_RejectsInvalidHp") {
    CHECK_THROWS_AS(Dummy(0), std::invalid_argument);
    CHECK_THROWS_AS(Dummy(10, 11, "Over"), std::invalid_argument);
    CHECK_THROWS_AS(Enemy("x", "X", 10, nullptr), std::invalid_argument);
}

TEST_CASE("StartTurn_ClearsBlock_PlayerRefillsEnergy") {
    Player player = makePlayer();
    player.addBlock(7);
    REQUIRE(player.trySpendEnergy(2));
    player.startTurn();
    CHECK(player.block() == 0);
    CHECK(player.currentEnergy() == 3);

    auto enemy = slime();
    enemy->addBlock(5);
    enemy->startTurn();
    CHECK(enemy->block() == 0);
}

TEST_CASE("Energy_SpendFailsWhenInsufficient_NoChange") {
    Player player = makePlayer();
    CHECK_FALSE(player.trySpendEnergy(4));
    CHECK(player.currentEnergy() == 3);
    CHECK(player.trySpendEnergy(3));
    CHECK(player.currentEnergy() == 0);
}

TEST_CASE("Energy_GainCanExceedMax") {
    Player player = makePlayer();
    player.gainEnergy(2);
    CHECK(player.currentEnergy() == 5);
    player.refillEnergy();
    CHECK(player.currentEnergy() == 3);
}

TEST_CASE("Gold_TrySpendInsufficientFalse") {
    Player player = makePlayer();
    CHECK_FALSE(player.trySpendGold(100));
    CHECK(player.gold() == 99);
    CHECK(player.trySpendGold(99));
    CHECK(player.gold() == 0);
    player.addGold(15);
    CHECK(player.gold() == 15);
}

TEST_CASE("Potion_AddFailsWhenSlotsFull") {
    Player player = makePlayer();
    REQUIRE(player.potionSlots() == 3);
    for (int i = 0; i < 3; ++i)
        CHECK(player.addPotion(potion("heal", Targeting::Self, std::make_unique<HealEffect>(20, EffectTarget::Self))));
    CHECK_FALSE(player.addPotion(potion("extra", Targeting::Self, std::make_unique<HealEffect>(20, EffectTarget::Self))));
    for (std::size_t i = 0; i < 3; ++i) CHECK(player.potionAt(i) != nullptr);
}

TEST_CASE("Potion_TakeEmptiesSlot") {
    Player player = makePlayer();
    player.addPotion(potion("heal", Targeting::Self, std::make_unique<HealEffect>(20, EffectTarget::Self)));
    auto taken = player.takePotion(0);
    REQUIRE(taken != nullptr);
    CHECK(taken->id() == "heal");
    CHECK(player.potionAt(0) == nullptr);
    CHECK(player.takePotion(0) == nullptr);
    CHECK(player.addPotion(potion("fire", Targeting::SingleEnemy, std::make_unique<PureDamageEffect>(20, EffectTarget::Enemy))));
    REQUIRE(player.potionAt(0) != nullptr);
    CHECK(player.potionAt(0)->id() == "fire");  // first empty slot is reused
}

TEST_CASE("Potion_AddAtFillsOnlyThatEmptySlot") {
    Player player = makePlayer();
    CHECK(player.addPotionAt(2, potion("fire", Targeting::SingleEnemy, std::make_unique<PureDamageEffect>(20, EffectTarget::Enemy))));
    CHECK(player.potionAt(0) == nullptr);
    REQUIRE(player.potionAt(2) != nullptr);
    CHECK(player.potionAt(2)->id() == "fire");
    CHECK_FALSE(player.addPotionAt(2, potion("heal", Targeting::Self, std::make_unique<HealEffect>(20, EffectTarget::Self))));
    CHECK_FALSE(player.addPotionAt(3, potion("heal", Targeting::Self, std::make_unique<HealEffect>(20, EffectTarget::Self))));
    CHECK(player.potionAt(2)->id() == "fire");
}

TEST_CASE("ResetCombatState_ClearsStatusesBlock") {
    Player player = makePlayer();
    player.applyStatus(status(StatusType::Strength, 2));
    player.applyStatus(status(StatusType::Weak, 1));
    player.addBlock(9);
    player.trySpendEnergy(3);
    player.resetCombatState();
    CHECK(player.statuses().empty());
    CHECK(player.strength() == 0);
    CHECK(player.block() == 0);
    CHECK(player.currentEnergy() == 3);
}

TEST_CASE("Player_DeckAndRelics") {
    Player player = makePlayer();
    player.addCard(strike());
    player.addCard(defend());
    CHECK(player.deckSize() == 2);
    auto removed = player.removeCard(0);
    CHECK(removed->id() == "strike");
    CHECK(player.deckSize() == 1);
    CHECK(player.cardAt(0).id() == "defend");
    CHECK_THROWS_AS(player.removeCard(5), std::out_of_range);

    player.addRelic(relic("mau_quy", RelicTrigger::OnBattleWon, std::make_unique<HealEffect>(6, EffectTarget::Self)));
    CHECK(player.hasRelic("mau_quy"));
    CHECK_FALSE(player.hasRelic("other"));
    CHECK(player.relicCount() == 1);
}
