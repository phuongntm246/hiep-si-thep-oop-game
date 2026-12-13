#include "doctest/doctest.h"
#include "game/core/DamageCalculator.h"
#include "support/FakeCombatContext.h"
#include "support/TestBuilders.h"

using namespace game::core;
using namespace game::test;

TEST_CASE("Damage_BaseOnly") {
    Dummy attacker(50), defender(50);
    CHECK(DamageCalculator::compute(6, &attacker, defender) == 6);
}

TEST_CASE("Damage_StrengthAdds") {
    Dummy attacker(50), defender(50);
    attacker.applyStatus(status(StatusType::Strength, 2));
    CHECK(DamageCalculator::compute(6, &attacker, defender) == 8);
}

TEST_CASE("Damage_WeakFloors") {
    Dummy attacker(50), defender(50);
    attacker.applyStatus(status(StatusType::Weak, 1));
    CHECK(DamageCalculator::compute(5, &attacker, defender) == 3);  // 3.75
    CHECK(DamageCalculator::compute(3, &attacker, defender) == 2);  // Goblin hit while weak
}

TEST_CASE("Damage_VulnerableMultiplies") {
    Dummy attacker(50), defender(50);
    defender.applyStatus(status(StatusType::Vulnerable, 1));
    CHECK(DamageCalculator::compute(6, &attacker, defender) == 9);
}

TEST_CASE("Damage_OrderSingleFloor") {
    Dummy weak(50), vulnerable(50), plain(50);
    weak.applyStatus(status(StatusType::Weak, 1));
    vulnerable.applyStatus(status(StatusType::Vulnerable, 1));
    CHECK(DamageCalculator::compute(6, &weak, vulnerable) == 6);  // 6 * 0.75 * 1.5 = 6.75, one floor

    Dummy strongWeak(50);
    strongWeak.applyStatus(status(StatusType::Strength, 2));
    strongWeak.applyStatus(status(StatusType::Weak, 1));
    CHECK(DamageCalculator::compute(6, &strongWeak, plain) == 6);  // (6 + 2) * 0.75
}

TEST_CASE("Damage_NegativeClampedToZero") {
    Dummy attacker(50), defender(50);
    defender.applyStatus(status(StatusType::Vulnerable, 1));
    CHECK(DamageCalculator::compute(-5, &attacker, defender) == 0);
    CHECK(DamageCalculator::compute(-5, nullptr, defender) == 0);
    CHECK(defender.takeDamage(-3).hpLost() == 0);
    CHECK(defender.currentHp() == 50);
}

TEST_CASE("Pure_IgnoresAttackerButNotVulnerable") {
    Player player = makePlayer();
    Dummy source(50, "Source"), target(100, "Target");
    source.applyStatus(status(StatusType::Strength, 5));
    source.applyStatus(status(StatusType::Weak, 1));
    target.applyStatus(status(StatusType::Vulnerable, 1));
    FakeCombatContext ctx(player, {}, standardRules());

    PureDamageEffect(20, EffectTarget::Enemy).execute(source, &target, ctx);

    CHECK(target.currentHp() == 70);  // 20 * 1.5; Strength and Weak ignored
    CHECK(DamageCalculator::compute(20, nullptr, target) == 30);
}

TEST_CASE("TakeDamage_BlockFirst") {
    Dummy d(50);
    d.addBlock(5);
    const DamageResult r = d.takeDamage(8);
    CHECK(r.blocked() == 5);
    CHECK(r.hpLost() == 3);
    CHECK_FALSE(r.killed());
    CHECK(d.block() == 0);
    CHECK(d.currentHp() == 47);
}

TEST_CASE("TakeDamage_BlockFullyAbsorbs") {
    Dummy d(50);
    d.addBlock(10);
    const DamageResult r = d.takeDamage(6);
    CHECK(r.blocked() == 6);
    CHECK(r.hpLost() == 0);
    CHECK(d.block() == 4);
    CHECK(d.currentHp() == 50);
}

TEST_CASE("TakeDamage_HpFloorsAtZero_KilledFlag") {
    Dummy d(5);
    const DamageResult r = d.takeDamage(20);
    CHECK(r.hpLost() == 5);  // never more than the HP before the hit
    CHECK(r.killed());
    CHECK(d.currentHp() == 0);
    CHECK_FALSE(d.isAlive());

    const DamageResult again = d.takeDamage(20);  // already dead: no second kill
    CHECK(again.hpLost() == 0);
    CHECK_FALSE(again.killed());
}

TEST_CASE("LoseHp_IgnoresBlock") {
    Dummy d(50);
    d.addBlock(10);
    CHECK(d.loseHp(3) == 3);
    CHECK(d.currentHp() == 47);
    CHECK(d.block() == 10);
    CHECK(d.loseHp(100) == 47);
    CHECK(d.currentHp() == 0);
}

TEST_CASE("Heal_CappedAtMax_ReturnsHealed") {
    Dummy d(50, 45, "Hurt");
    CHECK(d.heal(10) == 5);
    CHECK(d.currentHp() == 50);
    CHECK(d.heal(10) == 0);
}

TEST_CASE("Heal_DeadNoOp") {
    Dummy d(10);
    d.takeDamage(10);
    CHECK(d.heal(5) == 0);
    CHECK(d.currentHp() == 0);
    CHECK_FALSE(d.isAlive());
}

TEST_CASE("Status_SameTypeStacks") {
    Dummy d(50);
    d.applyStatus(status(StatusType::Weak, 1));
    d.applyStatus(status(StatusType::Weak, 2));
    REQUIRE(d.statuses().size() == 1);
    CHECK(d.findStatus(StatusType::Weak)->stacks() == 3);
}

TEST_CASE("Status_WeakVulnDecayAndExpire") {
    Dummy d(50);
    d.applyStatus(status(StatusType::Weak, 2));
    d.applyStatus(status(StatusType::Vulnerable, 1));

    d.tickStatusesEndOfTurn();
    REQUIRE(d.findStatus(StatusType::Weak) != nullptr);
    CHECK(d.findStatus(StatusType::Weak)->stacks() == 1);
    CHECK(d.findStatus(StatusType::Vulnerable) == nullptr);

    d.tickStatusesEndOfTurn();
    CHECK(d.statuses().empty());
    CHECK(d.outgoingMultiplier() == doctest::Approx(1.0));
}

TEST_CASE("Status_StrengthNeverDecays") {
    Dummy d(50);
    d.applyStatus(status(StatusType::Strength, 3));
    for (int i = 0; i < 5; ++i) d.tickStatusesEndOfTurn();
    CHECK(d.strength() == 3);
}

TEST_CASE("Status_WeakMultiplierIndependentOfStacks") {
    Dummy once(50), many(50), defender(50);
    once.applyStatus(status(StatusType::Weak, 1));
    many.applyStatus(status(StatusType::Weak, 5));
    CHECK(once.outgoingMultiplier() == doctest::Approx(0.75));
    CHECK(many.outgoingMultiplier() == doctest::Approx(0.75));
    CHECK(DamageCalculator::compute(8, &many, defender) == 6);
}

TEST_CASE("Status_MultipliersComeFromRules") {
    Dummy attacker(50), defender(50);
    const CombatRules halfWeak(5, 10, 0.5, 2.0);
    attacker.applyStatus(makeStatus(StatusType::Weak, 1, halfWeak));
    defender.applyStatus(makeStatus(StatusType::Vulnerable, 1, halfWeak));
    CHECK(DamageCalculator::compute(9, &attacker, defender) == 9);  // 9 * 0.5 * 2
}

TEST_CASE("Status_ZeroStacksIgnored") {
    Dummy d(50);
    d.applyStatus(status(StatusType::Weak, 0));
    CHECK(d.statuses().empty());
}

// Multipliers are data: a product that is a whole number in decimal must not lose a point to binary rounding.
TEST_CASE("Damage_DataMultipliersDoNotLoseAPointToBinaryRounding") {
    Dummy attacker(50), defender(50), plain(50), fragile(50);
    const CombatRules custom(5, 10, 0.7, 1.25);
    attacker.applyStatus(makeStatus(StatusType::Weak, 1, custom));
    defender.applyStatus(makeStatus(StatusType::Vulnerable, 1, custom));
    fragile.applyStatus(makeStatus(StatusType::Vulnerable, 1, CombatRules(5, 10, 0.75, 1.4)));

    CHECK(DamageCalculator::compute(24, &attacker, defender) == 21);  // 24 * 0.7 * 1.25
    CHECK(DamageCalculator::compute(45, nullptr, fragile) == 63);     // 45 * 1.4
    CHECK(DamageCalculator::compute(5, &attacker, plain) == 3);       // 3.5 still floors
}
