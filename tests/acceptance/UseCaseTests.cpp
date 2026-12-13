// Spec §6.2 use cases UC01-UC08 (every main-flow step and every exception flow), §6.3 include/extend relations
// and the F1.x functions that have no use case of their own. Case names start with the spec id; "-E<n>" marks
// an exception flow.

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "acceptance/AcceptanceSupport.h"
#include "doctest/doctest.h"
#include "game/app/BattleController.h"
#include "game/app/BattleInputController.h"
#include "game/app/BattleLayout.h"
#include "game/app/EventController.h"
#include "game/app/ISceneFactory.h"
#include "game/app/MainMenuController.h"
#include "game/app/MapController.h"
#include "game/app/PauseController.h"
#include "game/app/RestSiteController.h"
#include "game/app/RewardController.h"
#include "game/app/Scene.h"
#include "game/app/SceneManager.h"
#include "game/app/SettingsController.h"
#include "game/app/ShopController.h"
#include "game/app/UiText.h"
#include "game/infra/data/DataLoadError.h"

using namespace game;
using namespace game::accept;
using app::InputSnapshot;
using app::SceneId;
using core::BattlePhase;
using core::CommandResult;
using core::Pile;
using core::StatusType;
using Call = RecordingNavigator::Call;

namespace {

const std::string kHero = "Hiệp Sĩ Thép";

// Navigator that reads save.json at the moment a controller returns to the map: proves the auto-save comes
// before the navigation (§6.3 «include» Auto-Save).
class SaveProbingNavigator final : public app::SceneNavigator {
public:
    explicit SaveProbingNavigator(const infra::SaveManager& saves) noexcept : saves_(saves) {}
    void push(SceneId) override {}
    void pop() override {}
    void replace(SceneId id) override {
        if (id != SceneId::Map) return;
        ++mapReturns;
        const auto snapshot = saves_.readSnapshot();
        savedStageAtMap = snapshot ? snapshot->currentStage() : 0;
    }
    void resetTo(SceneId) override {}
    void quit() override {}

    int mapReturns = 0;
    int savedStageAtMap = -1;

private:
    const infra::SaveManager& saves_;
};

InputSnapshot pressAt(app::Vec2 at) {
    InputSnapshot input;
    input.mouse = at;
    input.leftPressed = input.leftDown = true;
    return input;
}

InputSnapshot releaseAt(app::Vec2 at) {
    InputSnapshot input;
    input.mouse = at;
    input.leftReleased = true;
    return input;
}

// Runs `probe` once per engine event raised while the enemies are acting.
template <class Probe>
int probeDuringEnemyTurn(StageBattle& b, Probe probe) {
    int probes = 0;
    bool busy = false;
    b.observer.hook = [&](const std::string&) {
        if (busy || b.engine().phase() != BattlePhase::EnemyTurn) return;
        busy = true;
        probe();
        ++probes;
        busy = false;
    };
    REQUIRE(b.endTurn() == CommandResult::Ok);
    b.observer.hook = nullptr;
    return probes;
}

}  // namespace

// ================================================================ UC01 ========================================

TEST_CASE("UC01-1 không có save.json: nút Tiếp tục bị tắt và có thông báo hướng dẫn Chơi mới") {
    AppFixture f;
    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.refresh();
    CHECK_FALSE(menu.canContinue());
    CHECK(menu.notice() == app::text::kNoValidSave);
    CHECK(menu.notice().find("Chơi mới") != std::string::npos);
    menu.continueRun();  // pressing the disabled button anyway must not start anything
    CHECK_FALSE(f.run.has());
    CHECK(f.nav.calls.empty());
}

TEST_CASE("UC01-1 có save.json hợp lệ: nút Tiếp tục được bật và không có thông báo") {
    AppFixture f;
    f.startAt(setupAt(4));
    f.run.end();
    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.refresh();
    CHECK(menu.canContinue());
    CHECK(menu.notice().empty());
}

TEST_CASE("UC01-2a Chơi mới: RunSession tại Tầng 1 - MaxHP 80 - Gold 99 - 10 lá - sinh 10 StageNode") {
    AppFixture f;
    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.refresh();
    menu.newRun();
    REQUIRE(f.run.has());
    const core::RunSession& session = f.run.session();
    CHECK(session.currentStage() == 1);
    CHECK(session.maxHp() == 80);
    CHECK(session.currentHp() == 80);
    CHECK(session.gold() == 99);
    CHECK(session.player().deckSize() == 10);
    CHECK(countCard(session.player(), "strike") == 5);
    CHECK(countCard(session.player(), "defend") == 4);
    CHECK(countCard(session.player(), "bash") == 1);
    REQUIRE(session.stageCount() == 10);
    for (int stage = 1; stage <= 10; ++stage) {
        CHECK(session.node(stage).stageIndex() == stage);
        CHECK_FALSE(session.node(stage).isCompleted());
    }
    CHECK(session.status() == core::RunStatus::InProgress);
    CHECK(session.seed() == 777);  // the seed the application supplied
    // UC01 step 3 + F1.3.1: the map opens and the fresh run can already be continued.
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});
    CHECK(f.saves.probe().status == infra::SaveStatus::Valid);
    CHECK(f.saves.readSnapshot()->currentStage() == 1);
}

TEST_CASE("UC01-2a Chơi mới khi đang có save cũ: ghi đè bằng hành trình mới") {
    AppFixture f;
    RunSetup old = setupAt(8);
    old.gold = 5;
    f.startAt(old);
    f.run.end();
    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.newRun();
    CHECK(f.run.session().currentStage() == 1);
    CHECK(f.saves.readSnapshot()->currentStage() == 1);
    CHECK(f.saves.readSnapshot()->gold() == 99);
}

TEST_CASE("UC01-2b Tiếp tục: SaveManager.Load khôi phục nguyên trạng máu - vàng - bộ bài - tầng - Relic - Potion") {
    AppFixture f;
    RunSetup setup = setupAt(6);
    setup.hp = 33;
    setup.gold = 212;
    setup.seed = 987654321;
    setup.deck = {core::DeckEntry("strike", true), core::DeckEntry("bash", false), core::DeckEntry("reaper", false),
                  core::DeckEntry("defend", true), core::DeckEntry("inflame", true)};
    setup.relics = {"demon_blood", "bronze_shield"};
    setup.potions = {"fire_potion", "strength_potion"};
    setup.stats = core::RunStats(4, 0, false);
    f.startAt(setup);
    const std::string before = describeRun(f.run.session());
    f.run.end();  // the application was closed

    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.refresh();
    REQUIRE(menu.canContinue());
    menu.continueRun();
    REQUIRE(f.run.has());
    CHECK(describeRun(f.run.session()) == before);
    const core::RunSession& session = f.run.session();
    CHECK(session.currentStage() == 6);
    CHECK(session.currentHp() == 33);
    CHECK(session.gold() == 212);
    CHECK(session.player().cardAt(0).isUpgraded());
    CHECK_FALSE(session.player().cardAt(1).isUpgraded());
    for (int stage = 1; stage <= 10; ++stage) CHECK(session.node(stage).isCompleted() == (stage < 6));
    CHECK(session.canEnter(6) == core::EnterResult::Ok);
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});  // UC01 step 3
}

TEST_CASE("UC01-E1 save.json lỗi cấu trúc hoặc dữ liệu vô lý: Tiếp tục bị tắt - có thông báo - không crash") {
    const std::string valid = readFile(fixtureDir() / "saves" / "valid_stage4.json");
    REQUIRE_FALSE(valid.empty());
    const auto replaced = [&valid](const std::string& from, const std::string& to) {
        std::string text = valid;
        const std::size_t at = text.find(from);
        REQUIRE(at != std::string::npos);
        return text.replace(at, from.size(), to);
    };
    const std::vector<std::pair<std::string, std::string>> broken{
        {"tệp rỗng", ""},
        {"không phải JSON", "save me"},
        {"JSON bị cắt cụt", valid.substr(0, valid.size() / 2)},
        {"gốc là mảng", "[1, 2, 3]"},
        {"gốc là null", "null"},
        {"tầng 0", replaced("\"currentStage\": 4", "\"currentStage\": 0")},
        {"tầng 11", replaced("\"currentStage\": 4", "\"currentStage\": 11")},
        {"tầng là chuỗi", replaced("\"currentStage\": 4", "\"currentStage\": \"4\"")},
        {"tầng là số thực", replaced("\"currentStage\": 4", "\"currentStage\": 4.5")},
        {"HP 0", replaced("\"currentHp\": 57", "\"currentHp\": 0")},
        {"HP âm", replaced("\"currentHp\": 57", "\"currentHp\": -5")},
        {"HP vượt MaxHP", replaced("\"currentHp\": 57", "\"currentHp\": 81")},
        {"Vàng âm", replaced("\"gold\": 164", "\"gold\": -1")},
        {"lá bài lạ", replaced("\"twin_strike\"", "\"no_such_card\"")},
        {"Relic lạ", replaced("\"demon_blood\"", "\"no_such_relic\"")},
        {"Relic trùng", replaced("\"demon_blood\"", "\"demon_blood\", \"demon_blood\"")},
        {"Potion lạ", replaced("\"health_potion\"", "\"no_such_potion\"")},
        {"bộ bài rỗng", replaced("\"masterDeck\": [", "\"masterDeck\": [], \"x\": [")},
        {"thiếu seed", replaced("\"seed\"", "\"sead\"")},
        {"seed âm", replaced("\"seed\": 2718281828", "\"seed\": -1")},
        {"seed vượt 32 bit", replaced("\"seed\": 2718281828", "\"seed\": 4294967296")},
        {"Vàng tràn số", replaced("\"gold\": 164", "\"gold\": 99999999999999999999")},
        {"sai phiên bản", replaced("\"version\": 1", "\"version\": 2")},
        {"Elite nhiều hơn tổng số quái", replaced("\"elitesKilled\": 0", "\"elitesKilled\": 3")},
        {"số quái âm", replaced("\"enemiesKilled\": 2", "\"enemiesKilled\": -2")},
        {"cờ nâng cấp không phải bool", replaced("\"upgraded\": true", "\"upgraded\": 1")},
        {"4 bình thuốc cho 3 ô", replaced("\"health_potion\"",
                                          "\"health_potion\", \"fire_potion\", \"fire_potion\", \"fire_potion\"")},
    };
    for (const auto& [what, content] : broken) {
        CAPTURE(what);
        AppFixture f;
        writeFile(f.saves.file(), content);
        app::MainMenuController menu(f.app, f.run, f.nav);
        menu.refresh();
        CHECK_FALSE(menu.canContinue());
        CHECK(menu.notice() == app::text::kNoValidSave);
        CHECK(f.saves.probe().status != infra::SaveStatus::Valid);
        CHECK_FALSE(f.saves.probe().reason.empty());
        menu.continueRun();
        CHECK_FALSE(f.run.has());
        CHECK(f.nav.calls.empty());
        menu.newRun();  // the documented way out still works
        CHECK(f.run.session().currentStage() == 1);
    }

    // The untouched fixture loads, so every row above fails for its stated reason only.
    AppFixture f;
    writeFile(f.saves.file(), valid);
    CHECK(f.saves.probe().status == infra::SaveStatus::Valid);
    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.refresh();
    CHECK(menu.canContinue());
    menu.continueRun();
    REQUIRE(f.run.has());
    CHECK(f.run.session().currentStage() == 4);
    CHECK(f.run.session().currentHp() == 57);
    CHECK(f.run.session().gold() == 164);
}

// ================================================================ UC02 ========================================

TEST_CASE("UC02-1 bản đồ 10 tầng: nút đã qua - nút hiện tại mở khóa - nút phía sau còn khóa") {
    for (int current = 1; current <= 10; ++current) {
        CAPTURE(current);
        AppFixture f;
        f.startAt(setupAt(current));
        app::MapController map(f.run, f.nav);
        const auto nodes = map.nodes();
        REQUIRE(nodes.size() == 10);
        for (int stage = 1; stage <= 10; ++stage) {
            const app::MapController::NodeView& node = nodes[static_cast<std::size_t>(stage - 1)];
            CHECK(node.stageIndex == stage);
            const core::NodeState expected = stage < current    ? core::NodeState::Completed
                                             : stage == current ? core::NodeState::Available
                                                                : core::NodeState::Locked;
            CHECK(node.state == expected);
            CHECK_FALSE(node.title.empty());
            CHECK(node.typeLabel == app::text::of(node.type));
            CHECK_FALSE(node.typeLabel.empty());
        }
    }
}

TEST_CASE("UC02-2..4 chọn nút hiện tại: đọc NodeType và mở đúng Battle / RestSite / Shop / Event cho cả 10 tầng") {
    const std::vector<SceneId> expected{SceneId::Battle,   SceneId::Battle, SceneId::Event, SceneId::Battle,
                                        SceneId::RestSite, SceneId::Battle, SceneId::Shop,  SceneId::Battle,
                                        SceneId::RestSite, SceneId::Battle};
    for (int stage = 1; stage <= 10; ++stage) {
        CAPTURE(stage);
        AppFixture f;
        f.startAt(setupAt(stage));
        app::MapController map(f.run, f.nav);
        CHECK(map.select(stage) == core::EnterResult::Ok);
        CHECK(f.nav.calls == std::vector<Call>{{"replace", expected[static_cast<std::size_t>(stage - 1)]}});
        CHECK(f.run.session().currentStage() == stage);  // entering is not completing
    }
}

TEST_CASE("UC02-E1 bấm nút chưa mở khóa hoặc đã hoàn thành: từ chối và giữ nguyên màn hình") {
    AppFixture f;
    f.startAt(setupAt(5));
    app::MapController map(f.run, f.nav);
    const std::string before = describeRun(f.run.session());
    for (int stage = 1; stage <= 4; ++stage) CHECK(map.select(stage) == core::EnterResult::AlreadyCompleted);
    for (int stage = 6; stage <= 10; ++stage) CHECK(map.select(stage) == core::EnterResult::Locked);
    for (const int stage : {0, -1, 11, 1000, -2147483647}) CHECK(map.select(stage) == core::EnterResult::Locked);
    CHECK(f.nav.calls.empty());
    CHECK(describeRun(f.run.session()) == before);
    CHECK_FALSE(app::text::of(core::EnterResult::Locked).empty());
    CHECK_FALSE(app::text::of(core::EnterResult::AlreadyCompleted).empty());
}

TEST_CASE("UC02-E1 hành trình đã kết thúc: không vào được nút nào nữa") {
    AppFixture f;
    f.startAt(setupAt(2));
    f.run.session().recordDefeat(0);
    app::MapController map(f.run, f.nav);
    for (int stage = 1; stage <= 10; ++stage) CHECK(map.select(stage) == core::EnterResult::RunOver);
    CHECK(f.nav.calls.empty());
}

// ================================================================ UC03 ========================================

TEST_CASE("UC03-1..2 kéo-thả lá bài từ Hand vào mục tiêu hợp lệ gửi PlayCardCommand tới CombatEngine") {
    StageBattle b(setupAt(1, deckOf("strike", 10)));
    app::BattleLayout layout;
    app::BattleInputController input(b.engine(), layout);
    input.handle(pressAt(layout.handCard(2, 5).center()), false);
    CHECK(input.mode() == app::BattleInputController::Mode::DraggingCard);
    CHECK(b.hand() == 5);  // nothing happens until the drop
    input.handle(releaseAt(layout.enemy(0, 1).center()), false);
    CHECK(input.mode() == app::BattleInputController::Mode::Idle);
    CHECK(b.observer.count("CardPlayed:strike") == 1);
    CHECK(b.enemy().currentHp() == 24);
    CHECK_FALSE(input.lastRejection());

    // Dropped anywhere else, the card goes back to the hand and no command is sent.
    input.handle(pressAt(layout.handCard(0, 4).center()), false);
    input.handle(releaseAt(layout.player().center()), false);
    CHECK(b.hand() == 4);
    CHECK(b.observer.count("CardPlayed:strike") == 1);
    CHECK(b.player().currentEnergy() == 2);
}

TEST_CASE("UC03-3..5 đủ năng lượng: trừ Energy - gỡ bài khỏi Hand - chạy hiệu ứng - bài vào DiscardPile") {
    StageBattle b(setupAt(1, deckOf("strike", 10)));
    REQUIRE(b.engine().canPlay(0));
    b.observer.clear();
    CHECK(b.play(0, 0) == CommandResult::Ok);
    CHECK(b.player().currentEnergy() == 2);
    CHECK(b.hand() == 4);
    CHECK(b.pile(Pile::Discard) == 1);
    CHECK(b.pile(Pile::Exhaust) == 0);
    CHECK(b.pile(Pile::Draw) == 5);
    CHECK(b.enemy().currentHp() == 24);
    // Order of the main flow: pay, leave the hand, resolve, report.
    const long energy = b.observer.indexOf("Energy:2/3");
    const long hit = b.observer.indexOf("Hp:" + b.enemy().name() + ":30->24");
    const long played = b.observer.indexOf("CardPlayed:strike");
    REQUIRE(energy >= 0);
    REQUIRE(hit >= 0);
    CHECK(energy < hit);
    CHECK(hit < played);
    CHECK(deckSignature(b.player()) == deckSignature(b.session().player()));
    CHECK(b.session().player().deckSize() == 10);  // the master deck is untouched by playing
}

TEST_CASE("UC03-4 hiệu ứng chạy tuần tự theo danh sách: Bash gây 8 rồi mới gắn Vulnerable - Iron Wave Giáp rồi đánh") {
    StageBattle b(setupAt(6, {core::DeckEntry("bash", false), core::DeckEntry("iron_wave", false),
                              core::DeckEntry("strike", false)}));
    REQUIRE(b.hand() == 3);
    REQUIRE(b.play(*b.handIndexOf("bash"), 0) == CommandResult::Ok);
    CHECK(b.enemy().currentHp() == 75 - 8);  // not 12: Vulnerable lands after the damage
    CHECK(stacksOf(b.enemy(), StatusType::Vulnerable) == 2);
    REQUIRE(b.play(*b.handIndexOf("iron_wave"), 0) == CommandResult::Ok);
    CHECK(b.player().block() == 5);
    CHECK(b.enemy().currentHp() == 75 - 8 - 7);  // 5 x 1.5 = 7.5, floored once
    CHECK(b.player().currentEnergy() == 0);
    CHECK(b.pile(Pile::Discard) == 2);
}

TEST_CASE("UC03-5 lá bài có Exhaust (và mọi lá Power) vào ExhaustPile thay vì DiscardPile") {
    StageBattle b(setupAt(1, {core::DeckEntry("seeing_red", false), core::DeckEntry("inflame", false),
                              core::DeckEntry("strike", false)}));
    REQUIRE(b.play(*b.handIndexOf("seeing_red")) == CommandResult::Ok);
    CHECK(b.player().currentEnergy() == 3 - 1 + 2);
    CHECK(b.pile(Pile::Exhaust) == 1);
    CHECK(b.pile(Pile::Discard) == 0);
    REQUIRE(b.play(*b.handIndexOf("inflame")) == CommandResult::Ok);
    CHECK(b.player().strength() == 2);
    CHECK(b.pile(Pile::Exhaust) == 2);
    REQUIRE(b.play(*b.handIndexOf("strike"), 0) == CommandResult::Ok);
    CHECK(b.enemy().currentHp() == 30 - 8);
    CHECK(b.pile(Pile::Discard) == 1);
    // Exhausted cards do not come back this battle.
    REQUIRE(b.endTurn() == CommandResult::Ok);
    CHECK(b.hand() == 1);
    CHECK(b.pile(Pile::Exhaust) == 2);
    CHECK(b.session().player().deckSize() == 3);  // but they stay in the master deck
}

TEST_CASE("UC03-6 / S6.3-include: hạ quái cuối bằng thẻ bài thì kiểm tra kết thúc trận chuyển ngay sang Victory") {
    StageBattle b(setupAt(1, jabDeck()));
    CHECK(b.playCards(4) == 4);
    CHECK(b.engine().phase() == BattlePhase::PlayerTurn);
    CHECK(b.play(0, 0) == CommandResult::Ok);
    CHECK(b.enemy().currentHp() == 0);
    CHECK(b.engine().phase() == BattlePhase::Victory);  // no End Turn needed
    CHECK(b.engine().outcome() == std::optional<core::BattleOutcome>(core::BattleOutcome::Victory));
    CHECK(b.engine().enemiesDefeated() == 1);
    CHECK(b.observer.count("Defeated:" + b.enemy().name()) == 1);
    CHECK(b.observer.count("BattleEnded:Victory") == 1);
    CHECK(b.observer.events().back() == "BattleEnded:Victory");
    CHECK(b.observer.indexOf("CardPlayed:quick_jab") < b.observer.indexOf("BattleEnded:Victory"));
    CHECK(b.player().currentHp() == 80);  // the Slime never got a turn
    CHECK(b.observer.count("TurnStarted:Enemy:1") == 0);
}

TEST_CASE("UC03-E1 thiếu năng lượng (CurrentEnergy < Cost): từ chối lệnh và trả bài về tay") {
    StageBattle b(setupAt(1, deckOf("bash", 10)));  // every card costs 2
    REQUIRE(b.play(0, 0) == CommandResult::Ok);
    REQUIRE(b.player().currentEnergy() == 1);
    const int enemyHp = b.enemy().currentHp();
    CHECK_FALSE(b.engine().canPlay(0));
    CHECK(b.play(0, 0) == CommandResult::NotEnoughEnergy);
    CHECK(b.hand() == 4);
    CHECK(b.pile(Pile::Discard) == 1);
    CHECK(b.player().currentEnergy() == 1);
    CHECK(b.enemy().currentHp() == enemyHp);
    CHECK(b.observer.has("Rejected:" + std::to_string(static_cast<int>(CommandResult::NotEnoughEnergy))));
    CHECK(app::text::of(CommandResult::NotEnoughEnergy) == "Không đủ năng lượng");

    // Same refusal through the drag-and-drop path: the UI learns why and the hand keeps the card.
    app::BattleLayout layout;
    app::BattleInputController input(b.engine(), layout);
    input.handle(pressAt(layout.handCard(0, 4).center()), false);
    input.handle(releaseAt(layout.enemy(0, 1).center()), false);
    CHECK(input.lastRejection() == std::optional<CommandResult>(CommandResult::NotEnoughEnergy));
    CHECK(b.hand() == 4);
    CHECK(b.enemy().currentHp() == enemyHp);
}

TEST_CASE("UC03-E1 đang lượt quái (EnemyTurnState): mọi PlayCardCommand bị từ chối") {
    StageBattle b(setupAt(1, deckOf("strike", 10)));
    const int probes = probeDuringEnemyTurn(b, [&] {
        const int enemyHp = b.enemy().currentHp();
        CHECK_FALSE(b.engine().canPlay(0));
        CHECK(b.play(0, 0) == CommandResult::NotPlayerTurn);
        CHECK(b.enemy().currentHp() == enemyHp);
    });
    CHECK(probes > 0);
    CHECK(b.engine().phase() == BattlePhase::PlayerTurn);
    CHECK(b.enemy().currentHp() == 30);
    CHECK(b.hand() == 5);
    CHECK(app::text::of(CommandResult::NotPlayerTurn) == "Chưa tới lượt của bạn");

    // The battle screen also drops input while it is locked.
    app::BattleLayout layout;
    app::BattleInputController input(b.engine(), layout);
    input.handle(pressAt(layout.handCard(0, 5).center()), true);
    input.handle(releaseAt(layout.enemy(0, 1).center()), true);
    CHECK(b.hand() == 5);
    CHECK(b.enemy().currentHp() == 30);
}

TEST_CASE("UC03-E2 / S6.3-extend: rút thêm bài khi DrawPile cạn thì xào DiscardPile thành DrawPile mới rồi rút tiếp") {
    StageBattle b(setupAt(1, deckOf("battle_trance", 5)));  // cost 0, draw 3; the whole deck is in hand
    REQUIRE(b.hand() == 5);
    REQUIRE(b.pile(Pile::Draw) == 0);

    REQUIRE(b.play(0) == CommandResult::Ok);  // both piles empty: nothing to draw, nothing to shuffle
    CHECK(b.hand() == 4);
    CHECK(b.pile(Pile::Discard) == 1);
    CHECK(b.observer.count("Reshuffle") == 0);

    REQUIRE(b.play(0) == CommandResult::Ok);  // draw pile empty, one card in the discard pile
    CHECK(b.observer.count("Reshuffle") == 1);
    CHECK(b.hand() == 4);  // 3 left + the reshuffled card; the card being played cannot draw itself
    CHECK(b.pile(Pile::Draw) == 0);
    CHECK(b.pile(Pile::Discard) == 1);
    CHECK(battleViolations(b.engine()).empty());
}

TEST_CASE("UC03-E2 xào lại giữa chừng: rút hết DrawPile trước - phần còn thiếu lấy từ DiscardPile đã xào") {
    RunSetup setup = setupAt(1, deckOf("strike", 5));
    setup.deck.emplace_back("pommel_strike", true);  // draws 2
    setup.seed = 5;
    for (std::uint32_t seed = 1; seed <= 40; ++seed) {
        setup.seed = seed;
        StageBattle b(setup);
        const auto pommel = b.handIndexOf("pommel_strike");
        if (!pommel) continue;  // need the drawing card in the opening hand
        REQUIRE(b.pile(Pile::Draw) == 1);
        REQUIRE(b.play(b.handIndexOf("strike").value(), 0) == CommandResult::Ok);
        REQUIRE(b.play(b.handIndexOf("strike").value(), 0) == CommandResult::Ok);
        REQUIRE(b.pile(Pile::Discard) == 2);
        REQUIRE(b.play(b.handIndexOf("pommel_strike").value(), 0) == CommandResult::Ok);
        CHECK(b.observer.count("Reshuffle") == 1);
        CHECK(b.hand() == 2 + 2);  // 2 strikes left + 2 drawn (1 from the draw pile, 1 after the reshuffle)
        CHECK(b.pile(Pile::Draw) == 1);
        CHECK(b.pile(Pile::Discard) == 1);  // only the pommel strike itself
        CHECK(battleViolations(b.engine()).empty());
        return;
    }
    FAIL("no seed among 1..40 deals Pommel Strike in the opening hand");
}

TEST_CASE("UC03 mục tiêu hoặc vị trí bài không hợp lệ: từ chối và không đổi trạng thái") {
    StageBattle b(setupAt(4, jabDeck()));
    const auto snapshot = [&b] {
        return std::to_string(b.hand()) + "/" + std::to_string(b.player().currentEnergy()) + "/" +
               std::to_string(b.enemy(0).currentHp()) + "/" + std::to_string(b.enemy(1).currentHp()) + "/" +
               std::to_string(b.pile(Pile::Discard));
    };
    const std::string before = snapshot();
    CHECK(b.play(0) == CommandResult::InvalidTarget);  // a targeted card needs a target
    CHECK(b.play(0, 2) == CommandResult::InvalidTarget);
    CHECK(b.play(0, static_cast<std::size_t>(-1)) == CommandResult::InvalidTarget);
    CHECK(b.play(5, 0) == CommandResult::InvalidCard);
    CHECK(b.play(static_cast<std::size_t>(-1), 0) == CommandResult::InvalidCard);
    CHECK(snapshot() == before);
    CHECK(app::text::of(CommandResult::InvalidTarget) == "Mục tiêu không hợp lệ");

    // A dead enemy is not a valid target either.
    CHECK(b.playCards(4) == 4);
    REQUIRE_FALSE(b.enemy(0).isAlive());
    const std::string mid = snapshot();
    CHECK(b.play(0, 0) == CommandResult::InvalidTarget);
    CHECK(snapshot() == mid);
    CHECK(b.play(0, 1) == CommandResult::Ok);

    // Untargeted cards ignore whatever target the UI passes.
    StageBattle guard(setupAt(1, deckOf("defend", 10)));
    CHECK(guard.play(0, 7) == CommandResult::Ok);
    CHECK(guard.player().block() == 5);
}

// ================================================================ UC04 ========================================

TEST_CASE("UC04-1..3 Bình Máu: hồi 20 HP ngay - không tốn Energy - bình biến mất khỏi hành trang") {
    RunSetup setup = setupAt(1);
    setup.hp = 50;
    StageBattle b(setup);
    CHECK(b.engine().canUsePotions());
    CHECK(b.potion(0) == CommandResult::Ok);
    CHECK(b.player().currentHp() == 70);
    CHECK(b.player().currentEnergy() == 3);
    CHECK(b.hand() == 5);
    CHECK(b.player().potionAt(0) == nullptr);
    CHECK(potionIds(b.player()).empty());
    CHECK(b.observer.count("PotionUsed:health_potion") == 1);
    CHECK(b.engine().phase() == BattlePhase::PlayerTurn);  // drinking does not end the turn
}

TEST_CASE("UC04-1 chọn Potion trên thanh hành trang bằng chuột: bình tự thân dùng ngay - bình cần mục tiêu chờ chọn quái") {
    RunSetup setup = setupAt(1);
    setup.hp = 50;
    setup.potions = {"health_potion", "fire_potion"};
    StageBattle b(setup);
    app::BattleLayout layout;
    app::BattleInputController input(b.engine(), layout);
    input.handle(pressAt(layout.potionSlot(0).center()), false);
    CHECK(b.player().currentHp() == 70);
    CHECK(b.player().potionAt(0) == nullptr);

    input.handle(pressAt(layout.potionSlot(1).center()), false);
    CHECK(input.mode() == app::BattleInputController::Mode::TargetingPotion);
    CHECK(b.player().potionAt(1) != nullptr);  // not spent until a target is chosen
    input.handle(pressAt(layout.enemy(0, 1).center()), false);
    CHECK(b.enemy().currentHp() == 10);
    CHECK(b.player().potionAt(1) == nullptr);
    CHECK(input.mode() == app::BattleInputController::Mode::Idle);
}

TEST_CASE("UC04-2 Bình Năng Lượng +2 Energy ngay lập tức và Bình Lửa gây 20 sát thương - đều không tốn Energy") {
    RunSetup setup = setupAt(6);
    setup.potions = {"energy_potion", "fire_potion", "block_potion"};
    StageBattle b(setup);
    CHECK(b.potion(0) == CommandResult::Ok);
    CHECK(b.player().currentEnergy() == 5);
    CHECK(b.potion(1, 0) == CommandResult::Ok);
    CHECK(b.enemy().currentHp() == 75 - 20);
    CHECK(b.player().currentEnergy() == 5);
    CHECK(b.potion(2) == CommandResult::Ok);
    CHECK(b.player().block() == 12);
    CHECK(potionIds(b.player()).empty());
    // The extra energy is for this turn only.
    REQUIRE(b.endTurn() == CommandResult::Ok);
    CHECK(b.player().currentEnergy() == 3);
}

TEST_CASE("UC04-2 bình cần mục tiêu mà không có mục tiêu hợp lệ: từ chối và giữ nguyên bình") {
    RunSetup setup = setupAt(1);
    setup.potions = {"fire_potion", "weak_potion"};
    StageBattle b(setup);
    CHECK(b.potion(0) == CommandResult::InvalidTarget);
    CHECK(b.potion(0, 3) == CommandResult::InvalidTarget);
    CHECK(b.potion(1) == CommandResult::InvalidTarget);
    CHECK(potionIds(b.player()) == std::vector<std::string>{"fire_potion", "weak_potion"});
    CHECK(b.enemy().currentHp() == 30);
    CHECK(b.potion(1, 0) == CommandResult::Ok);
    CHECK(stacksOf(b.enemy(), StatusType::Weak) == 3);
    CHECK(b.engine().previewIntentDamage(0) == 4);  // 6 x 0.75 = 4.5, floored
}

TEST_CASE("UC04-4 / S6.3-include: bình thuốc hạ gục kẻ địch cuối cùng thì trận kết thúc ngay") {
    RunSetup setup = setupAt(1, jabDeck());
    setup.potions = {"fire_potion"};
    StageBattle b(setup);
    CHECK(b.playCards(2) == 2);
    REQUIRE(b.enemy().currentHp() == 18);
    CHECK(b.potion(0, 0) == CommandResult::Ok);
    CHECK(b.enemy().currentHp() == 0);
    CHECK(b.engine().phase() == BattlePhase::Victory);
    CHECK(b.observer.events().back() == "BattleEnded:Victory");
    CHECK(b.observer.indexOf("PotionUsed:fire_potion") < b.observer.indexOf("BattleEnded:Victory"));
    CHECK(b.engine().enemiesDefeated() == 1);
}

TEST_CASE("UC04-E1 ô hành trang trống: thao tác dùng thuốc bị vô hiệu") {
    RunSetup setup = setupAt(1);
    setup.hp = 40;
    StageBattle b(setup);
    CHECK(b.potion(1) == CommandResult::NoPotion);
    CHECK(b.potion(2) == CommandResult::NoPotion);
    CHECK(b.potion(3) == CommandResult::NoPotion);  // beyond the last slot
    CHECK(b.potion(static_cast<std::size_t>(-1)) == CommandResult::NoPotion);
    CHECK(b.player().currentHp() == 40);
    REQUIRE(b.potion(0) == CommandResult::Ok);
    CHECK(b.potion(0) == CommandResult::NoPotion);  // the same slot twice
    CHECK(b.player().currentHp() == 60);
    CHECK(app::text::of(CommandResult::NoPotion) == "Ô này không có bình thuốc");

    app::BattleLayout layout;
    app::BattleInputController input(b.engine(), layout);
    input.handle(pressAt(layout.potionSlot(0).center()), false);  // clicking the empty slot does nothing
    CHECK(b.player().currentHp() == 60);
    CHECK(input.mode() == app::BattleInputController::Mode::Idle);
}

TEST_CASE("UC04-E1 đang lượt quái (EnemyTurnState): không dùng được thuốc và bình không bị mất") {
    RunSetup setup = setupAt(1);
    setup.hp = 40;
    StageBattle b(setup);
    const int probes = probeDuringEnemyTurn(b, [&] {
        CHECK_FALSE(b.engine().canUsePotions());
        CHECK(b.potion(0) == CommandResult::NotPlayerTurn);
        CHECK(b.player().potionAt(0) != nullptr);
    });
    CHECK(probes > 0);
    CHECK(b.player().currentHp() == 40 - 6);
    CHECK(potionIds(b.player()) == std::vector<std::string>{"health_potion"});
}

// ================================================================ UC05 ========================================

TEST_CASE("UC05-1..2 Kết thúc lượt: toàn bộ bài thừa trên Hand vào DiscardPile và StatusEffect của Player giảm 1 lượt") {
    StageBattle b(setupAt(8, deckOf("defend", 10)));
    REQUIRE(b.endTurn() == CommandResult::Ok);  // Lời nguyền độc: Weak 2 + Vulnerable 2
    REQUIRE(stacksOf(b.player(), StatusType::Weak) == 2);
    REQUIRE(b.play(0) == CommandResult::Ok);
    CHECK(b.hand() == 4);

    const int probes = probeDuringEnemyTurn(b, [&] {
        // By the time the enemy acts the hand is gone and the player's statuses have already ticked.
        CHECK(b.hand() == 0);
        CHECK(b.pile(Pile::Discard) == 10);
        CHECK(stacksOf(b.player(), StatusType::Weak) == 1);
        CHECK(stacksOf(b.player(), StatusType::Vulnerable) == 1);
    });
    CHECK(probes > 0);
}

TEST_CASE("UC05-2 trạng thái của quái giảm vào cuối lượt của chính quái (không phải cuối lượt người chơi)") {
    StageBattle b(setupAt(6, deckOf("bash", 10)));
    REQUIRE(b.play(0, 0) == CommandResult::Ok);
    CHECK(stacksOf(b.enemy(), StatusType::Vulnerable) == 2);
    REQUIRE(b.endTurn() == CommandResult::Ok);
    CHECK(stacksOf(b.enemy(), StatusType::Vulnerable) == 1);
    REQUIRE(b.endTurn() == CommandResult::Ok);
    CHECK(stacksOf(b.enemy(), StatusType::Vulnerable) == 0);
    CHECK(b.enemy().statuses().empty());
}

TEST_CASE("UC05-3 chuyển sang EnemyTurnState: khóa mọi thao tác (đánh bài - dùng thuốc - kết thúc lượt)") {
    StageBattle b(setupAt(4));
    std::set<BattlePhase> phases;
    const int probes = probeDuringEnemyTurn(b, [&] {
        phases.insert(b.engine().phase());
        const int hp = b.player().currentHp();
        const int turn = b.engine().turnCount();
        CHECK(b.play(0, 0) == CommandResult::NotPlayerTurn);
        CHECK(b.potion(0) == CommandResult::NotPlayerTurn);
        CHECK(b.endTurn() == CommandResult::NotPlayerTurn);
        CHECK(b.player().currentHp() == hp);
        CHECK(b.engine().turnCount() == turn);
    });
    CHECK(probes >= 2);
    CHECK(phases == std::set<BattlePhase>{BattlePhase::EnemyTurn});
    CHECK(b.engine().turnCount() == 2);  // the refused End Turns did not skip a turn
    CHECK(b.observer.count("TurnStarted:Enemy:1") == 1);
    CHECK(b.observer.count("TurnStarted:Player:2") == 1);
}

TEST_CASE("UC05-4 từng quái còn sống: xóa Giáp cũ rồi ra đòn đúng NextIntent đã báo trước") {
    StageBattle b(setupAt(1, deckOf("defend", 10)));
    REQUIRE(b.endTurn() == CommandResult::Ok);  // Húc
    REQUIRE(b.endTurn() == CommandResult::Ok);  // Hóa cứng
    REQUIRE(b.enemy().block() == 5);
    const int announced = b.engine().previewIntentDamage(0);
    CHECK(announced == 6);
    b.observer.clear();
    const int lost = b.hpLostOverEnemyTurn();
    CHECK(lost == announced);
    CHECK(b.enemy().block() == 0);
    const long cleared = b.observer.indexOf("Block:" + b.enemy().name() + ":0");
    const long hit = b.observer.indexOf("Hp:" + kHero + ":74->68");
    REQUIRE(cleared >= 0);
    REQUIRE(hit >= 0);
    CHECK(cleared < hit);
}

TEST_CASE("UC05-4 quái đã chết (CurrentHP = 0) không ra đòn - chỉ quái còn sống hành động") {
    bool sawAttack = false;
    bool sawDebuff = false;
    for (std::uint32_t seed = 1; seed <= 16; ++seed) {
        CAPTURE(seed);
        RunSetup setup = setupAt(4, jabDeck());
        setup.seed = seed;
        StageBattle b(setup);
        CHECK(b.playCards(4) == 4);  // 24 damage: the first Goblin (22 HP) dies
        REQUIRE_FALSE(b.enemy(0).isAlive());
        REQUIRE(b.enemy(1).currentHp() == 22);
        const core::Intent& intent = b.enemy(1).nextIntent();
        const int expectedLoss = intent.hasAttack() ? b.engine().previewIntentDamage(1) * intent.hits() : 0;
        const int expectedWeak = intent.hasAttack() ? 0 : 1;
        (intent.hasAttack() ? sawAttack : sawDebuff) = true;
        CHECK(b.hpLostOverEnemyTurn() == expectedLoss);
        CHECK(stacksOf(b.player(), StatusType::Weak) == expectedWeak);
        CHECK(b.enemy(0).currentHp() == 0);
        CHECK(b.enemy(0).block() == 0);
        CHECK(b.engine().enemiesDefeated() == 1);
        CHECK(b.observer.count("Defeated:" + b.enemy(0).name()) == 1);
    }
    CHECK(sawAttack);
    CHECK(sawDebuff);
}

TEST_CASE("UC05-5 về PlayerTurnState: xóa Giáp cũ của Player - hồi đầy MaxEnergy - quái tính intent mới - rút 5 lá") {
    StageBattle b(setupAt(1, deckOf("defend", 10)));
    REQUIRE(b.play(0) == CommandResult::Ok);
    REQUIRE(b.play(0) == CommandResult::Ok);
    REQUIRE(b.player().block() == 10);
    REQUIRE(b.player().currentEnergy() == 1);
    b.observer.clear();
    REQUIRE(b.endTurn() == CommandResult::Ok);

    CHECK(b.engine().phase() == BattlePhase::PlayerTurn);
    CHECK(b.engine().turnCount() == 2);
    CHECK(b.player().currentHp() == 80);  // 6 damage absorbed by the 10 Block
    CHECK(b.player().block() == 0);       // the leftover 4 Block does not carry over
    CHECK(b.player().currentEnergy() == 3);
    CHECK(b.hand() == 5);
    CHECK(b.pile(Pile::Draw) == 0);
    CHECK(b.pile(Pile::Discard) == 5);
    CHECK(b.enemy().nextIntent().type() == core::IntentType::Defend);  // the next move of the cycle

    const long enemyTurn = b.observer.indexOf("TurnStarted:Enemy:1");
    const long blockGone = b.observer.indexOf("Block:" + kHero + ":0");
    const long energy = b.observer.indexOf("Energy:3/3");
    const long intent = b.observer.indexOf("Intent:" + b.enemy().name());
    const long playerTurn = b.observer.indexOf("TurnStarted:Player:2");
    REQUIRE(enemyTurn >= 0);
    CHECK(enemyTurn < blockGone);
    CHECK(blockGone < energy);
    CHECK(energy < intent);
    CHECK(intent < playerTurn);
}

TEST_CASE("UC05-E1 / S6.3-include: Player hết máu giữa lượt quái thì ngắt vòng lặp quái còn lại và thua ngay") {
    bool tested = false;
    for (std::uint32_t seed = 1; seed <= 30 && !tested; ++seed) {
        CAPTURE(seed);
        RunSetup setup = setupAt(4, deckOf("defend", 10));
        setup.seed = seed;
        setup.hp = 3;
        setup.potions.clear();
        StageBattle b(setup);
        if (!b.enemy(0).nextIntent().hasAttack() || !b.enemy(1).nextIntent().hasAttack()) continue;
        tested = true;
        b.observer.clear();
        REQUIRE(b.endTurn() == CommandResult::Ok);
        CHECK(b.player().currentHp() == 0);
        CHECK(b.engine().phase() == BattlePhase::Defeat);
        CHECK(b.engine().outcome() == std::optional<core::BattleOutcome>(core::BattleOutcome::Defeat));
        // The first hit of the first Goblin kills; nothing else lands (4 hits were planned).
        CHECK(b.observer.count("Hp:" + kHero + ":3->0") == 1);
        std::size_t hpEvents = 0;
        for (const std::string& event : b.observer.events()) hpEvents += event.rfind("Hp:" + kHero, 0) == 0 ? 1 : 0;
        CHECK(hpEvents == 1);
        CHECK(b.observer.events().back() == "BattleEnded:Defeat");
        CHECK(b.observer.count("TurnStarted:Player:2") == 0);
        CHECK(b.engine().turnCount() == 1);
        // UC06 takes over: the battle accepts nothing more.
        CHECK(b.play(0) == CommandResult::BattleOver);
        CHECK(b.potion(0) == CommandResult::BattleOver);
        CHECK(b.endTurn() == CommandResult::BattleOver);
    }
    CHECK(tested);
}

TEST_CASE("UC05-E2 / S6.3-extend: Boss còn <= 75 HP thì chuyển Phase 2 trong lượt của Boss - +4 Strength vĩnh viễn - đổi bộ chiêu") {
    StageBattle b(setupAt(10, jabDeck()));
    const std::string boss = b.enemy().name();
    b.playCards(5);
    REQUIRE(b.endTurn() == CommandResult::Ok);
    b.playCards(5);
    REQUIRE(b.endTurn() == CommandResult::Ok);
    b.playCards(5);
    REQUIRE(b.enemy().currentHp() == 75);
    CHECK(b.observer.count("Phase:" + boss + ":2") == 0);
    CHECK(b.engine().previewIntentDamage(0) == 14);  // still announcing the phase-1 move
    b.observer.clear();
    REQUIRE(b.endTurn() == CommandResult::Ok);

    const long enemyTurn = b.observer.indexOf("TurnStarted:Enemy:3");
    const long phase = b.observer.indexOf("Phase:" + boss + ":2");
    const long hit = b.observer.indexOf("Hp:" + kHero + ":66->42");
    const long playerTurn = b.observer.indexOf("TurnStarted:Player:4");
    REQUIRE(phase >= 0);
    REQUIRE(hit >= 0);
    CHECK(enemyTurn < phase);
    CHECK(phase < hit);  // the enraged move is used in the same enemy turn
    CHECK(hit < playerTurn);
    CHECK(b.enemy().strength() == 4);

    // Permanent: Strength does not decay, and healing above 75 is impossible, so phase 2 stays.
    for (int turn = 0; turn < 2; ++turn) REQUIRE(b.endTurn() == CommandResult::Ok);
    CHECK(b.enemy().strength() == 4);
    CHECK(b.observer.count("Phase:" + boss + ":2") == 1);
}

// ================================================================ UC06 ========================================

TEST_CASE("UC06-1 thắng trận: VictoryState - Relic sau trận - thưởng Gold + 3 lá chọn 1 - đánh dấu hoàn thành - Auto-Save - về Map") {
    RunSetup setup = setupAt(1, jabDeck());
    setup.hp = 50;
    setup.relics = {"demon_blood"};
    AppBattle b(setup);
    REQUIRE(b.fightToEnd() == core::BattleOutcome::Victory);
    CHECK(b.engine().phase() == BattlePhase::Victory);
    CHECK(b.session().currentHp() == 56);  // Máu Quỷ: +6 HP after the won battle
    CHECK(b.session().player().block() == 0);
    CHECK(b.session().player().statuses().empty());

    b.finish();
    CHECK(b.fx.nav.calls == std::vector<Call>{{"replace", SceneId::Result}});
    CHECK(b.session().stats().enemiesKilled() == 1);

    app::RewardController reward(b.fx.app, b.fx.run, b.fx.nav);
    REQUIRE(reward.mode() == app::RewardController::Mode::Reward);
    const int gold = reward.reward().gold();
    CHECK(gold >= 10);
    CHECK(gold <= 20);
    REQUIRE(reward.reward().cardChoices().size() == 3);
    REQUIRE(reward.cardChoices().size() == 3);
    const std::set<std::string> distinct(reward.reward().cardChoices().begin(), reward.reward().cardChoices().end());
    CHECK(distinct.size() == 3);
    for (const std::string& id : distinct) CHECK(services().content().card(id).rarity() != core::Rarity::Basic);
    CHECK_FALSE(reward.reward().relicId());  // only Elites drop a relic
    CHECK(reward.relic() == nullptr);
    CHECK(b.session().gold() == 99);  // nothing is granted before the player confirms

    const std::string picked = reward.reward().cardChoices()[2];
    reward.chooseCard(2);
    reward.confirm();
    CHECK(b.session().gold() == 99 + gold);
    CHECK(b.session().player().deckSize() == 11);
    CHECK(b.session().player().cardAt(10).id() == picked);
    CHECK(b.session().node(1).isCompleted());
    CHECK(b.session().currentStage() == 2);
    CHECK(b.fx.nav.calls.back() == Call{"replace", SceneId::Map});
    const auto saved = b.fx.saves.readSnapshot();
    REQUIRE(saved);
    CHECK(saved->currentStage() == 2);
    CHECK(saved->gold() == 99 + gold);
    CHECK(saved->currentHp() == 56);
    CHECK(saved->deck().size() == 11);
}

TEST_CASE("UC06-1 thắng Elite: thưởng nhiều Vàng hơn - có thẻ hiếm - chắc chắn thêm 1 Relic") {
    for (std::uint32_t seed = 1; seed <= 15; ++seed) {
        CAPTURE(seed);
        RunSetup setup = setupAt(6, jabDeck());
        setup.seed = seed;
        AppBattle b(setup);
        REQUIRE(b.fightToEnd() == core::BattleOutcome::Victory);
        b.finish();
        CHECK(b.session().stats().elitesKilled() == 1);
        app::RewardController reward(b.fx.app, b.fx.run, b.fx.nav);
        CHECK(reward.reward().gold() >= 25);
        CHECK(reward.reward().gold() <= 35);
        REQUIRE(reward.reward().cardChoices().size() == 3);
        int rares = 0;
        for (const std::string& id : reward.reward().cardChoices())
            rares += services().content().card(id).rarity() == core::Rarity::Rare ? 1 : 0;
        CHECK(rares >= 1);
        REQUIRE(reward.reward().relicId());
        REQUIRE(reward.relic() != nullptr);
        CHECK(reward.relic()->tier() != core::RelicTier::Starter);
        reward.skipCard();  // the relic does not depend on taking a card
        CHECK(b.session().player().relicCount() == 1);
        CHECK(b.session().player().hasRelic(*reward.reward().relicId()));
        CHECK(b.session().currentStage() == 7);
    }
}

TEST_CASE("UC06-2 thua trận: DefeatState - bảng tổng kết (số tầng - quái đã hạ - bộ bài) - về MainMenu - save bị xóa") {
    RunSetup setup = setupAt(4, deckOf("defend", 10));
    setup.hp = 5;
    setup.potions.clear();
    setup.stats = core::RunStats(2, 0, false);
    AppBattle b(setup);
    REQUIRE(b.fx.saves.probe().status == infra::SaveStatus::Valid);
    REQUIRE(b.passUntilEnd() == core::BattleOutcome::Defeat);
    CHECK(b.engine().phase() == BattlePhase::Defeat);
    b.finish();
    CHECK(b.session().status() == core::RunStatus::Lost);
    CHECK(b.fx.nav.calls == std::vector<Call>{{"replace", SceneId::Result}});
    CHECK(b.fx.saves.probe().status == infra::SaveStatus::Missing);  // approved: a lost run cannot be continued

    app::RewardController result(b.fx.app, b.fx.run, b.fx.nav);
    REQUIRE(result.mode() == app::RewardController::Mode::Summary);
    const core::RunSummary& summary = result.summary();
    CHECK_FALSE(summary.won());
    CHECK(summary.floorsCleared() == 3);
    CHECK(summary.enemiesKilled() == 2);
    CHECK_FALSE(summary.bossDefeated());
    REQUIRE(summary.deckTitles().size() == 10);
    CHECK(summary.deckTitles()[0] == "Defend");
    CHECK_THROWS_AS(result.confirm(), std::logic_error);  // there is no reward to claim after a defeat

    result.backToMenu();
    CHECK(b.fx.nav.calls.back() == Call{"resetTo", SceneId::MainMenu});
    b.battle.reset();
    app::MainMenuController menu(b.fx.app, b.fx.run, b.fx.nav);
    menu.refresh();
    CHECK_FALSE(b.fx.run.has());
    CHECK_FALSE(menu.canContinue());
}

TEST_CASE("UC06-E1 Bỏ qua thẻ thưởng (Skip Card): không thêm bài - chỉ nhận Gold - vẫn hoàn thành màn") {
    AppBattle b(setupAt(2, jabDeck()));
    REQUIRE(b.fightToEnd() == core::BattleOutcome::Victory);
    b.finish();
    app::RewardController reward(b.fx.app, b.fx.run, b.fx.nav);
    const auto deck = deckSignature(b.session().player());
    const int gold = reward.reward().gold();
    reward.chooseCard(0);  // changing one's mind is allowed
    reward.skipCard();
    CHECK(deckSignature(b.session().player()) == deck);
    CHECK(b.session().gold() == 99 + gold);
    CHECK(b.session().node(2).isCompleted());
    CHECK(b.session().currentStage() == 3);
    CHECK(b.fx.saves.readSnapshot()->currentStage() == 3);
    CHECK(b.fx.saves.readSnapshot()->deck().size() == 10);
    CHECK(reward.reward().isClaimed());
}

TEST_CASE("UC06 thắng Boss: nhận thưởng xong thì hành trình hoàn thành - bảng tổng kết chiến thắng - save bị xóa") {
    AppBattle b(setupAt(10, jabDeck()));
    REQUIRE(b.fightToEnd() == core::BattleOutcome::Victory);
    b.finish();
    CHECK(b.session().stats().bossDefeated());
    app::RewardController reward(b.fx.app, b.fx.run, b.fx.nav);
    REQUIRE(reward.mode() == app::RewardController::Mode::Reward);
    CHECK(reward.reward().gold() == 100);
    CHECK(reward.reward().cardChoices().empty());
    reward.confirm();
    CHECK(b.session().status() == core::RunStatus::Won);
    CHECK(b.session().isFinished());
    CHECK(b.session().node(10).isCompleted());
    CHECK(b.fx.nav.calls.back() == Call{"replace", SceneId::Result});  // no stage 11: summary instead of the map
    CHECK(b.fx.saves.probe().status == infra::SaveStatus::Missing);

    app::RewardController result(b.fx.app, b.fx.run, b.fx.nav);
    REQUIRE(result.mode() == app::RewardController::Mode::Summary);
    CHECK(result.summary().won());
    CHECK(result.summary().bossDefeated());
    CHECK(result.summary().floorsCleared() == 10);
}

// ================================================================ UC07 ========================================

TEST_CASE("UC07-1 Lửa trại hiển thị 2 lựa chọn: Nghỉ ngơi và Rèn bài") {
    AppFixture f;
    RunSetup setup = setupAt(5);
    setup.hp = 30;
    f.startAt(setup);
    app::RestSiteController rest(f.app, f.run, f.nav);
    CHECK(rest.step() == app::RestSiteController::Step::Choosing);
    CHECK(rest.healAmount() == 24);
    CHECK(rest.canSmith());
    CHECK(std::string(app::text::kRest) == "Nghỉ ngơi");
    CHECK(std::string(app::text::kSmith) == "Rèn bài");
}

TEST_CASE("UC07-2a Nghỉ ngơi: hồi 30% MaxHP và không vượt quá MaxHP") {
    struct Row {
        int hp;
        int expected;
    };
    for (const Row row : {Row{1, 25}, Row{30, 54}, Row{55, 79}, Row{56, 80}, Row{57, 80}, Row{79, 80}, Row{80, 80}}) {
        CAPTURE(row.hp);
        AppFixture f;
        RunSetup setup = setupAt(9);
        setup.hp = row.hp;
        f.startAt(setup);
        app::RestSiteController rest(f.app, f.run, f.nav);
        CHECK(rest.healAmount() == row.expected - row.hp);
        CHECK(rest.rest() == core::RestResult::Ok);
        CHECK(f.run.session().currentHp() == row.expected);
        CHECK(f.run.session().maxHp() == 80);
        CHECK(rest.outcome() == app::text::healed(row.expected - row.hp));
        CHECK(rest.step() == app::RestSiteController::Step::Done);
    }
}

TEST_CASE("UC07-2 chỉ được chọn 1 hành động: nghỉ rồi thì không rèn - không nghỉ lần hai") {
    AppFixture f;
    RunSetup setup = setupAt(5);
    setup.hp = 10;
    f.startAt(setup);
    app::RestSiteController rest(f.app, f.run, f.nav);
    REQUIRE(rest.rest() == core::RestResult::Ok);
    CHECK(rest.rest() == core::RestResult::AlreadyActed);
    CHECK(f.run.session().currentHp() == 34);
    CHECK_FALSE(rest.canSmith());
    rest.beginSmith();
    CHECK(rest.step() == app::RestSiteController::Step::Done);
    CHECK(rest.smith(0) == core::RestResult::AlreadyActed);
    CHECK_FALSE(f.run.session().player().cardAt(0).isUpgraded());
    CHECK_FALSE(app::text::of(core::RestResult::AlreadyActed).empty());
}

TEST_CASE("UC07-2b Rèn bài: danh sách chỉ gồm bài chưa nâng cấp - chọn 1 lá lên phiên bản +") {
    AppFixture f;
    RunSetup setup = setupAt(5);
    setup.hp = 40;
    setup.deck[0] = core::DeckEntry("strike", true);
    f.startAt(setup);
    app::RestSiteController rest(f.app, f.run, f.nav);
    rest.beginSmith();
    CHECK(rest.step() == app::RestSiteController::Step::Smithing);
    const std::vector<std::size_t> indices = rest.upgradableIndices();
    CHECK(indices == std::vector<std::size_t>{1, 2, 3, 4, 5, 6, 7, 8, 9});
    CHECK(rest.upgradePreview(0) == nullptr);
    REQUIRE(rest.upgradePreview(9) != nullptr);
    CHECK(rest.upgradePreview(9)->title() == "Bash+");
    CHECK_FALSE(f.run.session().player().cardAt(9).isUpgraded());  // a preview changes nothing

    CHECK(rest.smith(0) == core::RestResult::InvalidIndex);   // already upgraded
    CHECK(rest.smith(10) == core::RestResult::InvalidIndex);  // out of range
    CHECK(rest.step() == app::RestSiteController::Step::Smithing);
    CHECK(rest.smith(9) == core::RestResult::Ok);
    const core::Player& player = f.run.session().player();
    CHECK(player.cardAt(9).isUpgraded());
    CHECK(player.cardAt(9).title() == "Bash+");
    CHECK(rest.outcome() == "Đã nâng cấp: Bash+");
    for (std::size_t i = 1; i < 9; ++i) CHECK_FALSE(player.cardAt(i).isUpgraded());
    CHECK(player.deckSize() == 10);
    CHECK(f.run.session().currentHp() == 40);
    CHECK(rest.smith(8) == core::RestResult::AlreadyActed);
    CHECK(rest.rest() == core::RestResult::AlreadyActed);
    CHECK(f.run.session().currentHp() == 40);
}

TEST_CASE("UC07-2b hủy Rèn bài quay lại chọn: chưa mất lượt hành động") {
    AppFixture f;
    f.startAt(setupAt(5));
    app::RestSiteController rest(f.app, f.run, f.nav);
    rest.beginSmith();
    rest.cancelSmith();
    CHECK(rest.step() == app::RestSiteController::Step::Choosing);
    CHECK(rest.canSmith());
    CHECK(rest.rest() == core::RestResult::Ok);
}

TEST_CASE("UC07-3 / S6.3-include: đánh dấu hoàn thành màn - Auto-Save - về MapScene") {
    for (const int stage : {5, 9}) {
        CAPTURE(stage);
        AppFixture f;
        RunSetup setup = setupAt(stage);
        setup.hp = 40;
        f.startAt(setup);
        SaveProbingNavigator nav(f.saves);
        app::RestSiteController rest(f.app, f.run, nav);
        REQUIRE(rest.smith(9) == core::RestResult::Ok);
        rest.continueToMap();
        CHECK(nav.mapReturns == 1);
        CHECK(nav.savedStageAtMap == stage + 1);  // already on disk when the map opens
        CHECK(f.run.session().node(stage).isCompleted());
        const auto saved = f.saves.readSnapshot();
        REQUIRE(saved);
        CHECK(saved->deck()[9].upgraded());  // the improvement is what got saved
        CHECK(saved->currentHp() == 40);
    }
}

TEST_CASE("UC07-E1 toàn bộ MasterDeck đã nâng cấp: Rèn bài bị vô hiệu hóa - chỉ cho Nghỉ ngơi") {
    AppFixture f;
    RunSetup setup = setupAt(5);
    setup.hp = 20;
    for (core::DeckEntry& entry : setup.deck) entry = core::DeckEntry(entry.cardId(), true);
    f.startAt(setup);
    app::RestSiteController rest(f.app, f.run, f.nav);
    CHECK_FALSE(rest.canSmith());
    CHECK(rest.upgradableIndices().empty());
    rest.beginSmith();
    CHECK(rest.step() == app::RestSiteController::Step::Choosing);
    CHECK(rest.smith(0) == core::RestResult::NothingToUpgrade);
    CHECK(rest.message() == app::text::of(core::RestResult::NothingToUpgrade));
    CHECK_FALSE(rest.message().empty());
    rest.continueToMap();  // not allowed yet: no action was taken
    CHECK(f.run.session().currentStage() == 5);
    CHECK(rest.rest() == core::RestResult::Ok);
    CHECK(f.run.session().currentHp() == 44);
    rest.continueToMap();
    CHECK(f.run.session().currentStage() == 6);
}

// ================================================================ UC08 ========================================

TEST_CASE("UC08-1 Kho báu: chọn nhận 1 Relic ngẫu nhiên - chỉ được chọn 1 lần - bấm Tiếp tục") {
    AppFixture f;
    f.startAt(setupAt(3));
    app::EventController event(f.app, f.run, f.nav);
    CHECK_FALSE(event.decided());
    CHECK_FALSE(event.choose(2));  // no such option
    CHECK_FALSE(event.decided());
    REQUIRE(event.choose(0));
    CHECK(event.decided());
    CHECK(event.chosenIndex() == std::optional<std::size_t>(0));
    const core::Player& player = f.run.session().player();
    REQUIRE(player.relicCount() == 1);
    CHECK(services().content().relic(player.relicAt(0).id()).tier() == core::RelicTier::Starter);
    CHECK(event.optionLabels()[0] == "Nhận Di vật: " + player.relicAt(0).name());
    CHECK(f.run.session().gold() == 99);
    CHECK_FALSE(event.choose(1));  // not both
    CHECK_FALSE(event.choose(0));
    CHECK(f.run.session().gold() == 99);
    CHECK(player.relicCount() == 1);
    event.continueToMap();
    CHECK(f.run.session().currentStage() == 4);
    CHECK(f.saves.readSnapshot()->relicIds() == std::vector<std::string>{player.relicAt(0).id()});
}

TEST_CASE("UC08-1 Kho báu: chọn nhận 50 Gold thì không nhận Relic") {
    AppFixture f;
    f.startAt(setupAt(3));
    SaveProbingNavigator nav(f.saves);
    app::EventController event(f.app, f.run, nav);
    REQUIRE(event.choose(1));
    CHECK(f.run.session().gold() == 149);
    CHECK(f.run.session().player().relicCount() == 0);
    CHECK_FALSE(event.choose(0));
    CHECK(f.run.session().player().relicCount() == 0);
    event.continueToMap();
    CHECK(nav.mapReturns == 1);
    CHECK(nav.savedStageAtMap == 4);  // S6.3 «include» Auto-Save
    CHECK(f.saves.readSnapshot()->gold() == 149);
}

TEST_CASE("UC08-2..3 Cửa hàng: mua thẻ bài / bình thuốc / Relic trừ đúng Gold và cập nhật MasterDeck - hành trang") {
    AppFixture f;
    RunSetup setup = setupAt(7);
    setup.gold = 2000;
    setup.potions.clear();
    f.startAt(setup);
    app::ShopController shop(f.app, f.run, f.nav);
    const core::Player& player = f.run.session().player();
    int gold = 2000;
    std::size_t cards = 10;
    std::size_t relics = 0;
    std::size_t potions = 0;
    for (std::size_t i = 0; i < shop.offerCount(); ++i) {
        const core::ShopOffer& offer = shop.offer(i);
        CAPTURE(offer.id());
        if (offer.kind() == core::ItemKind::Potion && potions == 3) continue;
        CHECK(shop.canAfford(i));
        CHECK(shop.buy(i) == core::ShopResult::Ok);
        gold -= offer.price();
        CHECK(shop.gold() == gold);
        CHECK(offer.isSold());
        CHECK(shop.message().empty());
        switch (offer.kind()) {
            case core::ItemKind::Card:
                ++cards;
                CHECK(player.cardAt(player.deckSize() - 1).id() == offer.id());
                break;
            case core::ItemKind::Potion:
                ++potions;
                CHECK(potionIds(player).back() == offer.id());
                break;
            case core::ItemKind::Relic:
                ++relics;
                CHECK(player.hasRelic(offer.id()));
                break;
        }
        CHECK(player.deckSize() == cards);
        CHECK(player.relicCount() == relics);
        CHECK(potionIds(player).size() == potions);
        // Sold means sold: a second purchase is refused and costs nothing.
        CHECK(shop.buy(i) == core::ShopResult::SoldOut);
        CHECK(shop.gold() == gold);
        CHECK(player.deckSize() == cards);
    }
    CHECK(cards == 15);
    CHECK(relics == 2);
    CHECK(potions == 2);
    CHECK(shop.buy(shop.offerCount()) == core::ShopResult::InvalidIndex);
    CHECK(shop.gold() == gold);
}

TEST_CASE("UC08-2 dịch vụ Xóa bài: trả phí - bỏ đúng 1 lá khỏi MasterDeck - mỗi lần ghé chỉ một lần") {
    AppFixture f;
    RunSetup setup = setupAt(7);
    setup.gold = 200;
    f.startAt(setup);
    app::ShopController shop(f.app, f.run, f.nav);
    const core::Player& player = f.run.session().player();
    const int price = shop.removalPrice();
    CHECK(price == 75);
    CHECK(shop.removeCard(10) == core::ShopResult::InvalidIndex);
    CHECK(shop.gold() == 200);
    REQUIRE(shop.removeCard(0) == core::ShopResult::Ok);  // a Strike
    CHECK(shop.gold() == 200 - price);
    CHECK(player.deckSize() == 9);
    CHECK(countCard(player, "strike") == 4);
    CHECK(countCard(player, "defend") == 4);
    CHECK(countCard(player, "bash") == 1);
    CHECK_FALSE(shop.removalAvailable());
    CHECK(shop.removeCard(0) == core::ShopResult::RemovalUsed);
    CHECK(shop.gold() == 200 - price);
    CHECK(player.deckSize() == 9);
    CHECK_FALSE(shop.message().empty());
}

TEST_CASE("UC08-4 / S6.3-include: Rời cửa hàng gọi Auto-Save rồi quay lại MapScene") {
    AppFixture f;
    RunSetup setup = setupAt(7);
    setup.gold = 500;
    f.startAt(setup);
    SaveProbingNavigator nav(f.saves);
    app::ShopController shop(f.app, f.run, nav);
    std::string bought;
    for (std::size_t i = 0; i < shop.offerCount() && bought.empty(); ++i)
        if (shop.offer(i).kind() == core::ItemKind::Card && shop.buy(i) == core::ShopResult::Ok) bought = shop.offer(i).id();
    REQUIRE_FALSE(bought.empty());
    const int gold = shop.gold();
    CHECK(f.saves.readSnapshot()->gold() == 500);  // purchases are saved at the transition, not one by one
    shop.leave();
    CHECK(nav.mapReturns == 1);
    CHECK(nav.savedStageAtMap == 8);
    const auto saved = f.saves.readSnapshot();
    REQUIRE(saved);
    CHECK(saved->gold() == gold);
    REQUIRE(saved->deck().size() == 11);
    CHECK(saved->deck().back().cardId() == bought);
    CHECK(f.run.session().node(7).isCompleted());
}

TEST_CASE("UC08-E1 Gold nhỏ hơn giá vật phẩm hoặc phí xóa bài: từ chối - giữ nguyên Gold - báo \"Không đủ Vàng\"") {
    AppFixture f;
    RunSetup setup = setupAt(7);
    setup.gold = 49;  // below the cheapest price on the shelf
    setup.potions.clear();
    f.startAt(setup);
    app::ShopController shop(f.app, f.run, f.nav);
    const std::string before = describeRun(f.run.session());
    for (std::size_t i = 0; i < shop.offerCount(); ++i) {
        CAPTURE(shop.offer(i).id());
        CHECK_FALSE(shop.canAfford(i));
        CHECK(shop.buy(i) == core::ShopResult::NotEnoughGold);
        CHECK(shop.message() == "Không đủ Vàng");
        CHECK_FALSE(shop.offer(i).isSold());  // still for sale
    }
    CHECK_FALSE(shop.canAffordRemoval());
    CHECK(shop.removeCard(0) == core::ShopResult::NotEnoughGold);
    CHECK(shop.message() == "Không đủ Vàng");
    CHECK(shop.removalAvailable());  // a refused removal does not use up the service
    CHECK(describeRun(f.run.session()) == before);
    shop.leave();  // leaving empty-handed is always possible
    CHECK(f.run.session().currentStage() == 8);
    CHECK(f.run.session().gold() == 49);
}

// ================================================================ §6.3 ========================================

TEST_CASE("S6.3-include Auto-Save: UC06 nhận thưởng ghi save.json trước khi quay lại bản đồ") {
    AppBattle b(setupAt(8, jabDeck()));
    REQUIRE(b.fightToEnd() == core::BattleOutcome::Victory);
    b.finish();
    CHECK(b.fx.saves.readSnapshot()->currentStage() == 8);  // the win alone is not a stage transition
    SaveProbingNavigator nav(b.fx.saves);
    app::RewardController reward(b.fx.app, b.fx.run, nav);
    reward.confirm();
    CHECK(nav.mapReturns == 1);
    CHECK(nav.savedStageAtMap == 9);
    CHECK(b.fx.saves.readSnapshot()->currentHp() == b.session().currentHp());
    CHECK(b.fx.saves.readSnapshot()->stats().enemiesKilled() == 1);
}

TEST_CASE("S6.3-include kiểm tra kết thúc trận: sau mỗi lá bài và sau mỗi đòn của quái - không bao giờ trễ một nhịp") {
    // After a card: the second Goblin's death ends the battle inside that very command.
    StageBattle win(setupAt(4, deckOf("cleave", 10, true)));  // 11 to all enemies
    REQUIRE(win.play(0) == CommandResult::Ok);
    CHECK(win.engine().phase() == BattlePhase::PlayerTurn);
    REQUIRE(win.play(0) == CommandResult::Ok);
    CHECK(win.engine().phase() == BattlePhase::Victory);
    CHECK(win.engine().enemiesDefeated() == 2);
    CHECK(win.play(0) == CommandResult::BattleOver);
    CHECK(win.endTurn() == CommandResult::BattleOver);
    CHECK(win.observer.count("BattleEnded:Victory") == 1);

    // After an enemy move: defeat is decided inside End Turn, before any new player turn starts.
    RunSetup setup = setupAt(6, deckOf("defend", 10));
    setup.hp = 12;
    setup.potions.clear();
    StageBattle lose(setup);
    REQUIRE(lose.endTurn() == CommandResult::Ok);
    CHECK(lose.engine().phase() == BattlePhase::Defeat);
    CHECK(lose.observer.count("BattleEnded:Defeat") == 1);
    CHECK(lose.observer.count("TurnStarted:Player:2") == 0);
}

// ================================================================ F1.x ========================================

namespace {

struct CountingScene final : app::Scene {
    CountingScene(app::SceneNavigator& nav, bool overlay, int& updates) : Scene(nav), overlay_(overlay), updates_(updates) {}
    void handleInput(const InputSnapshot&) override {}
    void update(float) override { ++updates_; }
    void draw() const override {}
    bool isOverlay() const override { return overlay_; }

private:
    bool overlay_;
    int& updates_;
};

struct CountingFactory final : app::ISceneFactory {
    std::unique_ptr<app::Scene> create(SceneId id, app::SceneNavigator& nav) override {
        const bool overlay = id == SceneId::Pause || id == SceneId::DeckView || id == SceneId::Settings;
        return std::make_unique<CountingScene>(nav, overlay, overlay ? overlayUpdates : gameUpdates);
    }
    int gameUpdates = 0;
    int overlayUpdates = 0;
};

}  // namespace

TEST_CASE("F1.1.2 Tạm dừng / Tiếp tục: ESC trong trận mở Pause - trận đấu bên dưới đứng yên - Tiếp tục thì chơi lại") {
    AppFixture f;
    f.startAt(setupAt(1));
    app::BattleController battle(f.app, f.run, f.nav);
    battle.start();
    InputSnapshot esc;
    esc.escPressed = true;
    battle.handleInput(esc);
    CHECK(f.nav.calls == std::vector<Call>{{"push", SceneId::Pause}});
    CHECK(battle.engine().phase() == BattlePhase::PlayerTurn);
    CHECK(battle.engine().turnCount() == 1);
    CHECK(battle.engine().deck().size(Pile::Hand) == 5);

    // The scene stack only updates the top scene, so everything under the overlay is frozen.
    CountingFactory factory;
    app::SceneManager scenes(factory);
    scenes.push(SceneId::Battle);
    scenes.applyPending();
    scenes.update(0.1f);
    scenes.push(SceneId::Pause);
    scenes.applyPending();
    for (int i = 0; i < 5; ++i) scenes.update(0.1f);
    CHECK(factory.gameUpdates == 1);
    CHECK(factory.overlayUpdates == 5);
    scenes.pop();  // "Tiếp tục"
    scenes.applyPending();
    scenes.update(0.1f);
    CHECK(factory.gameUpdates == 2);
    CHECK(scenes.size() == 1);
}

TEST_CASE("F1.1.2 menu Tạm dừng: Tiếp tục - Xem bộ bài (MasterDeck) - Cài đặt - Về menu chính (giữ save) - Thoát") {
    AppFixture f;
    RunSetup setup = setupAt(4);
    setup.gold = 111;
    f.startAt(setup);
    app::PauseController pause(f.app, f.run, f.nav);
    pause.resume();
    pause.openDeck();
    pause.openSettings();
    CHECK(f.nav.calls == std::vector<Call>{{"pop", SceneId::MainMenu}, {"push", SceneId::DeckView}, {"push", SceneId::Settings}});
    // What the deck view shows is the master deck itself.
    CHECK(f.run.session().player().masterDeckView().size() == 10);
    CHECK(f.run.session().player().masterDeckView()[9]->id() == "bash");

    pause.quitToMenu();
    CHECK(f.nav.calls.back() == Call{"resetTo", SceneId::MainMenu});
    CHECK(f.saves.probe().status == infra::SaveStatus::Valid);
    CHECK(f.saves.readSnapshot()->gold() == 111);
    pause.quitGame();
    CHECK(f.nav.calls.back().op == "quit");

    app::MapController map(f.run, f.nav);
    map.openDeck();
    CHECK(f.nav.calls.back() == Call{"push", SceneId::DeckView});
    map.openPause();
    CHECK(f.nav.calls.back() == Call{"push", SceneId::Pause});
}

TEST_CASE("F1.1.2 thoát giữa trận rồi Tiếp tục hành trình: quay về đầu tầng đang chơi với trạng thái đã lưu") {
    AppFixture f;
    f.startAt(setupAt(2));
    {
        app::BattleSession battle(f.run.session(), f.run.stageRandom(), services());
        battle.engine().startBattle();
        REQUIRE(battle.engine().execute(core::EndTurnCommand()) == CommandResult::Ok);
        REQUIRE(battle.engine().execute(core::EndTurnCommand()) == CommandResult::Ok);
        REQUIRE(f.run.session().currentHp() < 80);
    }
    app::PauseController(f.app, f.run, f.nav).quitToMenu();
    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.refresh();
    REQUIRE(menu.canContinue());
    menu.continueRun();
    CHECK(f.run.session().currentStage() == 2);
    CHECK(f.run.session().currentHp() == 80);  // the abandoned fight left no trace
    CHECK(f.run.session().player().block() == 0);
    CHECK(f.run.session().player().statuses().empty());
}

TEST_CASE("F1.1.3 Cài đặt âm thanh và tốc độ hiệu ứng: lưu settings.json và còn nguyên sau khi mở lại game") {
    TempDir dir;
    const std::filesystem::path file = dir / "settings.json";
    const std::filesystem::path defaults = dataDir() / "settings.default.json";
    RecordingNavigator nav;
    {
        const infra::SettingsStore store(file, defaults);
        infra::GameSettings settings = store.load();
        CHECK(settings.masterVolume() == doctest::Approx(0.8));  // shipped defaults
        CHECK(settings.animationSpeed() == doctest::Approx(1.0));
        app::SettingsController controller(settings, store, nav);
        CHECK(controller.animationSpeeds() == std::vector<float>{0.5f, 1.0f, 2.0f});
        controller.setVolume(0.35f);
        CHECK(controller.setAnimationSpeed(2.0f));
        CHECK_FALSE(controller.setAnimationSpeed(3.0f));  // not an offered speed
        CHECK_FALSE(controller.setAnimationSpeed(0.0f));
        CHECK_FALSE(controller.setAnimationSpeed(-1.0f));
        CHECK(settings.animationSpeed() == doctest::Approx(2.0));
        controller.setVolume(1.7f);
        CHECK(settings.masterVolume() == doctest::Approx(1.0));
        controller.setVolume(-0.2f);
        CHECK(settings.masterVolume() == doctest::Approx(0.0));
        controller.setVolume(0.35f);
        controller.close();  // saves and returns to the previous screen
        CHECK(nav.calls == std::vector<Call>{{"pop", SceneId::MainMenu}});
        CHECK(controller.message().empty());
    }
    const infra::SettingsStore reopened(file, defaults);
    const infra::GameSettings loaded = reopened.load();
    CHECK(loaded.masterVolume() == doctest::Approx(0.35));
    CHECK(loaded.animationSpeed() == doctest::Approx(2.0));

    // A damaged settings file never blocks the game: defaults are used.
    for (const char* content : {"", "{", "[]", "{\"masterVolume\": 7, \"animationSpeed\": 1.0}",
                                "{\"masterVolume\": 0.5, \"animationSpeed\": 3.0}", "{\"masterVolume\": \"loud\"}"}) {
        CAPTURE(content);
        writeFile(file, content);
        const infra::GameSettings fallback = reopened.load();
        CHECK(fallback.masterVolume() == doctest::Approx(0.8));
        CHECK(fallback.animationSpeed() == doctest::Approx(1.0));
    }
}

TEST_CASE("F1.1.3 tốc độ hiệu ứng chỉ đổi thời gian hoạt cảnh - không đổi kết quả trận đấu") {
    std::vector<std::string> outcomes;
    for (const float speed : {0.5f, 2.0f}) {
        AppFixture f;
        f.settings.setAnimationSpeed(speed);
        f.startAt(setupAt(1, jabDeck()));
        app::BattleController battle(f.app, f.run, f.nav);
        battle.start();
        int frames = 0;
        while (battle.inputLocked() && frames < 10000) {
            battle.update(0.05f);
            ++frames;
        }
        CHECK_FALSE(battle.inputLocked());
        outcomes.push_back(std::to_string(battle.engine().enemy(0).currentHp()) + "/" +
                           std::to_string(battle.engine().deck().size(Pile::Hand)) + "/" + std::to_string(frames));
    }
    REQUIRE(outcomes.size() == 2);
    CHECK(outcomes[0].substr(0, 4) == outcomes[1].substr(0, 4));  // same battle state
    CHECK(outcomes[0] != outcomes[1]);                            // but the slow setting took more frames
}

TEST_CASE("F1.1.3 thoát trò chơi: menu chính và menu tạm dừng đều yêu cầu quit") {
    AppFixture f;
    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.openSettings();
    menu.quitGame();
    CHECK(f.nav.calls == std::vector<Call>{{"push", SceneId::Settings}, {"quit", SceneId::MainMenu}});
}

TEST_CASE("F1.3.2 tổng kết cuối hành trình: điểm = 100/tầng + 20/quái + 50/Elite + 500 khi hạ Boss") {
    const core::ScoreRules& rules = config().score();
    CHECK(rules.perFloor() == 100);
    CHECK(rules.perEnemy() == 20);
    CHECK(rules.perElite() == 50);
    CHECK(rules.bossBonus() == 500);

    SUBCASE("thua ở tầng 8 sau khi hạ 5 quái trong đó có 1 Elite") {
        RunSetup setup = setupAt(8);
        setup.stats = core::RunStats(5, 1, false);
        auto bundle = makeRun(setup);
        bundle.session().recordDefeat(0);
        const core::RunSummary summary = services().score().summarize(bundle.session());
        CHECK_FALSE(summary.won());
        CHECK(summary.floorsCleared() == 7);
        CHECK(summary.enemiesKilled() == 5);
        CHECK(summary.elitesKilled() == 1);
        CHECK(summary.score() == 7 * 100 + 5 * 20 + 1 * 50);
        CHECK(summary.deckTitles().size() == 10);
    }
    SUBCASE("quái hạ được trong trận thua vẫn được tính") {
        auto bundle = makeRun(setupAt(4));
        bundle.session().recordDefeat(1);
        const core::RunSummary summary = services().score().summarize(bundle.session());
        CHECK(summary.enemiesKilled() == 1);
        CHECK(summary.score() == 3 * 100 + 1 * 20);
    }
    SUBCASE("thắng Boss: đủ 10 tầng và cộng thưởng Boss") {
        RunSetup setup = setupAt(10);
        setup.stats = core::RunStats(6, 1, false);
        setup.deck[0] = core::DeckEntry("strike", true);
        auto bundle = makeRun(setup);
        bundle.session().recordVictory(1);
        bundle.session().completeCurrentStage();
        const core::RunSummary summary = services().score().summarize(bundle.session());
        CHECK(summary.won());
        CHECK(summary.bossDefeated());
        CHECK(summary.floorsCleared() == 10);
        CHECK(summary.enemiesKilled() == 7);
        CHECK(summary.score() == 10 * 100 + 7 * 20 + 1 * 50 + 500);
        CHECK(summary.deckTitles()[0] == "Strike+");
    }
}

TEST_CASE("F1.3.3 nạp cấu hình từ JSON: đủ nội dung - thiếu thư mục dữ liệu thì báo DataLoadError chứ không crash") {
    const infra::ContentDatabase& content = services().content();
    CHECK(content.cards().size() == 21);
    CHECK(content.enemies().size() == 6);
    CHECK(content.relics().size() == 8);
    CHECK(content.potions().size() == 6);
    CHECK(content.stageCount() == 10);
    TempDir empty;
    CHECK_THROWS_AS(infra::GameServices::load(empty.path()), infra::DataLoadError);
}
