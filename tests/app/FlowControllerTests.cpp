#include <optional>
#include <string>
#include <vector>

#include "app/AppTestSupport.h"
#include "doctest/doctest.h"
#include "game/app/EventController.h"
#include "game/app/MainMenuController.h"
#include "game/app/MapController.h"
#include "game/app/PauseController.h"
#include "game/app/RestSiteController.h"
#include "game/app/RewardController.h"
#include "game/app/SettingsController.h"
#include "game/app/ShopController.h"
#include "game/app/StageFlow.h"
#include "game/app/UiText.h"

using namespace game;
using namespace game::test;
using app::SceneId;
using Call = RecordingNavigator::Call;

namespace {

int countId(const core::RunSession& session, const std::string& id) {
    int n = 0;
    for (const std::string& card : deckIds(session)) n += card == id ? 1 : 0;
    return n;
}

}  // namespace

// ---------------- Main menu (UC01) ----------------

TEST_CASE("MainMenuController disables Continue when save missing") {
    AppFixture f;
    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.refresh();
    CHECK_FALSE(menu.canContinue());
    CHECK(menu.notice() == app::text::kNoValidSave);
}

TEST_CASE("MainMenuController disables Continue when save corrupt") {
    AppFixture f;
    writeFile(f.dir / "save.json", "{ not json");
    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.refresh();
    CHECK_FALSE(menu.canContinue());
    CHECK_FALSE(menu.notice().empty());
    menu.continueRun();
    CHECK_FALSE(f.run.has());
    CHECK(f.nav.calls.empty());
}

TEST_CASE("MainMenuController continue restores stage, HP, gold, deck") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 4;
    setup.hp = 55;
    setup.gold = 140;
    setup.deck.emplace_back("strike", true);
    f.startAt(setup);
    f.run.end();

    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.refresh();
    REQUIRE(menu.canContinue());
    CHECK(menu.notice().empty());
    menu.continueRun();
    REQUIRE(f.run.has());
    const core::RunSession& s = f.run.session();
    CHECK(s.currentStage() == 4);
    CHECK(s.currentHp() == 55);
    CHECK(s.gold() == 140);
    CHECK(s.player().deckSize() == 11);
    CHECK(s.player().cardAt(10).isUpgraded());
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});
}

TEST_CASE("MainMenuController new run starts at stage 1 with 80/80 HP, 99 gold, 5 Strike/4 Defend/1 Bash") {
    AppFixture f;
    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.newRun();
    REQUIRE(f.run.has());
    const core::RunSession& s = f.run.session();
    CHECK(s.currentStage() == 1);
    CHECK(s.currentHp() == 80);
    CHECK(s.maxHp() == 80);
    CHECK(s.gold() == 99);
    CHECK(s.player().maxEnergy() == 3);
    CHECK(s.seed() == 777);
    CHECK(countId(s, "strike") == 5);
    CHECK(countId(s, "defend") == 4);
    CHECK(countId(s, "bash") == 1);
    CHECK(s.stageCount() == 10);
    CHECK(f.saves.probe().status == infra::SaveStatus::Valid);  // auto-saved right after the new run
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});
}

// ---------------- Map (UC02) ----------------

TEST_CASE("MapController rejects locked node") {
    AppFixture f;
    f.startAt({});
    app::MapController map(f.run, f.nav);
    CHECK(map.select(5) == core::EnterResult::Locked);
    CHECK(f.nav.calls.empty());
}

TEST_CASE("MapController rejects completed node") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 3;
    f.startAt(setup);
    app::MapController map(f.run, f.nav);
    CHECK(map.select(1) == core::EnterResult::AlreadyCompleted);
    CHECK(f.nav.calls.empty());
}

TEST_CASE("MapController selecting current node navigates to mapped scene") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 2;
    f.startAt(setup);
    app::MapController map(f.run, f.nav);

    const auto nodes = map.nodes();
    REQUIRE(nodes.size() == 10);
    CHECK(nodes[0].state == core::NodeState::Completed);
    CHECK(nodes[1].state == core::NodeState::Available);
    for (std::size_t i = 2; i < nodes.size(); ++i) CHECK(nodes[i].state == core::NodeState::Locked);
    CHECK(nodes[9].type == core::NodeType::Boss);
    CHECK(nodes[2].title == "Rương Kho Báu Cổ");

    CHECK(map.select(2) == core::EnterResult::Ok);
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Battle}});
}

// ---------------- StageFlow (auto-save) ----------------

TEST_CASE("StageFlow completeStage marks node, advances stage and writes save") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 5;  // rest site: no victory needed
    f.startAt(setup);
    f.run.session().player().addGold(1);
    app::StageFlow flow(f.run, f.saves, f.nav);
    flow.completeStage();

    CHECK(f.run.session().currentStage() == 6);
    CHECK(f.run.session().node(5).isCompleted());
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});
    const auto reloaded = f.saves.load(services().runs());
    REQUIRE(reloaded);
    CHECK(reloaded->session().currentStage() == 6);
    CHECK(reloaded->session().gold() == 100);
}

TEST_CASE("StageFlow completing stage 10 erases save and goes to Result") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 10;
    f.startAt(setup);
    f.run.session().recordVictory(1);
    app::StageFlow flow(f.run, f.saves, f.nav);
    flow.completeStage();

    CHECK(f.run.session().status() == core::RunStatus::Won);
    CHECK(f.saves.probe().status == infra::SaveStatus::Missing);
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Result}});
}

TEST_CASE("PauseController quit to menu keeps the last auto-save") {
    AppFixture f;
    f.startAt({});
    app::PauseController pause(f.app, f.run, f.nav);
    pause.quitToMenu();
    CHECK(f.saves.probe().status == infra::SaveStatus::Valid);
    CHECK(f.nav.calls == std::vector<Call>{{"resetTo", SceneId::MainMenu}});
    // The game loop draws the scene under Pause before applying resetTo: the run must still be there.
    REQUIRE(f.run.has());
    CHECK_NOTHROW(f.run.session().currentStage());
    app::MainMenuController menu(f.app, f.run, f.nav);  // built by resetTo once every scene is gone
    CHECK_FALSE(f.run.has());
}

TEST_CASE("StageFlow keeps playing and reports a notice when save.json cannot be written") {
    AppFixture f;
    FakeSaveRepository broken;
    broken.failWrites = true;
    app::StageFlow flow(f.run, broken, f.nav);

    CHECK_NOTHROW(flow.startRun(services().runs().newRun(777)));
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});
    CHECK(f.run.takeSaveFailure() == std::optional<std::string>(app::text::kSaveFailed));
    CHECK_FALSE(f.run.takeSaveFailure());  // shown once

    f.run.session().recordVictory(1);
    CHECK_NOTHROW(flow.completeStage());
    CHECK(f.run.session().currentStage() == 2);  // progress kept in memory
    CHECK(f.nav.calls.back() == Call{"replace", SceneId::Map});
    app::MapController map(f.run, f.nav);
    CHECK(map.takeSaveFailure() == std::optional<std::string>(app::text::kSaveFailed));
}

TEST_CASE("MainMenuController and StageFlow work over any ISaveRepository (in-memory fake)") {
    AppFixture f;
    FakeSaveRepository repo;
    app::AppServices services{f.app.game, repo, f.app.settingsStore, f.app.settings, f.app.newSeed};
    {
        app::MainMenuController menu(services, f.run, f.nav);
        menu.refresh();
        CHECK_FALSE(menu.canContinue());
        menu.newRun();  // auto-saves through the port
    }
    CHECK(repo.writes == 1);
    REQUIRE(repo.stored);
    CHECK(repo.stored->currentStage() == 1);
    CHECK_FALSE(f.saves.probe().status == infra::SaveStatus::Valid);  // save.json untouched

    app::MainMenuController menu(services, f.run, f.nav);
    menu.refresh();
    CHECK(menu.canContinue());
    menu.continueRun();
    REQUIRE(f.run.has());
    CHECK(f.run.session().currentStage() == 1);
}

TEST_CASE("MainMenuController shows a save failure left by the last run") {
    AppFixture f;
    f.startAt({});
    f.run.reportSaveFailure(app::text::kSaveFailed);
    app::MainMenuController menu(f.app, f.run, f.nav);
    menu.refresh();
    CHECK(menu.notice() == app::text::kSaveFailed);
    CHECK(menu.canContinue());
}

// ---------------- Reward / Result (UC06) ----------------

namespace {
void winAt(AppFixture& f, int stage) {
    RunSetup setup;
    setup.stage = stage;
    f.startAt(setup);
    f.run.session().recordVictory(1);
}
}  // namespace

TEST_CASE("RewardController skip keeps deck size, adds gold, completes stage") {
    AppFixture f;
    winAt(f, 1);
    app::RewardController reward(f.app, f.run, f.nav);
    REQUIRE(reward.mode() == app::RewardController::Mode::Reward);
    CHECK(reward.cardChoices().size() == reward.reward().cardChoices().size());
    const int gold = f.run.session().gold() + reward.reward().gold();
    reward.chooseCard(0);
    reward.skipCard();  // UC06 alt: completes the stage by itself
    CHECK(f.run.session().player().deckSize() == 10);
    CHECK(f.run.session().gold() == gold);
    CHECK(f.run.session().currentStage() == 2);
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});
}

TEST_CASE("RewardController choose adds exactly that card") {
    AppFixture f;
    winAt(f, 1);
    app::RewardController reward(f.app, f.run, f.nav);
    REQUIRE(reward.cardChoices().size() >= 2);
    const std::string id = reward.reward().cardChoices()[1];
    reward.chooseCard(1);
    reward.chooseCard(99);  // ignored
    CHECK(reward.chosen() == std::optional<std::size_t>(1));
    reward.confirm();
    CHECK(f.run.session().player().deckSize() == 11);
    CHECK(deckIds(f.run.session()).back() == id);
}

TEST_CASE("RewardController Elite reward adds relic") {
    AppFixture f;
    winAt(f, 6);
    app::RewardController reward(f.app, f.run, f.nav);
    REQUIRE(reward.reward().relicId());
    REQUIRE(reward.relic() != nullptr);
    CHECK(reward.relic()->id() == *reward.reward().relicId());
    const std::size_t relics = f.run.session().player().relicCount();
    reward.confirm();
    CHECK(f.run.session().player().relicCount() == relics + 1);
    CHECK(f.run.session().player().hasRelic(*reward.reward().relicId()));
}

TEST_CASE("RewardController defeat shows summary and back to menu drops the run") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 4;
    f.startAt(setup);
    f.run.session().recordDefeat(1);
    app::RewardController result(f.app, f.run, f.nav);
    REQUIRE(result.mode() == app::RewardController::Mode::Summary);
    CHECK_FALSE(result.summary().won());
    CHECK(result.summary().floorsCleared() == 3);
    CHECK(result.summary().deckTitles().size() == 10);
    result.backToMenu();
    CHECK(f.nav.calls == std::vector<Call>{{"resetTo", SceneId::MainMenu}});
    CHECK(f.run.has());  // dropped by the menu, after the Result scene is destroyed
}

// ---------------- Rest site (UC07) ----------------

TEST_CASE("RestSiteController rest then continue saves and returns to Map") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 5;
    setup.hp = 40;
    f.startAt(setup);
    app::RestSiteController rest(f.app, f.run, f.nav);
    CHECK(rest.healAmount() == 24);
    rest.continueToMap();  // nothing done yet: stays
    CHECK(f.nav.calls.empty());
    CHECK(rest.rest() == core::RestResult::Ok);
    CHECK(rest.step() == app::RestSiteController::Step::Done);
    CHECK(f.run.session().currentHp() == 64);
    CHECK(rest.outcome() == "Đã hồi 24 HP");
    CHECK(rest.rest() == core::RestResult::AlreadyActed);
    CHECK_FALSE(rest.message().empty());
    rest.continueToMap();
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});
    const auto reloaded = f.saves.load(services().runs());
    REQUIRE(reloaded);
    CHECK(reloaded->session().currentStage() == 6);
    CHECK(reloaded->session().currentHp() == 64);
}

TEST_CASE("RestSiteController smith upgrades the picked card") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 5;
    f.startAt(setup);
    app::RestSiteController rest(f.app, f.run, f.nav);
    rest.beginSmith();
    REQUIRE(rest.step() == app::RestSiteController::Step::Smithing);
    const std::size_t index = rest.upgradableIndices().front();
    const auto preview = rest.upgradePreview(index);
    REQUIRE(preview != nullptr);
    CHECK(preview->isUpgraded());
    CHECK(preview->id() == f.run.session().player().cardAt(index).id());
    CHECK_FALSE(f.run.session().player().cardAt(index).isUpgraded());  // preview leaves the deck untouched
    CHECK(rest.smith(index) == core::RestResult::Ok);
    CHECK(f.run.session().player().cardAt(index).isUpgraded());
    CHECK(rest.outcome() == "Đã nâng cấp: " + preview->title());
    CHECK(rest.upgradePreview(index) == nullptr);
    CHECK(rest.step() == app::RestSiteController::Step::Done);
}

TEST_CASE("RestSiteController smith disabled when all upgraded") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 5;
    for (auto& entry : setup.deck) entry = core::DeckEntry(entry.cardId(), true);
    f.startAt(setup);
    app::RestSiteController rest(f.app, f.run, f.nav);
    CHECK_FALSE(rest.canSmith());
    rest.beginSmith();
    CHECK(rest.step() == app::RestSiteController::Step::Choosing);
}

// ---------------- Shop / Event (UC08) ----------------

TEST_CASE("ShopController NotEnoughGold leaves gold and deck unchanged and message is \"Không đủ Vàng\"") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 7;
    setup.gold = 0;
    f.startAt(setup);
    app::ShopController shop(f.app, f.run, f.nav);
    REQUIRE(shop.offerCount() > 0);
    CHECK_FALSE(shop.offer(0).name().empty());
    std::size_t paid = 0;
    while (paid < shop.offerCount() && shop.offer(paid).price() == 0) ++paid;
    REQUIRE(paid < shop.offerCount());
    CHECK_FALSE(shop.canAfford(paid));
    CHECK(shop.buy(paid) == core::ShopResult::NotEnoughGold);
    CHECK(shop.message() == "Không đủ Vàng");
    CHECK(shop.gold() == 0);
    CHECK(f.run.session().player().deckSize() == 10);
    CHECK_FALSE(shop.offer(paid).isSold());
}

TEST_CASE("ShopController buy and leave saves the next stage") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 7;
    setup.gold = 999;
    f.startAt(setup);
    app::ShopController shop(f.app, f.run, f.nav);
    std::size_t card = 0;
    while (shop.offer(card).kind() != core::ItemKind::Card) ++card;
    CHECK(shop.canAfford(card));
    CHECK(shop.canAffordRemoval());
    CHECK(shop.buy(card) == core::ShopResult::Ok);
    CHECK(shop.message().empty());
    CHECK(shop.gold() == 999 - shop.offer(card).price());
    shop.leave();
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});
    const auto reloaded = f.saves.load(services().runs());
    REQUIRE(reloaded);
    CHECK(reloaded->session().currentStage() == 8);
    CHECK(reloaded->session().player().deckSize() == 11);
}

TEST_CASE("EventController gold choice adds 50") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 3;
    f.startAt(setup);
    app::EventController event(f.app, f.run, f.nav);
    const auto labels = event.optionLabels();
    REQUIRE(labels.size() == 2);
    std::size_t goldOption = 0;
    while (labels[goldOption].find("50") == std::string::npos) ++goldOption;
    event.continueToMap();
    CHECK(f.nav.calls.empty());  // must choose first
    CHECK(event.choose(goldOption));
    CHECK_FALSE(event.choose(goldOption));
    CHECK(f.run.session().gold() == 149);
    event.continueToMap();
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});
}

// ---------------- Settings (F1.1.3) ----------------

TEST_CASE("SettingsController clamps volume to [0,1] and round-trips settings.json") {
    AppFixture f;
    app::SettingsController settings(f.settings, f.store, f.nav);
    settings.setVolume(1.7f);
    CHECK(settings.current().masterVolume() == doctest::Approx(1.0f));
    settings.setVolume(-0.3f);
    CHECK(settings.current().masterVolume() == doctest::Approx(0.0f));
    settings.setVolume(0.25f);
    CHECK_FALSE(settings.setAnimationSpeed(3.0f));
    CHECK(settings.setAnimationSpeed(2.0f));
    settings.close();
    CHECK(f.nav.calls == std::vector<Call>{{"pop", SceneId::MainMenu}});
    const infra::GameSettings loaded = f.store.load();
    CHECK(loaded.masterVolume() == doctest::Approx(0.25f));
    CHECK(loaded.animationSpeed() == doctest::Approx(2.0f));
}

TEST_CASE("UiText status tooltips state the data-driven multipliers") {
    CHECK(app::text::weakTip(0.75) == "Yếu (Weak): gây ít hơn 25% sát thương");
    CHECK(app::text::vulnerableTip(1.5) == "Dễ tổn thương (Vulnerable): nhận thêm 50% sát thương");
    CHECK(app::text::weakTip(0.6) == "Yếu (Weak): gây ít hơn 40% sát thương");
}

// ---------------- Repeated requests before the scene is replaced ----------------
// Scene changes are applied at the end of the frame, so a screen can ask twice (key + click, double click).
// Only the stage that screen was opened for may be completed.

TEST_CASE("ShopController leave twice completes only the shop stage") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 7;
    f.startAt(setup);
    app::ShopController shop(f.app, f.run, f.nav);
    shop.leave();
    CHECK_NOTHROW(shop.leave());
    CHECK(f.run.session().currentStage() == 8);
    CHECK_FALSE(f.run.session().node(8).isCompleted());
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});
}

TEST_CASE("RestSiteController and EventController continue twice complete one stage each") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 9;
    f.startAt(setup);
    app::RestSiteController rest(f.app, f.run, f.nav);
    REQUIRE(rest.rest() == core::RestResult::Ok);
    rest.continueToMap();
    CHECK_NOTHROW(rest.continueToMap());
    CHECK(f.run.session().currentStage() == 10);
    CHECK(f.run.session().status() == core::RunStatus::InProgress);

    AppFixture g;
    setup.stage = 3;
    g.startAt(setup);
    app::EventController event(g.app, g.run, g.nav);
    REQUIRE(event.choose(0));
    event.continueToMap();
    CHECK_NOTHROW(event.continueToMap());
    CHECK(g.run.session().currentStage() == 4);
    CHECK(g.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});
}

TEST_CASE("RewardController confirm twice grants the reward once and completes one stage") {
    AppFixture f;
    winAt(f, 1);
    app::RewardController reward(f.app, f.run, f.nav);
    const int gold = f.run.session().gold() + reward.reward().gold();
    reward.chooseCard(0);
    reward.confirm();
    CHECK_NOTHROW(reward.confirm());
    CHECK_NOTHROW(reward.skipCard());
    CHECK(f.run.session().gold() == gold);
    CHECK(f.run.session().player().deckSize() == 11);
    CHECK(f.run.session().currentStage() == 2);
    CHECK(f.nav.calls == std::vector<Call>{{"replace", SceneId::Map}});
}

// ---------------- Save fidelity (spec 4.3, UC01) ----------------

TEST_CASE("Continue rebuilds the same shop stock from the saved seed") {
    AppFixture f;
    RunSetup setup;
    setup.stage = 7;
    f.startAt(setup);
    const auto stock = [&f] {
        app::ShopController shop(f.app, f.run, f.nav);
        std::vector<std::string> ids;
        for (std::size_t i = 0; i < shop.offerCount(); ++i) ids.push_back(shop.offer(i).id());
        return ids;
    };
    const std::vector<std::string> before = stock();
    REQUIRE(before.size() == 9);  // 5 cards + 2 potions + 2 relics

    app::MainMenuController menu(f.app, f.run, f.nav);  // back at the menu: the run is dropped
    menu.refresh();
    REQUIRE(menu.canContinue());
    menu.continueRun();
    CHECK(stock() == before);
}
