#include <vector>

#include "app/AppTestSupport.h"
#include "doctest/doctest.h"
#include "game/app/BattleController.h"
#include "game/app/BattleHUDView.h"
#include "game/app/BattleInputController.h"
#include "game/app/BattleLayout.h"
#include "game/app/BattleSession.h"
#include "game/app/VisualEventQueue.h"
#include "game/core/Card.h"
#include "game/core/Commands.h"
#include "game/core/Enemy.h"
#include "game/core/Player.h"
#include "game/core/Random.h"

using namespace game;
using namespace game::test;
using app::BattleInputController;
using app::InputSnapshot;
using app::Vec2;
using Mode = BattleInputController::Mode;

namespace {

RunSetup allStrikes() {
    RunSetup setup;
    setup.deck.assign(10, core::DeckEntry("strike", false));
    setup.potions = {"fire_potion"};
    return setup;
}

// A battle on stage 1 with an input controller, as the battle screen would build it.
struct InputBattle {
    explicit InputBattle(const RunSetup& setup = allStrikes())
        : bundle(makeRun(setup)),
          battle(bundle.session(), std::make_unique<core::Random>(bundle.session().stageSeed(1)), services()),
          input(battle.engine(), layout) {
        battle.engine().startBattle();
    }
    core::CombatEngine& engine() { return battle.engine(); }
    Vec2 card(std::size_t i) { return layout.handCard(i, engine().deck().size(core::Pile::Hand)).center(); }
    Vec2 enemy() { return layout.enemy(0, engine().enemyCount()).center(); }

    void drag(Vec2 from, Vec2 to, bool locked = false) {
        InputSnapshot press;
        press.mouse = from;
        press.leftPressed = press.leftDown = true;
        input.handle(press, locked);
        InputSnapshot release;
        release.mouse = to;
        release.leftReleased = true;
        input.handle(release, locked);
    }
    void click(Vec2 at, bool right = false) {
        InputSnapshot in;
        in.mouse = at;
        (right ? in.rightPressed : in.leftPressed) = true;
        input.handle(in, false);
    }

    infra::RunBundle bundle;
    app::BattleSession battle;
    app::BattleLayout layout;
    BattleInputController input;
};

}  // namespace

TEST_CASE("BattleInputController drop of targeted card on empty space sends nothing") {
    InputBattle b;
    b.drag(b.card(0), {640.0f, 100.0f});  // above the line but not on an enemy
    CHECK(b.engine().deck().size(core::Pile::Hand) == 5);
    CHECK(b.engine().player().currentEnergy() == 3);
    CHECK(b.input.mode() == Mode::Idle);
    CHECK_FALSE(b.input.lastRejection());
}

TEST_CASE("BattleInputController drop on enemy plays card") {
    InputBattle b;
    const int hp = b.engine().enemy(0).currentHp();
    b.drag(b.card(0), b.enemy());
    CHECK(b.engine().enemy(0).currentHp() == hp - 6);
    CHECK(b.engine().player().currentEnergy() == 2);
    CHECK(b.engine().deck().size(core::Pile::Hand) == 4);
}

TEST_CASE("BattleInputController hit-test boundary: the enemy's left and top edges count, its right and bottom edges do not") {
    struct Row {
        float dx, dy;  // drop point as a fraction of the enemy's rectangle
        bool hit;
    };
    for (const Row& row : {Row{0.0f, 0.5f, true}, Row{1.0f, 0.5f, false}, Row{0.5f, 0.0f, true}, Row{0.5f, 1.0f, false}}) {
        CAPTURE(row.dx);
        CAPTURE(row.dy);
        InputBattle b;
        const app::Rect area = b.layout.enemy(0, b.engine().enemyCount());
        b.drag(b.card(0), {area.x + area.width * row.dx, area.y + area.height * row.dy});
        CHECK(b.engine().player().currentEnergy() == (row.hit ? 2 : 3));
        CHECK(b.engine().deck().size(core::Pile::Hand) == (row.hit ? 4 : 5));
    }
}

TEST_CASE("BattleInputController drag state follows the pointer") {
    InputBattle b;
    InputSnapshot press;
    press.mouse = b.card(2);
    press.leftPressed = press.leftDown = true;
    b.input.handle(press, false);
    CHECK(b.input.mode() == Mode::DraggingCard);
    CHECK(b.input.activeCard() == std::optional<std::size_t>(2));
    InputSnapshot move;
    move.mouse = b.enemy();
    move.leftDown = true;
    b.input.handle(move, false);
    CHECK(b.input.hoveredEnemy() == std::optional<std::size_t>(0));
    CHECK(b.input.cancel());
    CHECK(b.input.mode() == Mode::Idle);
    CHECK_FALSE(b.input.cancel());
}

TEST_CASE("BattleInputController insufficient energy returns card") {
    InputBattle b;
    for (int i = 0; i < 3; ++i) b.drag(b.card(0), b.enemy());
    REQUIRE(b.engine().player().currentEnergy() == 0);
    if (b.engine().outcome()) return;  // a very weak first enemy could already be dead; nothing left to test
    b.drag(b.card(0), b.enemy());
    CHECK(b.input.lastRejection() == std::optional<core::CommandResult>(core::CommandResult::NotEnoughEnergy));
    CHECK(b.engine().deck().size(core::Pile::Hand) == 2);
}

TEST_CASE("BattleInputController ignores input while locked") {
    InputBattle b;
    b.drag(b.card(0), b.enemy(), true);
    CHECK(b.engine().deck().size(core::Pile::Hand) == 5);
    InputSnapshot endTurn;
    endTurn.endTurnKey = true;
    b.input.handle(endTurn, true);
    CHECK(b.engine().turnCount() == 1);
}

TEST_CASE("BattleInputController end turn button ends the turn") {
    InputBattle b;
    b.click(b.layout.endTurnButton().center());
    CHECK(b.engine().turnCount() == 2);
}

TEST_CASE("BattleInputController keyboard selection plays on enemy click") {
    InputBattle b;
    const int hp = b.engine().enemy(0).currentHp();
    InputSnapshot digit;
    digit.digitPressed = 1;
    b.input.handle(digit, false);
    CHECK(b.input.mode() == Mode::CardSelected);
    b.click({640.0f, 50.0f});  // not an enemy: selection kept
    CHECK(b.input.mode() == Mode::CardSelected);
    b.click(b.enemy());
    CHECK(b.engine().enemy(0).currentHp() == hp - 6);
}

TEST_CASE("BattleInputController keyboard-selected untargeted card: other clicks keep their own meaning") {
    RunSetup setup;
    setup.deck.assign(10, core::DeckEntry("defend", false));
    InputBattle b(setup);
    InputSnapshot digit;
    digit.digitPressed = 1;
    b.input.handle(digit, false);
    REQUIRE(b.input.mode() == Mode::CardSelected);
    b.click(b.layout.endTurnButton().center());  // ends the turn; the selected Defend is not played
    CHECK(b.engine().turnCount() == 2);
    CHECK(b.input.mode() == Mode::Idle);
    CHECK(b.engine().player().block() == 0);

    b.input.handle(digit, false);
    b.click({640.0f, 50.0f});  // above the play line: plays it
    CHECK(b.engine().player().block() > 0);
    CHECK(b.engine().deck().size(core::Pile::Hand) == 4);
}

TEST_CASE("BattleInputController potion targeting cancels on right click") {
    InputBattle b;
    b.click(b.layout.potionSlot(0).center());
    CHECK(b.input.mode() == Mode::TargetingPotion);
    b.click(b.enemy(), true);
    CHECK(b.input.mode() == Mode::Idle);
    CHECK(b.engine().player().potionAt(0) != nullptr);

    b.click(b.layout.potionSlot(0).center());
    b.click(b.enemy());
    CHECK(b.engine().player().potionAt(0) == nullptr);
}

TEST_CASE("VisualEventQueue FIFO and busy until drained") {
    using Kind = app::VisualEventQueue::Kind;
    app::VisualEventQueue q;
    CHECK_FALSE(q.busy());
    q.push({Kind::Damage, core::Side::Enemy, 0, 6, 0.5f, 0, {}});
    q.push({Kind::Block, core::Side::Player, 0, 5, 0.5f, 0, {}});
    CHECK(q.startedCount() == 1);
    q.update(0.25f, 1.0f);
    REQUIRE(q.current());
    CHECK(q.current()->kind == Kind::Damage);
    CHECK(q.progress() == doctest::Approx(0.5f));
    q.update(0.3f, 1.0f);
    REQUIRE(q.current());
    CHECK(q.current()->kind == Kind::Block);
    CHECK(q.startedCount() == 2);
    q.update(0.5f, 1.0f);
    CHECK_FALSE(q.busy());
}

TEST_CASE("VisualEventQueue speed 2 halves duration") {
    app::VisualEventQueue q;
    q.push({app::VisualEventQueue::Kind::Damage, core::Side::Player, 0, 1, 0.5f, 0, {}});
    q.update(0.2f, 2.0f);
    CHECK(q.busy());
    q.update(0.05f, 2.0f);
    CHECK_FALSE(q.busy());
}

TEST_CASE("BattleLayout fits 10 cards inside screen width") {
    app::BattleLayout layout;
    std::vector<float> xs;
    for (std::size_t i = 0; i < 10; ++i) {
        const app::Rect r = layout.handCard(i, 10);
        CHECK(r.x >= 0.0f);
        CHECK(r.x + r.width <= app::kScreenWidth);
        for (float x : xs) CHECK(x != r.x);
        xs.push_back(r.x);
    }
    CHECK(layout.handCard(0, 10).y > layout.playLineY());
}

TEST_CASE("BattleLayout fans the hand as a symmetric arc that stays on screen") {
    app::BattleLayout layout;
    for (std::size_t n = 1; n <= 10; ++n) {
        CAPTURE(n);
        for (std::size_t i = 0; i < n; ++i) {
            const app::Rect card = layout.handCard(i, n);
            const app::Rect mirror = layout.handCard(n - 1 - i, n);
            CHECK(card.y + card.height <= app::kScreenHeight);
            CHECK(card.y > layout.playLineY());
            // Mirror image around the screen centre: same height, opposite tilt.
            CHECK(card.center().x + mirror.center().x == doctest::Approx(app::kScreenWidth));
            CHECK(card.y == doctest::Approx(mirror.y));
            CHECK(layout.handCardAngle(i, n) == doctest::Approx(-layout.handCardAngle(n - 1 - i, n)));
            if (i > 0) {
                CHECK(layout.handCardAngle(i, n) > layout.handCardAngle(i - 1, n));  // leaning left -> right
            }
        }
        CHECK(layout.handCard(0, n).y >= layout.handCard(n / 2, n).y);  // outer cards sit lower than the middle
    }
    CHECK(layout.handCardAngle(0, 1) == doctest::Approx(0.0f));
}

TEST_CASE("BattleLayout keeps the hand clear of the other clickable HUD parts") {
    app::BattleLayout layout;
    const auto overlaps = [](const app::Rect& a, const app::Rect& b) {
        return a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height && b.y < a.y + a.height;
    };
    const app::Vec2 orb = layout.energyOrb();
    for (std::size_t i = 0; i < 10; ++i) {
        const app::Rect card = layout.handCard(i, 10);
        CAPTURE(i);
        CHECK_FALSE(overlaps(card, layout.endTurnButton()));
        CHECK_FALSE(overlaps(card, layout.drawPile()));
        CHECK_FALSE(overlaps(card, layout.discardPile()));
        CHECK_FALSE(overlaps(card, layout.exhaustPile()));
        CHECK_FALSE(card.contains(orb));
    }
    // A card dropped on an enemy or on the hero must land above the play line.
    CHECK(layout.enemy(0, 1).y + layout.enemy(0, 1).height < layout.playLineY());
    CHECK(layout.player().y + layout.player().height < layout.playLineY());
    // HP bar, name and status badges of every figure stay visible and hoverable next to the End Turn button.
    CHECK_FALSE(overlaps(layout.endTurnButton(), layout.combatantFooter(layout.player())));
    for (std::size_t count = 1; count <= 3; ++count) {
        for (std::size_t i = 0; i < count; ++i) {
            CAPTURE(count);
            CAPTURE(i);
            CHECK_FALSE(overlaps(layout.endTurnButton(), layout.enemy(i, count)));
            CHECK_FALSE(overlaps(layout.endTurnButton(), layout.combatantFooter(layout.enemy(i, count))));
            CHECK(layout.enemy(i, count).x + layout.enemy(i, count).width <= app::kScreenWidth);
        }
    }
}

TEST_CASE("BattleHUDView queues animations for engine events and detaches") {
    InputBattle b;
    {
        app::BattleHUDView hudView(b.engine());
        b.drag(b.card(0), b.enemy());
        REQUIRE(hudView.busy());
        bool enemyHit = false;
        app::VisualEventQueue copy = hudView.queue();
        while (const auto* event = copy.current()) {
            enemyHit = enemyHit || (event->kind == app::VisualEventQueue::Kind::Damage && event->side == core::Side::Enemy);
            copy.update(10.0f, 1.0f);
        }
        CHECK(enemyHit);
    }
    b.drag(b.card(0), b.enemy());  // the HUD view is gone: no dangling observer
    CHECK(b.engine().player().currentEnergy() == 1);
}

TEST_CASE("BattleHUDView shows a reshuffle when the next turn draws from the discard pile (UC03 extend)") {
    RunSetup setup = allStrikes();
    setup.deck.erase(setup.deck.begin() + 5, setup.deck.end());  // the whole deck is the first hand: turn 2 must reshuffle the discard pile
    InputBattle b(setup);
    app::BattleHUDView hud(b.engine());
    REQUIRE(b.engine().execute(core::EndTurnCommand{}) == core::CommandResult::Ok);
    REQUIRE(b.engine().deck().size(core::Pile::Hand) == 5);
    CHECK(hud.queue().contains(app::VisualEventQueue::Kind::DeckReshuffled, core::Side::Player));
}

TEST_CASE("BattleController victory waits for animations, then records it and opens Result") {
    AppFixture f;
    RunSetup setup = allStrikes();
    f.startAt(setup);
    app::BattleController battle(f.app, f.run, f.nav);
    battle.start();
    for (int turn = 0; turn < 50 && !battle.engine().outcome(); ++turn) {
        battle.update(100.0f);  // drain animations
        while (!battle.engine().outcome() && battle.engine().canPlay(0)) {
            const Vec2 from = battle.layout().handCard(0, battle.engine().deck().size(core::Pile::Hand)).center();
            InputSnapshot press;
            press.mouse = from;
            press.leftPressed = true;
            battle.handleInput(press);
            InputSnapshot release;
            release.mouse = battle.layout().enemy(0, battle.engine().enemyCount()).center();
            release.leftReleased = true;
            battle.handleInput(release);
            battle.update(100.0f);
        }
        if (!battle.engine().outcome()) {
            InputSnapshot end;
            end.endTurnKey = true;
            battle.handleInput(end);
        }
    }
    REQUIRE(battle.engine().outcome() == std::optional<core::BattleOutcome>(core::BattleOutcome::Victory));
    InputSnapshot esc;
    esc.escPressed = true;
    battle.handleInput(esc);  // battle decided: no Pause (Result would replace the Pause, not the battle)
    battle.update(100.0f);
    CHECK(f.run.session().victoryRecorded());
    CHECK(f.nav.calls == std::vector<RecordingNavigator::Call>{{"replace", app::SceneId::Result}});
    battle.update(100.0f);
    CHECK(f.nav.calls.size() == 1);  // finished once
}

TEST_CASE("BattleController ESC opens Pause unless a drag is cancelled") {
    AppFixture f;
    f.startAt(allStrikes());
    app::BattleController battle(f.app, f.run, f.nav);
    battle.start();
    battle.update(100.0f);
    InputSnapshot press;
    press.mouse = battle.layout().handCard(0, 5).center();
    press.leftPressed = true;
    battle.handleInput(press);
    InputSnapshot esc;
    esc.escPressed = true;
    battle.handleInput(esc);
    CHECK(f.nav.calls.empty());
    CHECK(battle.input().mode() == Mode::Idle);
    battle.handleInput(esc);
    CHECK(f.nav.calls == std::vector<RecordingNavigator::Call>{{"push", app::SceneId::Pause}});
}

TEST_CASE("VisualEventQueue reports HP changes still queued behind the current animation") {
    using Kind = app::VisualEventQueue::Kind;
    app::VisualEventQueue q;
    q.push({Kind::Damage, core::Side::Enemy, 0, 6, 0.5f, 0, {}});
    q.push({Kind::Damage, core::Side::Enemy, 0, 4, 0.5f, 0, {}});
    q.push({Kind::Heal, core::Side::Player, 0, 3, 0.5f, 0, {}});
    q.push({Kind::Damage, core::Side::Enemy, 1, 2, 0.5f, 0, {}});
    q.push({Kind::EnemyDefeated, core::Side::Enemy, 0, 0, 0.5f, 0, {}});
    CHECK(q.pendingHpLoss(core::Side::Enemy, 0) == 4);  // the current 6 is already shown
    CHECK(q.pendingHpLoss(core::Side::Enemy, 1) == 2);
    CHECK(q.pendingHpLoss(core::Side::Player, 0) == -3);
    CHECK(q.hasPending(Kind::EnemyDefeated, core::Side::Enemy, 0));
    CHECK_FALSE(q.hasPending(Kind::EnemyDefeated, core::Side::Enemy, 1));
    q.update(0.5f, 1.0f);
    CHECK(q.pendingHpLoss(core::Side::Enemy, 0) == 0);
}

TEST_CASE("BattleHUDView remembers that the boss entered phase 2") {
    RunSetup setup = allStrikes();
    setup.stage = 10;
    InputBattle b(setup);
    app::BattleHUDView hud(b.engine());
    CHECK(hud.enemyPhase(0) == 1);
    InputSnapshot endTurn;
    endTurn.endTurnKey = true;
    for (int turn = 0; turn < 30 && hud.enemyPhase(0) == 1 && !b.engine().outcome(); ++turn) {
        while (b.engine().canPlay(0)) b.drag(b.card(0), b.enemy());
        b.input.handle(endTurn, false);
    }
    CHECK(hud.enemyPhase(0) == 2);
    CHECK(b.engine().enemy(0).currentHp() <= 75);
}

TEST_CASE("BattleHUDView shows Block and statuses only once their animation is reached") {
    using Kind = app::VisualEventQueue::Kind;
    RunSetup setup = allStrikes();
    setup.deck.assign(10, core::DeckEntry("bash", false));
    InputBattle b(setup);
    app::BattleHUDView hud(b.engine());
    b.drag(b.card(0), b.enemy());
    REQUIRE(b.engine().enemy(0).findStatus(core::StatusType::Vulnerable) != nullptr);
    REQUIRE(hud.queue().hasPending(Kind::Status, core::Side::Enemy, 0));
    CHECK(hud.shownStatuses(core::Side::Enemy, 0).empty());  // Bash's hit has not been shown yet
    hud.update(100.0f, 1.0f);
    const std::vector<app::VisualEventQueue::StatusChip> shown = hud.shownStatuses(core::Side::Enemy, 0);
    REQUIRE(shown.size() == 1);
    CHECK(shown[0].type == core::StatusType::Vulnerable);
    CHECK(shown[0].stacks == 2);
}

TEST_CASE("BattleHUDView Block chip follows the queue, including the loss at the next turn") {
    using Kind = app::VisualEventQueue::Kind;
    RunSetup setup = allStrikes();
    setup.deck.assign(10, core::DeckEntry("defend", false));
    InputBattle b(setup);
    app::BattleHUDView hud(b.engine());
    b.drag(b.card(0), Vec2{640.0f, 120.0f});
    REQUIRE(b.engine().player().block() == 5);
    if (hud.queue().hasPending(Kind::Block, core::Side::Player, 0)) {
        CHECK(hud.shownBlock(core::Side::Player, 0) == 0);
    }
    hud.update(100.0f, 1.0f);
    CHECK(hud.shownBlock(core::Side::Player, 0) == 5);
    InputSnapshot endTurn;
    endTurn.endTurnKey = true;
    b.input.handle(endTurn, false);  // enemy attacks, then the player's Block resets at the new turn
    REQUIRE(b.engine().player().block() == 0);
    CHECK(hud.shownBlock(core::Side::Player, 0) == 5);  // nothing of the enemy turn has played yet
    hud.update(100.0f, 1.0f);
    CHECK(hud.shownBlock(core::Side::Player, 0) == 0);
}

TEST_CASE("BattleController reports clicks ignored while the enemy turn animates, once") {
    AppFixture f;
    f.startAt(allStrikes());
    app::BattleController battle(f.app, f.run, f.nav);
    battle.start();
    battle.update(100.0f);
    InputSnapshot click;
    click.mouse = Vec2{640.0f, 120.0f};
    click.leftPressed = true;
    battle.handleInput(click);
    CHECK_FALSE(battle.takeIgnoredDuringEnemyTurn());  // player's turn, idle: a click on nothing is not ignored
    InputSnapshot endTurn;
    endTurn.endTurnKey = true;
    battle.handleInput(endTurn);
    REQUIRE(battle.inputLocked());
    battle.handleInput(click);
    CHECK(battle.takeIgnoredDuringEnemyTurn());
    CHECK_FALSE(battle.takeIgnoredDuringEnemyTurn());
    battle.update(100.0f);
    battle.handleInput(click);
    CHECK_FALSE(battle.takeIgnoredDuringEnemyTurn());
}

TEST_CASE("BattleController describes the potion in each slot") {
    AppFixture f;
    f.startAt(allStrikes());
    app::BattleController battle(f.app, f.run, f.nav);
    battle.start();
    REQUIRE(battle.potionDefinition(0) != nullptr);
    CHECK(battle.potionDefinition(0)->id() == "fire_potion");
    CHECK_FALSE(battle.potionDefinition(0)->description().empty());
    CHECK(battle.potionDefinition(1) == nullptr);
}
