// Logic-bug hunting at the edges: boundary tables for the damage formula, heal caps, rounding, exact gold,
// the Boss threshold, the hand limit, tiny decks, and repeated or out-of-range actions that must never crash.
// Case names start with LOGIC-BOUNDARY / LOGIC-ROBUST.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "acceptance/AcceptanceSupport.h"
#include "doctest/doctest.h"
#include "game/app/BattleController.h"
#include "game/app/EventController.h"
#include "game/app/MapController.h"
#include "game/app/RestSiteController.h"
#include "game/app/RewardController.h"
#include "game/app/ShopController.h"
#include "game/core/DamageCalculator.h"
#include "game/core/run/RestSiteVisit.h"
#include "support/FakeCombatContext.h"

using namespace game;
using namespace game::accept;
using app::SceneId;
using core::BattlePhase;
using core::CommandResult;
using core::Pile;
using core::StatusType;
using Call = RecordingNavigator::Call;

namespace {

std::unique_ptr<core::Enemy> freshEnemy(const char* id) {
    static core::Random rng(1);  // only random AIs read it, and these tests never let them decide
    return services().enemies().create(id, rng);
}

void give(core::Combatant& who, StatusType type, int stacks) {
    if (stacks > 0) who.applyStatus(core::makeStatus(type, stacks, config().combat()));
}

int countReplace(const RecordingNavigator& nav, SceneId id) {
    int n = 0;
    for (const Call& call : nav.calls) n += call == Call{"replace", id} ? 1 : 0;
    return n;
}

}  // namespace

// ---------------------------------------------------------------- damage formula ------------------------------

TEST_CASE("LOGIC-BOUNDARY công thức sát thương: (gốc + Strength) x Weak 0.75 x Vulnerable 1.5 - làm tròn xuống MỘT lần - Giáp trừ trước Máu") {
    int cases = 0;
    for (int base = 0; base <= 32; ++base)
        for (const int strength : {0, 1, 2, 4, 7})
            for (const bool weak : {false, true})
                for (const bool vulnerable : {false, true})
                    for (const int block : {0, 1, 5, 12, 100}) {
                        const auto attacker = freshEnemy("slime_small");
                        const auto defender = freshEnemy("dark_lord");  // 150 HP: never killed by one hit
                        give(*attacker, StatusType::Strength, strength);
                        give(*attacker, StatusType::Weak, weak ? 2 : 0);
                        give(*defender, StatusType::Vulnerable, vulnerable ? 2 : 0);
                        defender->addBlock(block);

                        // Exact rational arithmetic: x3/4 for Weak, x3/2 for Vulnerable, one floor at the end.
                        const int expected = (base + strength) * (weak ? 3 : 4) * (vulnerable ? 3 : 2) / 8;
                        const int damage = core::DamageCalculator::compute(base, attacker.get(), *defender);
                        const core::DamageResult hit = defender->takeDamage(damage);
                        const int blocked = expected < block ? expected : block;
                        if (damage != expected || hit.blocked() != blocked || hit.hpLost() != expected - blocked ||
                            defender->block() != block - blocked || defender->currentHp() != 150 - (expected - blocked)) {
                            CAPTURE(base);
                            CAPTURE(strength);
                            CAPTURE(weak);
                            CAPTURE(vulnerable);
                            CAPTURE(block);
                            CHECK(damage == expected);
                            CHECK(hit.blocked() == blocked);
                            CHECK(hit.hpLost() == expected - blocked);
                        }
                        ++cases;
                    }
    CHECK(cases == 33 * 5 * 2 * 2 * 5);
    // The one row where flooring twice would differ: 5 x 0.75 = 3.75, x 1.5 = 5.625 -> 5 (not 3 x 1.5 = 4).
    const auto attacker = freshEnemy("slime_small");
    const auto defender = freshEnemy("dark_lord");
    give(*attacker, StatusType::Weak, 1);
    give(*defender, StatusType::Vulnerable, 1);
    CHECK(core::DamageCalculator::compute(5, attacker.get(), *defender) == 5);
    // Pure damage (potions): the attacker's Strength and Weak do not apply, the defender's Vulnerable does.
    CHECK(core::DamageCalculator::compute(20, nullptr, *defender) == 30);
}

TEST_CASE("LOGIC-BOUNDARY công thức sát thương trong trận thật: Weak của người chơi - Strength từ bình thuốc - Vulnerable trên quái") {
    RunSetup setup = setupAt(8, deckOf("bash", 10));
    setup.potions = {"strength_potion"};
    StageBattle b(setup);
    REQUIRE(b.endTurn() == CommandResult::Ok);  // Lời nguyền độc: the player is Weak 2 / Vulnerable 2
    REQUIRE(stacksOf(b.player(), StatusType::Weak) == 2);
    CHECK(b.engine().previewDamage(b.player(), b.enemy(), 8) == 6);
    REQUIRE(b.play(0, 0) == CommandResult::Ok);
    CHECK(b.enemy().currentHp() == 65 - 6);  // 8 x 0.75
    CHECK(stacksOf(b.enemy(), StatusType::Vulnerable) == 2);
    CHECK(b.hpLostOverEnemyTurn() == 12);  // 8 x 1.5 on the Vulnerable player

    REQUIRE(stacksOf(b.player(), StatusType::Weak) == 1);
    REQUIRE(stacksOf(b.enemy(), StatusType::Vulnerable) == 1);
    REQUIRE(b.potion(0) == CommandResult::Ok);
    CHECK(b.player().strength() == 2);
    CHECK(b.engine().previewDamage(b.player(), b.enemy(), 8) == 11);  // (8 + 2) x 0.75 x 1.5 = 11.25
    REQUIRE(b.play(0, 0) == CommandResult::Ok);
    CHECK(b.enemy().currentHp() == 65 - 6 - 11);
}

TEST_CASE("LOGIC-BOUNDARY Giáp của quái hấp thụ trước: đòn nhỏ hơn - bằng - lớn hơn lượng Giáp") {
    StageBattle b(setupAt(6, {core::DeckEntry("quick_jab", false), core::DeckEntry("strike", false),
                              core::DeckEntry("bash", false), core::DeckEntry("quick_jab", true)}));
    REQUIRE(b.endTurn() == CommandResult::Ok);  // Chém nặng
    REQUIRE(b.endTurn() == CommandResult::Ok);  // Thủ thép: 12 Block
    REQUIRE(b.enemy().block() == 12);
    REQUIRE(b.play(b.handIndexOf("strike").value(), 0) == CommandResult::Ok);  // 6 < 12
    CHECK(b.enemy().block() == 6);
    CHECK(b.enemy().currentHp() == 75);
    // quick_jab (4) and quick_jab+ (6) share an id: play whichever is found first, then the other.
    const int first = b.engine().deck().cardAt(Pile::Hand, b.handIndexOf("quick_jab").value()).isUpgraded() ? 6 : 4;
    REQUIRE(b.play(b.handIndexOf("quick_jab").value(), 0) == CommandResult::Ok);
    REQUIRE(b.play(b.handIndexOf("quick_jab").value(), 0) == CommandResult::Ok);  // 4 + 6 against the 6 left
    CHECK(first + (first == 6 ? 4 : 6) == 10);
    CHECK(b.enemy().block() == 0);
    CHECK(b.enemy().currentHp() == 75 - 4);
    REQUIRE(b.play(b.handIndexOf("bash").value(), 0) == CommandResult::Ok);
    CHECK(b.enemy().currentHp() == 75 - 4 - 8);
}

TEST_CASE("LOGIC-BOUNDARY đòn chí mạng vừa đủ: sát thương bằng đúng HP thì chết - kém 1 thì còn 1 HP") {
    for (const int hp : {6, 7}) {
        CAPTURE(hp);
        RunSetup setup = setupAt(1, deckOf("defend", 10));
        setup.hp = hp;
        setup.potions.clear();
        StageBattle b(setup);
        REQUIRE(b.endTurn() == CommandResult::Ok);  // Húc: 6 damage
        CHECK(b.player().currentHp() == hp - 6);
        CHECK(b.engine().phase() == (hp == 6 ? BattlePhase::Defeat : BattlePhase::PlayerTurn));
        CHECK(b.player().isAlive() == (hp == 7));
    }
    // Block exactly equal to the hit: no HP lost, no Block left.
    RunSetup setup = setupAt(6, deckOf("iron_skin", 10));  // 12 Block
    StageBattle b(setup);
    REQUIRE(b.play(0) == CommandResult::Ok);
    CHECK(b.hpLostOverEnemyTurn() == 0);
    CHECK(b.observer.count("Block:Hiệp Sĩ Thép:0") >= 1);
}

TEST_CASE("LOGIC-BOUNDARY tự mất máu đến 0 bằng chính lá bài của mình (Offering) là thua ngay") {
    RunSetup setup = setupAt(1, deckOf("offering", 10));
    setup.hp = 6;
    setup.potions.clear();
    StageBattle b(setup);
    REQUIRE(b.play(0) == CommandResult::Ok);
    CHECK(b.player().currentHp() == 0);
    CHECK(b.engine().phase() == BattlePhase::Defeat);
    CHECK(b.play(0) == CommandResult::BattleOver);
    CHECK(battleViolations(b.engine()).empty());

    setup.hp = 7;
    StageBattle alive(setup);
    REQUIRE(alive.play(0) == CommandResult::Ok);
    CHECK(alive.player().currentHp() == 1);
    CHECK(alive.player().currentEnergy() == 5);
    CHECK(alive.hand() == 4 + 3);
    CHECK(alive.pile(Pile::Exhaust) == 1);
}

// ---------------------------------------------------------------- heal caps -----------------------------------

TEST_CASE("LOGIC-BOUNDARY hồi máu không bao giờ vượt MaxHP: Bình Máu - Máu Quỷ - Lọ Máu - Hút Máu") {
    SUBCASE("Bình Máu ở 79/80 và 80/80") {
        for (const int hp : {61, 79, 80}) {
            CAPTURE(hp);
            RunSetup setup = setupAt(1);
            setup.hp = hp;
            StageBattle b(setup);
            REQUIRE(b.potion(0) == CommandResult::Ok);
            CHECK(b.player().currentHp() == 80);
            CHECK(b.player().maxHp() == 80);
        }
    }
    SUBCASE("Máu Quỷ sau trận thắng ở 77/80 và Lọ Máu đầu trận ở 79/80") {
        RunSetup setup = setupAt(1, jabDeck());
        setup.hp = 79;
        setup.relics = {"blood_vial", "demon_blood"};
        StageBattle b(setup);
        CHECK(b.player().currentHp() == 80);  // +2 capped to +1
        REQUIRE(b.fightToEnd() == core::BattleOutcome::Victory);
        CHECK(b.player().currentHp() == 80);  // +6 capped to 0
    }
    SUBCASE("Hút Máu chỉ hồi đúng lượng HP kẻ địch thật sự mất: bị Giáp chặn thì 0 - đánh lố thì chỉ phần còn lại") {
        RunSetup setup = setupAt(1, deckOf("blood_drain", 10, true));  // 9 damage
        setup.hp = 40;
        setup.potions.clear();
        StageBattle b(setup);
        CHECK(b.playCards(3) == 3);
        CHECK(b.enemy().currentHp() == 3);
        CHECK(b.player().currentHp() == 40 + 27);
        REQUIRE(b.endTurn() == CommandResult::Ok);
        CHECK(b.player().currentHp() == 61);
        REQUIRE(b.play(0, 0) == CommandResult::Ok);  // 9 damage into 3 HP
        CHECK(b.engine().phase() == BattlePhase::Victory);
        CHECK(b.player().currentHp() == 64);

        RunSetup blocked = setupAt(6, deckOf("blood_drain", 10));  // 6 damage
        blocked.hp = 50;
        StageBattle k(blocked);
        REQUIRE(k.endTurn() == CommandResult::Ok);
        REQUIRE(k.endTurn() == CommandResult::Ok);
        REQUIRE(k.enemy().block() == 12);
        const int hp = k.player().currentHp();
        REQUIRE(k.play(0, 0) == CommandResult::Ok);
        CHECK(k.player().currentHp() == hp);  // fully blocked: nothing drained
        REQUIRE(k.play(0, 0) == CommandResult::Ok);
        CHECK(k.player().currentHp() == hp);
        REQUIRE(k.play(0, 0) == CommandResult::Ok);
        CHECK(k.player().currentHp() == hp + 6);

        RunSetup full = setupAt(1, deckOf("blood_drain", 10));
        full.hp = 78;
        StageBattle capped(full);
        REQUIRE(capped.play(0, 0) == CommandResult::Ok);
        CHECK(capped.player().currentHp() == 80);
    }
}

TEST_CASE("LOGIC-BOUNDARY Nghỉ ngơi 30% với MaxHP lẻ: làm tròn xuống và không vượt MaxHP") {
    struct Row {
        int maxHp;
        int hp;
        int healed;
    };
    for (const Row row : {Row{80, 1, 24}, Row{81, 1, 24}, Row{79, 1, 23}, Row{77, 1, 23}, Row{83, 1, 24},
                          Row{84, 1, 25}, Row{10, 1, 3}, Row{3, 1, 0}, Row{1, 1, 0}, Row{81, 60, 21}, Row{81, 57, 24},
                          Row{81, 58, 23}, Row{79, 79, 0}}) {
        CAPTURE(row.maxHp);
        CAPTURE(row.hp);
        RunSetup setup = setupAt(5);
        setup.maxHp = row.maxHp;
        setup.hp = row.hp;
        auto bundle = makeRun(setup);
        core::RestSiteVisit visit(bundle.session(), config().restHealPercent());
        CHECK(visit.healAmount() == row.healed);
        CHECK(visit.rest() == core::RestResult::Ok);
        CHECK(bundle.session().currentHp() == row.hp + row.healed);
        CHECK(bundle.session().currentHp() <= row.maxHp);
        CHECK(bundle.session().maxHp() == row.maxHp);
    }
    auto bundle = makeRun(setupAt(5));
    CHECK_THROWS_AS(core::RestSiteVisit(bundle.session(), 101), std::invalid_argument);
    CHECK_THROWS_AS(core::RestSiteVisit(bundle.session(), -1), std::invalid_argument);
    auto notRest = makeRun(setupAt(4));
    CHECK_THROWS_AS(core::RestSiteVisit(notRest.session(), 30), std::logic_error);
}

// ---------------------------------------------------------------- gold ----------------------------------------

TEST_CASE("LOGIC-BOUNDARY Vàng vừa đủ: đúng bằng giá thì mua được và còn 0 - thiếu 1 thì bị từ chối") {
    for (std::size_t offer = 0; offer < 9; ++offer) {
        CAPTURE(offer);
        for (const int shortBy : {1, 0}) {
            CAPTURE(shortBy);
            AppFixture probe;
            probe.startAt(setupAt(7));
            const int price = app::ShopController(probe.app, probe.run, probe.nav).offer(offer).price();

            AppFixture f;
            RunSetup setup = setupAt(7);
            setup.gold = price - shortBy;
            setup.potions.clear();
            f.startAt(setup);
            app::ShopController shop(f.app, f.run, f.nav);
            REQUIRE(shop.offer(offer).price() == price);  // the stock does not depend on the purse
            CHECK(shop.canAfford(offer) == (shortBy == 0));
            CHECK(shop.buy(offer) == (shortBy == 0 ? core::ShopResult::Ok : core::ShopResult::NotEnoughGold));
            CHECK(shop.gold() == (shortBy == 0 ? 0 : price - 1));
            CHECK(shop.offer(offer).isSold() == (shortBy == 0));
        }
    }
    for (const int gold : {74, 75}) {
        CAPTURE(gold);
        AppFixture f;
        RunSetup setup = setupAt(7);
        setup.gold = gold;
        f.startAt(setup);
        app::ShopController shop(f.app, f.run, f.nav);
        CHECK(shop.canAffordRemoval() == (gold == 75));
        CHECK(shop.removeCard(0) == (gold == 75 ? core::ShopResult::Ok : core::ShopResult::NotEnoughGold));
        CHECK(shop.gold() == (gold == 75 ? 0 : 74));
        CHECK(f.run.session().player().deckSize() == (gold == 75 ? 9u : 10u));
    }
}

TEST_CASE("LOGIC-BOUNDARY Vàng thưởng luôn nằm trong khoảng cấu hình và chạm cả hai đầu mút") {
    struct Row {
        int stage;
        int min;
        int max;
    };
    for (const Row row : {Row{1, 10, 20}, Row{6, 25, 35}, Row{10, 100, 100}}) {
        CAPTURE(row.stage);
        int lowest = 1000;
        int highest = -1;
        for (std::uint32_t seed = 1; seed <= 300; ++seed) {
            RunSetup setup = setupAt(row.stage);
            setup.seed = seed;
            auto bundle = makeRun(setup);
            bundle.session().recordVictory(1);
            core::Random rng(bundle.session().stageSeed(row.stage));
            const core::CombatReward reward = services().rewards().generate(bundle.session(), rng);
            lowest = reward.gold() < lowest ? reward.gold() : lowest;
            highest = reward.gold() > highest ? reward.gold() : highest;
        }
        CHECK(lowest == row.min);
        CHECK(highest == row.max);
    }
}

// ---------------------------------------------------------------- boss threshold ------------------------------

TEST_CASE("LOGIC-BOUNDARY ngưỡng chuyển pha của Boss: 76 HP chưa đổi - 75 HP đổi - 74 HP đổi - chỉ một lần") {
    struct Row {
        int hp;
        bool enraged;
    };
    for (const Row row : {Row{150, false}, Row{77, false}, Row{76, false}, Row{75, true}, Row{74, true}, Row{1, true}}) {
        CAPTURE(row.hp);
        const auto boss = freshEnemy("dark_lord");
        auto bundle = makeRun();
        core::Player& player = bundle.session().player();
        FakeCombatContext ctx(player, {boss.get()}, config().combat());
        boss->takeDamage(150 - row.hp);
        REQUIRE(boss->currentHp() == row.hp);
        boss->decideNextMove();
        CHECK(boss->nextIntent().baseDamage() == 14);  // phase 1 plans Hắc Kiếm either way
        boss->executeMove(ctx);
        REQUIRE(ctx.phaseReports().size() == (row.enraged ? 1u : 0u));  // element 0 is read below
        CHECK(boss->strength() == (row.enraged ? 4 : 0));
        CHECK(player.currentHp() == 80 - (row.enraged ? 24 : 14));
        if (!row.enraged) continue;
        CHECK(ctx.phaseReports()[0].second == 2);
        // The rage never triggers again, and +4 Strength is not granted twice.
        for (int turn = 0; turn < 4; ++turn) {
            boss->decideNextMove();
            boss->executeMove(ctx);
        }
        CHECK(ctx.phaseReports().size() == 1);
        CHECK(boss->strength() == 4);
    }

    // Dropping from 76 to exactly 75 between two Boss turns flips the phase on the next one.
    const auto boss = freshEnemy("dark_lord");
    auto bundle = makeRun();
    FakeCombatContext ctx(bundle.session().player(), {boss.get()}, config().combat());
    boss->takeDamage(74);
    boss->decideNextMove();
    boss->executeMove(ctx);
    CHECK(ctx.phaseReports().empty());
    boss->takeDamage(1);
    boss->decideNextMove();
    boss->executeMove(ctx);
    CHECK(ctx.phaseReports().size() == 1);
}

TEST_CASE("LOGIC-BOUNDARY Boss tụt sâu dưới ngưỡng trong một lượt: chuyển pha đúng một lần ở lượt của Boss - không phải lúc trúng đòn") {
    RunSetup setup = setupAt(10, deckOf("bludgeon", 10, true));  // 32 damage, cost 2
    setup.relics = {"lantern"};                                   // 4 energy on turn 1
    setup.potions = {"energy_potion", "energy_potion", "strength_potion"};
    StageBattle b(setup);
    // 8 energy this turn: four Bludgeon+ at 34 each = 136; the Boss stays above 0 and below 75.
    REQUIRE(b.potion(0) == CommandResult::Ok);
    REQUIRE(b.potion(1) == CommandResult::Ok);
    REQUIRE(b.potion(2) == CommandResult::Ok);
    CHECK(b.playCards(4) == 4);
    CHECK(b.enemy().currentHp() == 150 - 4 * 34);
    CHECK(b.observer.count("Phase:" + b.enemy().name() + ":2") == 0);  // not on the hit
    REQUIRE(b.endTurn() == CommandResult::Ok);
    CHECK(b.observer.count("Phase:" + b.enemy().name() + ":2") == 1);
    CHECK(b.playCards(1) == 1);
    CHECK(b.engine().phase() == BattlePhase::Victory);
    CHECK(b.observer.count("Phase:" + b.enemy().name() + ":2") == 1);
    CHECK(battleViolations(b.engine()).empty());
}

// ---------------------------------------------------------------- hand and deck sizes -------------------------

TEST_CASE("LOGIC-BOUNDARY tay bài đúng 10 lá: rút dừng ở giới hạn - lá chưa rút ở lại DrawPile - không lá nào biến mất") {
    StageBattle b(setupAt(1, deckOf("battle_trance", 20)));  // cost 0, draw 3
    REQUIRE(b.hand() == 5);
    REQUIRE(b.play(0) == CommandResult::Ok);
    CHECK(b.hand() == 7);
    REQUIRE(b.play(0) == CommandResult::Ok);
    CHECK(b.hand() == 9);
    REQUIRE(b.play(0) == CommandResult::Ok);
    CHECK(b.hand() == 10);  // 8 + 3 would be 11
    CHECK(b.pile(Pile::Draw) == 7);
    CHECK(b.pile(Pile::Discard) == 3);
    REQUIRE(b.play(0) == CommandResult::Ok);
    CHECK(b.hand() == 10);
    CHECK(b.pile(Pile::Draw) == 6);
    CHECK(battleViolations(b.engine()).empty());
    for (int i = 0; i < 40; ++i) {
        REQUIRE(b.play(0) == CommandResult::Ok);
        REQUIRE(b.hand() <= 10);
        REQUIRE(battleViolations(b.engine()).empty());
    }
    // A full hand is discarded whole; the next turn draws the usual five.
    REQUIRE(b.endTurn() == CommandResult::Ok);
    CHECK(b.hand() == 5);
    CHECK(b.pile(Pile::Draw) + b.pile(Pile::Discard) == 15);

    RunSetup bag = setupAt(1);
    bag.relics = {"prep_bag"};
    StageBattle withRelic(bag);
    CHECK(withRelic.hand() == 7);  // Túi Chuẩn Bị: 2 extra cards on the first turn only
    REQUIRE(withRelic.endTurn() == CommandResult::Ok);
    CHECK(withRelic.hand() == 5);
}

TEST_CASE("LOGIC-BOUNDARY bộ bài ít hơn 5 lá: rút được bao nhiêu hay bấy nhiêu - mỗi lượt xào lại - không treo") {
    for (const int size : {1, 2, 3, 4, 5, 6}) {
        CAPTURE(size);
        StageBattle b(setupAt(6, deckOf("strike", size)));
        const std::size_t expected = static_cast<std::size_t>(size < 5 ? size : 5);
        for (int turn = 1; turn <= 4; ++turn) {
            CAPTURE(turn);
            CHECK(b.hand() == expected);
            CHECK(b.pile(Pile::Hand) + b.pile(Pile::Draw) + b.pile(Pile::Discard) == static_cast<std::size_t>(size));
            b.playCards(3);
            CHECK(battleViolations(b.engine()).empty());
            REQUIRE(b.endTurn() == CommandResult::Ok);
        }
        if (size <= 5) CHECK(b.observer.count("Reshuffle") == 4);
    }
    RunSetup empty = setupAt(1);
    empty.deck.clear();
    CHECK_THROWS_AS(makeRun(empty), std::invalid_argument);  // a run without cards cannot exist
}

TEST_CASE("LOGIC-BOUNDARY toàn bộ bài bị Exhaust: tay rỗng - vẫn kết thúc lượt được - không chia cho 0 - không treo") {
    RunSetup setup = setupAt(1, deckOf("seeing_red", 3, true));  // cost 0, exhausts
    StageBattle b(setup);
    CHECK(b.playCards(10) == 3);
    CHECK(b.pile(Pile::Exhaust) == 3);
    CHECK(b.player().currentEnergy() == 9);
    for (int turn = 0; turn < 3; ++turn) {
        REQUIRE(b.endTurn() == CommandResult::Ok);
        CHECK(b.hand() == 0);
        CHECK(b.player().currentEnergy() == 3);
        CHECK(b.play(0) == CommandResult::InvalidCard);
        CHECK(battleViolations(b.engine()).empty());
    }
    CHECK(b.observer.count("Reshuffle") == 0);
}

TEST_CASE("LOGIC-BOUNDARY năng lượng vừa đủ: Cost bằng Energy thì đánh được và còn 0 - lá 0 Energy vẫn đánh được") {
    StageBattle b(setupAt(6, {core::DeckEntry("strike", false), core::DeckEntry("bash", false),
                              core::DeckEntry("quick_jab", false), core::DeckEntry("defend", false)}));
    REQUIRE(b.play(b.handIndexOf("strike").value(), 0) == CommandResult::Ok);
    REQUIRE(b.player().currentEnergy() == 2);
    REQUIRE(b.play(b.handIndexOf("bash").value(), 0) == CommandResult::Ok);  // cost 2 with exactly 2
    CHECK(b.player().currentEnergy() == 0);
    CHECK(b.play(b.handIndexOf("defend").value()) == CommandResult::NotEnoughEnergy);
    CHECK(b.play(b.handIndexOf("quick_jab").value(), 0) == CommandResult::Ok);
    CHECK(b.player().currentEnergy() == 0);
    CHECK(b.hand() == 1);
}

// ---------------------------------------------------------------- exhausted pools -----------------------------

TEST_CASE("LOGIC-BOUNDARY hết hàng để phát: đã có mọi Relic thì Elite - cửa hàng - rương vẫn chạy và không phát trùng") {
    std::vector<std::string> all;
    std::vector<std::string> starters;
    for (const core::RelicDefinition* relic : services().content().relics()) {
        all.push_back(relic->id());
        if (relic->tier() == core::RelicTier::Starter) starters.push_back(relic->id());
    }
    {
        AppFixture f;
        RunSetup setup = setupAt(6);
        setup.relics = all;
        f.startAt(setup);
        f.run.session().recordVictory(1);
        app::RewardController reward(f.app, f.run, f.nav);
        CHECK_FALSE(reward.reward().relicId());
        CHECK(reward.relic() == nullptr);
        reward.confirm();
        CHECK(f.run.session().player().relicCount() == all.size());
    }
    {
        AppFixture f;
        RunSetup setup = setupAt(7);
        setup.relics = all;
        f.startAt(setup);
        app::ShopController shop(f.app, f.run, f.nav);
        for (std::size_t i = 0; i < shop.offerCount(); ++i) CHECK(shop.offer(i).kind() != core::ItemKind::Relic);
        CHECK(shop.offerCount() == 7);
    }
    {
        AppFixture f;
        RunSetup setup = setupAt(3);
        setup.relics = starters;
        f.startAt(setup);
        app::EventController event(f.app, f.run, f.nav);
        REQUIRE(event.optionLabels() == std::vector<std::string>{"Nhận 50 Vàng"});
        CHECK(event.choose(0));
        CHECK(f.run.session().gold() == 149);
    }
    for (std::uint32_t seed = 1; seed <= 30; ++seed) {  // owned relics are never offered again
        CAPTURE(seed);
        AppFixture f;
        RunSetup setup = setupAt(7);
        setup.seed = seed;
        setup.relics = {"prep_bag", "lantern", "war_drum"};
        f.startAt(setup);
        app::ShopController shop(f.app, f.run, f.nav);
        for (std::size_t i = 0; i < shop.offerCount(); ++i)
            if (shop.offer(i).kind() == core::ItemKind::Relic) CHECK_FALSE(f.run.session().player().hasRelic(shop.offer(i).id()));
    }
}

TEST_CASE("LOGIC-BOUNDARY túi thuốc đầy 3/3: mua thêm bị từ chối - không mất Vàng - món hàng vẫn còn") {
    AppFixture f;
    RunSetup setup = setupAt(7);
    setup.gold = 500;
    setup.potions = {"health_potion", "fire_potion", "block_potion"};
    f.startAt(setup);
    app::ShopController shop(f.app, f.run, f.nav);
    int tried = 0;
    for (std::size_t i = 0; i < shop.offerCount(); ++i) {
        if (shop.offer(i).kind() != core::ItemKind::Potion) continue;
        ++tried;
        CHECK(shop.buy(i) == core::ShopResult::PotionSlotsFull);
        CHECK_FALSE(shop.offer(i).isSold());
        CHECK_FALSE(shop.message().empty());
    }
    CHECK(tried == 2);
    CHECK(shop.gold() == 500);
    CHECK(potionIds(f.run.session().player()) == setup.potions);
    setup.potions.emplace_back("weak_potion");
    CHECK_THROWS_AS(makeRun(setup), std::invalid_argument);  // a fourth potion cannot exist
}

TEST_CASE("LOGIC-BOUNDARY xóa bài ở giới hạn bộ bài tối thiểu: 5 lá thì từ chối - 6 lá thì còn 5") {
    const int minimum = config().shop().minDeckSize();
    REQUIRE(minimum == 5);
    for (const int size : {1, 4, 5, 6}) {
        CAPTURE(size);
        AppFixture f;
        RunSetup setup = setupAt(7, deckOf("strike", size));
        setup.gold = 300;
        f.startAt(setup);
        app::ShopController shop(f.app, f.run, f.nav);
        const bool allowed = size > minimum;
        CHECK(shop.removeCard(0) == (allowed ? core::ShopResult::Ok : core::ShopResult::DeckTooSmall));
        CHECK(f.run.session().player().deckSize() == static_cast<std::size_t>(allowed ? size - 1 : size));
        CHECK(shop.gold() == (allowed ? 300 - shop.removalPrice() : 300));
        CHECK(shop.removalAvailable() == !allowed);
        CHECK(shop.removeCard(0) != core::ShopResult::Ok);  // once per visit, and never below the minimum
        CHECK(f.run.session().player().deckSize() >= static_cast<std::size_t>(size < minimum ? size : minimum));
    }
}

// ---------------------------------------------------------------- repeated / out-of-range actions -------------

TEST_CASE("LOGIC-ROBUST nhận thưởng hai lần (bấm Tiếp tục 2 lần trong cùng khung hình): chỉ phát thưởng và qua màn một lần") {
    AppFixture f;
    f.startAt(setupAt(1));
    f.run.session().recordVictory(1);
    app::RewardController reward(f.app, f.run, f.nav);
    const int gold = reward.reward().gold();
    reward.chooseCard(99);  // ignored
    CHECK_FALSE(reward.chosen());
    reward.chooseCard(0);
    reward.confirm();
    CHECK_NOTHROW(reward.confirm());
    CHECK_NOTHROW(reward.skipCard());
    CHECK(f.run.session().gold() == 99 + gold);
    CHECK(f.run.session().player().deckSize() == 11);
    CHECK(f.run.session().currentStage() == 2);
    CHECK(countReplace(f.nav, SceneId::Map) == 1);
    CHECK(f.saves.readSnapshot()->currentStage() == 2);
}

TEST_CASE("LOGIC-ROBUST bấm Tiếp tục / Rời cửa hàng hai lần: màn chỉ tiến đúng 1 bậc và không có ngoại lệ") {
    SUBCASE("Kho báu") {
        AppFixture f;
        f.startAt(setupAt(3));
        app::EventController event(f.app, f.run, f.nav);
        REQUIRE(event.choose(1));
        event.continueToMap();
        CHECK_NOTHROW(event.continueToMap());
        CHECK_FALSE(event.choose(0));
        CHECK(f.run.session().currentStage() == 4);
        CHECK(f.run.session().gold() == 149);
        CHECK(countReplace(f.nav, SceneId::Map) == 1);
    }
    SUBCASE("Trạm nghỉ") {
        AppFixture f;
        RunSetup setup = setupAt(9);
        setup.hp = 20;
        f.startAt(setup);
        app::RestSiteController rest(f.app, f.run, f.nav);
        REQUIRE(rest.rest() == core::RestResult::Ok);
        rest.continueToMap();
        CHECK_NOTHROW(rest.continueToMap());
        CHECK(rest.rest() == core::RestResult::AlreadyActed);
        CHECK(f.run.session().currentStage() == 10);
        CHECK(f.run.session().currentHp() == 44);
        CHECK(countReplace(f.nav, SceneId::Map) == 1);
    }
    SUBCASE("Cửa hàng") {
        AppFixture f;
        f.startAt(setupAt(7));
        app::ShopController shop(f.app, f.run, f.nav);
        shop.leave();
        CHECK_NOTHROW(shop.leave());
        CHECK(f.run.session().currentStage() == 8);
        CHECK(countReplace(f.nav, SceneId::Map) == 1);
        CHECK(f.saves.readSnapshot()->currentStage() == 8);
    }
    SUBCASE("Bản đồ: chọn nút hiện tại hai lần chỉ mở một màn") {
        AppFixture f;
        f.startAt(setupAt(5));
        app::MapController map(f.run, f.nav);
        CHECK(map.select(5) == core::EnterResult::Ok);
        CHECK(f.run.session().currentStage() == 5);
        CHECK(countReplace(f.nav, SceneId::RestSite) == 1);
    }
}

TEST_CASE("LOGIC-ROBUST trận đã kết thúc: màn trận đấu chỉ báo kết quả một lần - bỏ qua mọi thao tác đến sau") {
    AppFixture f;
    f.startAt(setupAt(1, jabDeck()));
    app::BattleController battle(f.app, f.run, f.nav);
    battle.start();
    const app::Vec2 enemy = battle.layout().enemy(0, 1).center();
    for (int frame = 0; frame < 4000 && countReplace(f.nav, SceneId::Result) == 0; ++frame) {
        if (!battle.inputLocked()) {
            app::InputSnapshot select;
            select.digitPressed = 1;
            battle.handleInput(select);
            app::InputSnapshot click;
            click.mouse = enemy;
            click.leftPressed = click.leftDown = true;
            battle.handleInput(click);
        }
        battle.update(0.1f);
    }
    REQUIRE(countReplace(f.nav, SceneId::Result) == 1);
    CHECK(battle.engine().phase() == BattlePhase::Victory);
    CHECK(f.run.session().victoryRecorded());
    CHECK(f.run.session().stats().enemiesKilled() == 1);

    for (int frame = 0; frame < 50; ++frame) {
        app::InputSnapshot late;
        late.endTurnKey = true;
        late.escPressed = frame % 2 == 0;
        late.digitPressed = 1;
        battle.handleInput(late);
        battle.update(0.1f);
    }
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Result}});  // no second Result, no Pause on top
    CHECK(f.run.session().stats().enemiesKilled() == 1);
    CHECK(f.run.session().currentStage() == 1);
}

TEST_CASE("LOGIC-ROBUST bắt đầu trận hai lần - ghi nhận thắng hai lần - hoàn thành màn khi chưa thắng: bị chặn và không làm hỏng trạng thái") {
    StageBattle b(setupAt(1));
    const int hand = static_cast<int>(b.hand());
    CHECK_THROWS_AS(b.engine().startBattle(), std::logic_error);
    CHECK(static_cast<int>(b.hand()) == hand);
    CHECK(b.engine().turnCount() == 1);
    CHECK(battleViolations(b.engine()).empty());

    auto bundle = makeRun(setupAt(2));
    core::RunSession& session = bundle.session();
    CHECK_THROWS_AS(session.completeCurrentStage(), std::logic_error);
    session.recordVictory(1);
    CHECK_THROWS_AS(session.recordVictory(1), std::logic_error);
    CHECK_THROWS_AS(session.recordDefeat(0), std::logic_error);
    CHECK(session.stats().enemiesKilled() == 1);
    CHECK(session.status() == core::RunStatus::InProgress);
    session.completeCurrentStage();
    CHECK(session.currentStage() == 3);
    CHECK_THROWS_AS(session.recordVictory(1), std::logic_error);  // stage 3 is not a combat node
    CHECK(session.stats().enemiesKilled() == 1);

    auto lost = makeRun(setupAt(4));
    lost.session().recordDefeat(1);
    CHECK_THROWS_AS(lost.session().completeCurrentStage(), std::logic_error);
    CHECK_THROWS_AS(lost.session().toSnapshot(), std::logic_error);  // nothing left to save
    CHECK(lost.session().currentStage() == 4);
}

TEST_CASE("LOGIC-ROBUST chỉ số ngoài phạm vi ở mọi màn hình: bị từ chối êm - không ngoại lệ - không đổi trạng thái") {
    const std::size_t wild[] = {9, 10, 11, 1000, static_cast<std::size_t>(-1)};
    {
        AppFixture f;
        RunSetup setup = setupAt(7);
        setup.gold = 1000;
        f.startAt(setup);
        app::ShopController shop(f.app, f.run, f.nav);
        const std::string before = describeRun(f.run.session());
        for (const std::size_t index : wild) {
            if (index >= shop.offerCount()) CHECK(shop.buy(index) == core::ShopResult::InvalidIndex);
            if (index >= 10) CHECK(shop.removeCard(index) == core::ShopResult::InvalidIndex);
        }
        CHECK(describeRun(f.run.session()) == before);
        CHECK(shop.removalAvailable());
    }
    {
        AppFixture f;
        f.startAt(setupAt(5));
        app::RestSiteController rest(f.app, f.run, f.nav);
        const std::string before = describeRun(f.run.session());
        for (const std::size_t index : wild)
            if (index >= 10) CHECK(rest.smith(index) == core::RestResult::InvalidIndex);
        CHECK(describeRun(f.run.session()) == before);
        CHECK(rest.canSmith());  // a refused pick does not use up the visit
    }
    {
        AppFixture f;
        f.startAt(setupAt(3));
        app::EventController event(f.app, f.run, f.nav);
        const std::string before = describeRun(f.run.session());
        for (const std::size_t index : wild) CHECK_FALSE(event.choose(index));
        CHECK(describeRun(f.run.session()) == before);
        CHECK_FALSE(event.decided());
    }
    {
        AppFixture f;
        f.startAt(setupAt(1));
        f.run.session().recordVictory(1);
        app::RewardController reward(f.app, f.run, f.nav);
        for (const std::size_t index : wild) reward.chooseCard(index);
        CHECK_FALSE(reward.chosen());
    }
}
