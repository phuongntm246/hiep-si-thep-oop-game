// Spec §4 (level design) and §5 (entities), checked on the shipped data through the real factories.
// Case names start with the spec id: S4.1, S4.2-M<stage>, S4.3, S5.1-<row>, S5.2-<row>, S5.3.

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

#include "acceptance/AcceptanceSupport.h"
#include "doctest/doctest.h"
#include "game/app/EventController.h"
#include "game/app/RestSiteController.h"
#include "game/app/RewardController.h"
#include "game/app/SceneRouting.h"
#include "game/app/ShopController.h"
#include "game/core/Combatant.h"
#include "game/app/BattleHUDView.h"
#include "game/core/IBattleState.h"
#include "game/core/ICardEffect.h"
#include "game/core/IEnemyAI.h"
#include "game/core/effects/BlockEffect.h"
#include "game/core/effects/DamageEffect.h"
#include "game/core/states/EnemyTurnState.h"
#include "game/core/states/PlayerTurnState.h"
#include "game/core/run/NodeType.h"
#include "game/core/run/StageNode.h"
#include "game/infra/data/EnemyDefinition.h"
#include "support/FakeRandom.h"

using namespace game;
using namespace game::accept;
using app::SceneId;
using core::BattlePhase;
using core::CommandResult;
using core::IntentType;
using core::NodeType;
using core::Pile;
using core::StatusType;

namespace {

const infra::EnemyDefinition& enemyDef(const char* id) { return services().content().enemy(id); }

const core::EffectSpec& moveEffect(const char* enemyId, const char* moveId, std::size_t index = 0) {
    return enemyDef(enemyId).move(moveId).effects().at(index);
}

// A deck that never hurts the enemy, so its move cycle can be watched turn after turn.
RunSetup passiveAt(int stage) { return setupAt(stage, deckOf("defend", 10)); }

}  // namespace

// ---------------------------------------------------------------- §4.1 ----------------------------------------

TEST_CASE("S4.1 sáu loại nút: bản đồ dùng đủ 6 NodeType và mỗi loại mở đúng Scene") {
    const auto bundle = makeRun();
    std::set<NodeType> used;
    for (const core::StageNode* node : bundle.session().stages()) used.insert(node->nodeType());
    CHECK(used == std::set<NodeType>{NodeType::NormalCombat, NodeType::EventTreasure, NodeType::RestSite,
                                     NodeType::Shop, NodeType::EliteCombat, NodeType::Boss});

    CHECK(app::sceneForNode(NodeType::NormalCombat) == SceneId::Battle);
    CHECK(app::sceneForNode(NodeType::EliteCombat) == SceneId::Battle);
    CHECK(app::sceneForNode(NodeType::Boss) == SceneId::Battle);
    CHECK(app::sceneForNode(NodeType::EventTreasure) == SceneId::Event);
    CHECK(app::sceneForNode(NodeType::RestSite) == SceneId::RestSite);
    CHECK(app::sceneForNode(NodeType::Shop) == SceneId::Shop);

    CHECK(core::isCombat(NodeType::NormalCombat));
    CHECK(core::isCombat(NodeType::EliteCombat));
    CHECK(core::isCombat(NodeType::Boss));
    CHECK_FALSE(core::isCombat(NodeType::EventTreasure));
    CHECK_FALSE(core::isCombat(NodeType::RestSite));
    CHECK_FALSE(core::isCombat(NodeType::Shop));
}

TEST_CASE("S4.1 quái thường 1-2 con - Elite chắc chắn rơi 1 Relic kèm thẻ hiếm - Boss có 2 pha") {
    const auto bundle = makeRun();
    for (const core::StageNode* node : bundle.session().stages()) {
        if (node->nodeType() != NodeType::NormalCombat) continue;
        CAPTURE(node->stageIndex());
        CHECK(node->enemyIds().size() >= 1);
        CHECK(node->enemyIds().size() <= 2);
    }
    const core::RewardRule& elite = config().reward(NodeType::EliteCombat);
    CHECK(elite.relic());
    CHECK(elite.guaranteedRare() >= 1);
    CHECK(elite.gold().min() > config().reward(NodeType::NormalCombat).gold().max());
    CHECK_FALSE(config().reward(NodeType::NormalCombat).relic());
    CHECK(enemyDef("dark_lord").ai().type() == "phased");
    CHECK(enemyDef("dark_lord").ai().phases().size() == 2);
}

// ---------------------------------------------------------------- §4.2 ----------------------------------------

TEST_CASE("S4.2 mười màn: đúng thứ tự loại nút - kẻ địch - HP theo bảng đặc tả") {
    struct Row {
        NodeType type;
        std::vector<std::string> enemies;
        int enemyHp;
    };
    const std::vector<Row> table{
        {NodeType::NormalCombat, {"slime_small"}, 30},
        {NodeType::NormalCombat, {"cultist"}, 40},
        {NodeType::EventTreasure, {}, 0},
        {NodeType::NormalCombat, {"goblin_scout", "goblin_scout"}, 22},
        {NodeType::RestSite, {}, 0},
        {NodeType::EliteCombat, {"dark_knight"}, 75},
        {NodeType::Shop, {}, 0},
        {NodeType::NormalCombat, {"poison_mage"}, 65},
        {NodeType::RestSite, {}, 0},
        {NodeType::Boss, {"dark_lord"}, 150},
    };
    const auto bundle = makeRun();
    const core::RunSession& session = bundle.session();
    REQUIRE(session.stageCount() == 10);
    REQUIRE(services().content().stageCount() == 10);
    for (int stage = 1; stage <= 10; ++stage) {
        CAPTURE(stage);
        const Row& row = table[static_cast<std::size_t>(stage - 1)];
        const core::StageNode& node = session.node(stage);
        CHECK(node.stageIndex() == stage);
        CHECK(node.nodeType() == row.type);
        CHECK(node.enemyIds() == row.enemies);
        CHECK_FALSE(node.title().empty());
        for (const std::string& id : row.enemies) CHECK(services().content().enemy(id).maxHp() == row.enemyHp);
    }
    CHECK(enemyDef("dark_knight").tier() == infra::EnemyTier::Elite);
    CHECK(enemyDef("dark_lord").tier() == infra::EnemyTier::Boss);
}

TEST_CASE("S4.2 mỗi màn chiến đấu dựng đúng số quái với HP đầy và chưa có Giáp") {
    const std::map<int, std::vector<int>> expected{{1, {30}}, {2, {40}}, {4, {22, 22}}, {6, {75}}, {8, {65}}, {10, {150}}};
    for (const auto& [stage, hps] : expected) {
        CAPTURE(stage);
        StageBattle b(setupAt(stage));
        REQUIRE(b.engine().enemyCount() == hps.size());
        for (std::size_t i = 0; i < hps.size(); ++i) {
            CHECK(b.enemy(i).maxHp() == hps[i]);
            CHECK(b.enemy(i).currentHp() == hps[i]);
            CHECK(b.enemy(i).block() == 0);
            CHECK(b.enemy(i).strength() == 0);
        }
        CHECK(b.engine().phase() == BattlePhase::PlayerTurn);
    }
}

TEST_CASE("S4.2-M1 Slime Nhỏ luân phiên: đánh 6 sát thương rồi tạo 5 Giáp") {
    StageBattle b(passiveAt(1));
    for (int round = 0; round < 3; ++round) {
        CAPTURE(round);
        CHECK(b.enemy().nextIntent().type() == IntentType::Attack);
        CHECK(b.engine().previewIntentDamage(0) == 6);
        CHECK(b.hpLostOverEnemyTurn() == 6);
        CHECK(b.enemy().block() == 0);

        CHECK(b.enemy().nextIntent().type() == IntentType::Defend);
        CHECK(b.enemy().nextIntent().block() == 5);
        CHECK(b.hpLostOverEnemyTurn() == 0);
        CHECK(b.enemy().block() == 5);  // kept through the player's turn, cleared when the Slime acts again
    }
    CHECK(b.player().currentHp() == 80 - 3 * 6);
}

TEST_CASE("S4.2-M2 Cultist: lượt đầu buff +2 Strength rồi đánh 7 - 9 - 11") {
    StageBattle b(passiveAt(2));
    CHECK(b.enemy().nextIntent().type() == IntentType::Buff);
    CHECK(b.hpLostOverEnemyTurn() == 0);
    CHECK(b.enemy().strength() == 2);

    int strength = 2;
    for (const int expected : {7, 9, 11, 13}) {
        CAPTURE(expected);
        CHECK(b.enemy().nextIntent().hasAttack());
        CHECK(b.enemy().nextIntent().baseDamage() == 5);
        CHECK(b.engine().previewIntentDamage(0) == expected);  // 5 + Strength
        CHECK(b.hpLostOverEnemyTurn() == expected);
        strength += 2;
        CHECK(b.enemy().strength() == strength);
    }
}

TEST_CASE("S4.2-M4 hai Goblin Trinh Sát: mỗi lượt đánh 2x3 hoặc gây Weak - không lặp quá 2 lần") {
    bool sawStab = false;
    bool sawTrick = false;
    for (std::uint32_t seed = 1; seed <= 12; ++seed) {
        CAPTURE(seed);
        RunSetup setup = passiveAt(4);
        setup.seed = seed;
        StageBattle b(setup);
        REQUIRE(b.engine().enemyCount() == 2);
        std::vector<std::vector<IntentType>> history(2);
        for (int turn = 0; turn < 6 && !b.engine().outcome(); ++turn) {
            CAPTURE(turn);
            int expectedLoss = 0;
            int weakGained = 0;
            for (std::size_t i = 0; i < 2; ++i) {
                const core::Intent& intent = b.enemy(i).nextIntent();
                history[i].push_back(intent.type());
                if (intent.type() == IntentType::Attack) {
                    sawStab = true;
                    CHECK(intent.baseDamage() == 3);
                    CHECK(intent.hits() == 2);
                    expectedLoss += 2 * 3;
                } else {
                    sawTrick = true;
                    REQUIRE(intent.type() == IntentType::Debuff);
                    REQUIRE(intent.statuses().size() == 1);
                    CHECK(intent.statuses()[0].type() == StatusType::Weak);
                    CHECK(intent.statuses()[0].stacks() == 1);
                    CHECK_FALSE(intent.statuses()[0].onSelf());
                    ++weakGained;
                }
            }
            const int weakBefore = stacksOf(b.player(), StatusType::Weak);
            CHECK(b.hpLostOverEnemyTurn() == expectedLoss);
            // The player's own Weak ticks once at the end of the player's turn, then the Goblins add theirs.
            CHECK(stacksOf(b.player(), StatusType::Weak) == std::max(0, weakBefore - 1) + weakGained);
        }
        for (const auto& moves : history)
            for (std::size_t i = 2; i < moves.size(); ++i)
                CHECK_FALSE((moves[i] == moves[i - 1] && moves[i] == moves[i - 2]));
    }
    CHECK(sawStab);
    CHECK(sawTrick);
}

TEST_CASE("S4.2-M6 Hiệp Sĩ Hắc Ám luân phiên: đánh mạnh 12 rồi tạo 12 Giáp") {
    StageBattle b(passiveAt(6));
    for (int round = 0; round < 3; ++round) {
        CAPTURE(round);
        CHECK(b.enemy().nextIntent().type() == IntentType::Attack);
        CHECK(b.engine().previewIntentDamage(0) == 12);
        CHECK(b.hpLostOverEnemyTurn() == 12);
        CHECK(b.enemy().block() == 0);

        CHECK(b.enemy().nextIntent().type() == IntentType::Defend);
        CHECK(b.enemy().nextIntent().block() == 12);
        CHECK(b.hpLostOverEnemyTurn() == 0);
        CHECK(b.enemy().block() == 12);
    }
}

TEST_CASE("S4.2-M8 Pháp Sư Độc Dược: gây Weak 2 + Vulnerable 2 rồi bắn 8 (12 khi đang Vulnerable)") {
    StageBattle b(passiveAt(8));
    for (int round = 0; round < 2; ++round) {
        CAPTURE(round);
        CHECK(b.enemy().nextIntent().type() == IntentType::Debuff);
        CHECK(b.hpLostOverEnemyTurn() == 0);
        CHECK(stacksOf(b.player(), StatusType::Weak) == 2);
        CHECK(stacksOf(b.player(), StatusType::Vulnerable) == 2);

        CHECK(b.enemy().nextIntent().type() == IntentType::Attack);
        CHECK(b.enemy().nextIntent().baseDamage() == 8);
        CHECK(b.hpLostOverEnemyTurn() == 12);  // 8 x 1.5: one Vulnerable stack is still on the player
        CHECK(stacksOf(b.player(), StatusType::Vulnerable) == 1);

        CHECK(b.hpLostOverEnemyTurn() == 8);  // both debuffs ran out at the end of the player's turn
        CHECK(stacksOf(b.player(), StatusType::Weak) == 0);
        CHECK(stacksOf(b.player(), StatusType::Vulnerable) == 0);
    }
}

TEST_CASE("S4.2-M10 Chúa Tể Hắc Ám pha 1: đánh 14 rồi tạo 15 Giáp - còn trên 75 HP thì không đổi pha") {
    StageBattle b(passiveAt(10));
    CHECK(b.enemy().maxHp() == 150);
    for (int round = 0; round < 2; ++round) {
        CAPTURE(round);
        CHECK(b.engine().previewIntentDamage(0) == 14);
        CHECK(b.hpLostOverEnemyTurn() == 14);
        CHECK(b.enemy().nextIntent().type() == IntentType::Defend);
        CHECK(b.hpLostOverEnemyTurn() == 0);
        CHECK(b.enemy().block() == 15);
    }
    CHECK(b.enemy().strength() == 0);
    CHECK(b.observer.count("Phase:" + b.enemy().name() + ":2") == 0);
}

TEST_CASE("S4.2-M10 Chúa Tể Hắc Ám pha 2: HP <= 75 thì +4 Strength và mỗi đòn 24 (20 + 4)") {
    StageBattle b(setupAt(10, jabDeck()));  // 5 jabs x 6 = 30 damage per turn at no cost
    const std::string phase2 = "Phase:" + b.enemy().name() + ":2";

    CHECK(b.playCards(5) == 5);
    CHECK(b.enemy().currentHp() == 120);
    CHECK(b.hpLostOverEnemyTurn() == 14);
    CHECK(b.playCards(5) == 5);
    CHECK(b.enemy().currentHp() == 90);
    CHECK(b.hpLostOverEnemyTurn() == 0);  // Tường Bóng Tối
    CHECK(b.enemy().block() == 15);
    CHECK(b.observer.count(phase2) == 0);

    CHECK(b.playCards(5) == 5);  // 30 - 15 Block: exactly 75 HP left
    CHECK(b.enemy().currentHp() == 75);
    CHECK(b.enemy().strength() == 0);  // the phase changes on the Boss's own turn, not on the hit
    CHECK(b.hpLostOverEnemyTurn() == 24);
    CHECK(b.observer.count(phase2) == 1);
    CHECK(b.enemy().strength() == 4);

    CHECK(b.engine().previewIntentDamage(0) == 24);
    CHECK(b.enemy().nextIntent().baseDamage() == 20);
    CHECK(b.hpLostOverEnemyTurn() == 24);
    CHECK(b.enemy().nextIntent().type() == IntentType::Defend);  // phase 2 loop: Cuồng Nộ, Cuồng Nộ, Tường Bóng Tối
    CHECK(b.hpLostOverEnemyTurn() == 0);
    CHECK(b.enemy().block() == 15);
    CHECK(b.enemy().strength() == 4);  // permanent
    CHECK(b.observer.count(phase2) == 1);  // the change happens once
}

TEST_CASE("S4.2-M3 Rương Kho Báu Cổ: 1 Relic nhóm khởi đầu (đã lộ diện) hoặc 50 Vàng") {
    for (std::uint32_t seed = 1; seed <= 20; ++seed) {
        CAPTURE(seed);
        AppFixture f;
        RunSetup setup = setupAt(3);
        setup.seed = seed;
        f.startAt(setup);
        app::EventController event(f.app, f.run, f.nav);
        CHECK(event.title() == "Rương Kho Báu Cổ");
        const std::vector<std::string> labels = event.optionLabels();
        REQUIRE(labels.size() == 2);
        CHECK(labels[1] == "Nhận 50 Vàng");
        // The relic is named before the choice and belongs to the starter tier.
        bool starterNamed = false;
        for (const core::RelicDefinition* relic : services().content().relics())
            if (relic->tier() == core::RelicTier::Starter && labels[0] == "Nhận Di vật: " + relic->name())
                starterNamed = true;
        CHECK_MESSAGE(starterNamed, labels[0]);
        CHECK_FALSE(event.optionDescriptions()[0].empty());
    }
}

TEST_CASE("S4.2-M3 Relic của rương thay đổi theo seed và đủ cả 3 Relic khởi đầu") {
    std::set<std::string> seen;
    for (std::uint32_t seed = 1; seed <= 60; ++seed) {
        AppFixture f;
        RunSetup setup = setupAt(3);
        setup.seed = seed;
        f.startAt(setup);
        app::EventController event(f.app, f.run, f.nav);
        seen.insert(event.optionLabels().at(0));
    }
    CHECK(seen.size() == 3);
}

TEST_CASE("S4.2-M5 và M9 Lửa trại: hồi 30% HP hoặc nâng cấp 1 lá bài") {
    for (const int stage : {5, 9}) {
        CAPTURE(stage);
        AppFixture f;
        RunSetup setup = setupAt(stage);
        setup.hp = 40;
        f.startAt(setup);
        app::RestSiteController rest(f.app, f.run, f.nav);
        CHECK(rest.healAmount() == 24);  // 30% of 80
        CHECK(rest.canSmith());
        CHECK(rest.upgradableIndices().size() == 10);
    }
    CHECK(config().restHealPercent() == 30);
}

TEST_CASE("S4.2-M7 Thương nhân: bán 5 thẻ bài + 2 bình thuốc + 2 Relic và dịch vụ xóa bài") {
    for (std::uint32_t seed = 1; seed <= 20; ++seed) {
        CAPTURE(seed);
        AppFixture f;
        RunSetup setup = setupAt(7);
        setup.seed = seed;
        f.startAt(setup);
        app::ShopController shop(f.app, f.run, f.nav);
        std::map<core::ItemKind, int> counts;
        std::set<std::string> ids;
        for (std::size_t i = 0; i < shop.offerCount(); ++i) {
            const core::ShopOffer& offer = shop.offer(i);
            ++counts[offer.kind()];
            ids.insert(offer.id());
            CHECK(offer.price() > 0);
            CHECK_FALSE(offer.isSold());
            CHECK_FALSE(offer.name().empty());
            if (offer.kind() == core::ItemKind::Card)
                CHECK(services().content().card(offer.id()).rarity() != core::Rarity::Basic);
            if (offer.kind() == core::ItemKind::Relic)
                CHECK(services().content().relic(offer.id()).tier() != core::RelicTier::Starter);
        }
        CHECK(counts[core::ItemKind::Card] == 5);
        CHECK(counts[core::ItemKind::Potion] == 2);
        CHECK(counts[core::ItemKind::Relic] == 2);
        CHECK(ids.size() == shop.offerCount());  // no item is on the shelf twice
        CHECK(shop.removalAvailable());
        CHECK(shop.removalPrice() == config().shop().removalPrice());
    }
}

// ---------------------------------------------------------------- §4.3 ----------------------------------------

TEST_CASE("S4.3 màn chiến đấu: phải hạ toàn bộ kẻ địch VÀ nhận thưởng xong mới mở màn kế") {
    AppBattle b(setupAt(4, jabDeck()));
    core::RunSession& session = b.session();
    CHECK_THROWS_AS(session.completeCurrentStage(), std::logic_error);  // no victory yet
    CHECK(session.currentStage() == 4);

    REQUIRE(b.fightToEnd() == core::BattleOutcome::Victory);
    for (std::size_t i = 0; i < b.engine().enemyCount(); ++i) CHECK(b.engine().enemy(i).currentHp() == 0);
    b.finish();
    CHECK(session.victoryRecorded());
    CHECK(session.currentStage() == 4);  // the reward is still pending
    CHECK_FALSE(session.node(4).isCompleted());
    CHECK(session.canEnter(5) == core::EnterResult::Locked);

    app::RewardController reward(b.fx.app, b.fx.run, b.fx.nav);
    reward.confirm();
    CHECK(session.node(4).isCompleted());
    CHECK(session.currentStage() == 5);
    CHECK(session.canEnter(5) == core::EnterResult::Ok);
}

TEST_CASE("S4.3 màn phi chiến đấu: hoàn tất lựa chọn rồi bấm Tiếp tục mới sang màn kế") {
    SUBCASE("Kho báu: chưa chọn thì Tiếp tục không có tác dụng") {
        AppFixture f;
        f.startAt(setupAt(3));
        app::EventController event(f.app, f.run, f.nav);
        event.continueToMap();
        CHECK(f.run.session().currentStage() == 3);
        CHECK(f.nav.calls.empty());
        REQUIRE(event.choose(1));
        CHECK(f.run.session().currentStage() == 3);  // choosing alone does not leave the node
        event.continueToMap();
        CHECK(f.run.session().currentStage() == 4);
        CHECK(f.run.session().node(3).isCompleted());
    }
    SUBCASE("Trạm nghỉ: chưa hành động thì Tiếp tục không có tác dụng") {
        AppFixture f;
        f.startAt(setupAt(5));
        app::RestSiteController rest(f.app, f.run, f.nav);
        rest.continueToMap();
        CHECK(f.run.session().currentStage() == 5);
        CHECK(f.nav.calls.empty());
        REQUIRE(rest.rest() == core::RestResult::Ok);
        CHECK(f.run.session().currentStage() == 5);
        rest.continueToMap();
        CHECK(f.run.session().currentStage() == 6);
    }
    SUBCASE("Cửa hàng: Rời cửa hàng sang màn kế") {
        AppFixture f;
        f.startAt(setupAt(7));
        app::ShopController shop(f.app, f.run, f.nav);
        shop.leave();
        CHECK(f.run.session().currentStage() == 8);
        CHECK(f.run.session().node(7).isCompleted());
    }
}

TEST_CASE("S4.3 Auto-Save: save.json ghi CurrentStage - CurrentHP - Gold - MasterDeck đúng lúc chuyển màn") {
    AppFixture f;
    RunSetup setup = setupAt(5);
    setup.hp = 37;
    setup.gold = 123;
    setup.deck.emplace_back("bludgeon", true);
    f.startAt(setup);
    app::RestSiteController rest(f.app, f.run, f.nav);
    REQUIRE(rest.rest() == core::RestResult::Ok);
    CHECK(f.saves.readSnapshot()->currentStage() == 5);  // nothing is written before the transition
    CHECK(f.saves.readSnapshot()->currentHp() == 37);
    rest.continueToMap();

    const auto saved = f.saves.readSnapshot();
    REQUIRE(saved);
    CHECK(saved->currentStage() == 6);
    CHECK(saved->currentHp() == 37 + 24);
    CHECK(saved->maxHp() == 80);
    CHECK(saved->gold() == 123);
    REQUIRE(saved->deck().size() == 11);
    for (std::size_t i = 0; i < saved->deck().size(); ++i) {
        CHECK(saved->deck()[i].cardId() == setup.deck[i].cardId());
        CHECK(saved->deck()[i].upgraded() == setup.deck[i].upgraded());
    }
    const std::string text = readFile(f.saves.file());
    for (const char* key : {"\"currentStage\"", "\"currentHp\"", "\"gold\"", "\"masterDeck\""})
        CHECK_MESSAGE(text.find(key) != std::string::npos, key);
    CHECK(f.saves.file().filename() == "save.json");
}

// ---------------------------------------------------------------- §5.1 ----------------------------------------

TEST_CASE("S5.1-01 Player Hiệp Sĩ Thép: MaxHP 80 - MaxEnergy 3 - Gold 99 - Block 0 - Strength 0 - 5 Strike 4 Defend 1 Bash") {
    const auto bundle = services().runs().newRun(2024);
    const core::Player& player = bundle.session().player();
    CHECK(player.name() == "Hiệp Sĩ Thép");
    CHECK(player.maxHp() == 80);
    CHECK(player.currentHp() == 80);
    CHECK(player.maxEnergy() == 3);
    CHECK(player.gold() == 99);
    CHECK(player.block() == 0);
    CHECK(player.strength() == 0);
    CHECK(player.deckSize() == 10);
    CHECK(countCard(player, "strike") == 5);
    CHECK(countCard(player, "defend") == 4);
    CHECK(countCard(player, "bash") == 1);
    CHECK(player.relicCount() == 0);
    CHECK(player.potionSlots() == 3);
    CHECK(potionIds(player) == std::vector<std::string>{"health_potion"});  // approved: the run starts with 1 Bình Máu
}

TEST_CASE("S5.1-02 Slime Nhỏ: MaxHP 30 - BaseDamage 6 - Giáp 5") {
    const infra::EnemyDefinition& slime = enemyDef("slime_small");
    CHECK(slime.name() == "Slime Nhỏ");
    CHECK(slime.maxHp() == 30);
    CHECK(slime.tier() == infra::EnemyTier::Normal);
    CHECK(moveEffect("slime_small", "tackle").type() == "damage");
    CHECK(moveEffect("slime_small", "tackle").value() == 6);
    CHECK(moveEffect("slime_small", "harden").type() == "block");
    CHECK(moveEffect("slime_small", "harden").value() == 5);
}

TEST_CASE("S5.1-03 Cultist: MaxHP 40 - BaseDamage 5 - Strength 0 - buff +2") {
    const infra::EnemyDefinition& cultist = enemyDef("cultist");
    CHECK(cultist.name() == "Cultist");
    CHECK(cultist.maxHp() == 40);
    CHECK(moveEffect("cultist", "ritual").type() == "strength");
    CHECK(moveEffect("cultist", "ritual").value() == 2);
    CHECK(moveEffect("cultist", "dark_strike").type() == "damage");
    CHECK(moveEffect("cultist", "dark_strike").value() == 5);
    CHECK(cultist.ai().opening() == std::vector<std::string>{"ritual"});
    core::Random rng(1);
    CHECK(services().enemies().create("cultist", rng)->strength() == 0);
}

TEST_CASE("S5.1-04 Goblin Trinh Sát: MaxHP 22 - BaseDamage 3 x2 đòn - Weak giảm 25% sát thương") {
    const infra::EnemyDefinition& goblin = enemyDef("goblin_scout");
    CHECK(goblin.name() == "Goblin Trinh Sát");
    CHECK(goblin.maxHp() == 22);
    CHECK(moveEffect("goblin_scout", "double_stab").type() == "damage");
    CHECK(moveEffect("goblin_scout", "double_stab").value() == 3);
    CHECK(moveEffect("goblin_scout", "double_stab").times() == 2);
    CHECK(moveEffect("goblin_scout", "dirty_trick").type() == "weak");
    CHECK(config().combat().weakMultiplier() == doctest::Approx(0.75));
    CHECK(services().content().stage(4).enemyIds().size() == 2);  // appears as a pair
}

TEST_CASE("S5.1-05 Pháp Sư Độc Dược: MaxHP 65 - BaseDamage 8 - DebuffStacks 2 - Vulnerable +50%") {
    const infra::EnemyDefinition& mage = enemyDef("poison_mage");
    CHECK(mage.name() == "Pháp Sư Độc Dược");
    CHECK(mage.maxHp() == 65);
    CHECK(moveEffect("poison_mage", "poison_bolt").value() == 8);
    CHECK(moveEffect("poison_mage", "toxic_hex", 0).type() == "weak");
    CHECK(moveEffect("poison_mage", "toxic_hex", 0).value() == 2);
    CHECK(moveEffect("poison_mage", "toxic_hex", 1).type() == "vulnerable");
    CHECK(moveEffect("poison_mage", "toxic_hex", 1).value() == 2);
    CHECK(config().combat().vulnerableMultiplier() == doctest::Approx(1.5));
}

TEST_CASE("S5.1-06 Hiệp Sĩ Hắc Ám: MaxHP 75 - BaseDamage 12 - BaseBlock 12 - Elite") {
    const infra::EnemyDefinition& knight = enemyDef("dark_knight");
    CHECK(knight.name() == "Hiệp Sĩ Hắc Ám");
    CHECK(knight.maxHp() == 75);
    CHECK(knight.tier() == infra::EnemyTier::Elite);
    CHECK(moveEffect("dark_knight", "heavy_slash").value() == 12);
    CHECK(moveEffect("dark_knight", "iron_guard").type() == "block");
    CHECK(moveEffect("dark_knight", "iron_guard").value() == 12);
}

TEST_CASE("S5.1-07 Chúa Tể Hắc Ám: MaxHP 150 - pha 1 đánh 14 / 15 Giáp - ngưỡng 75 - pha 2 +4 Strength đánh 20") {
    const infra::EnemyDefinition& boss = enemyDef("dark_lord");
    CHECK(boss.name() == "Chúa Tể Hắc Ám");
    CHECK(boss.maxHp() == 150);
    CHECK(boss.tier() == infra::EnemyTier::Boss);
    CHECK(moveEffect("dark_lord", "dark_blade").value() == 14);
    CHECK(moveEffect("dark_lord", "shadow_wall").value() == 15);
    CHECK(moveEffect("dark_lord", "cataclysm").value() == 20);
    CHECK(boss.ai().thresholdHp() == std::optional<int>(75));
    REQUIRE(boss.ai().onEnter().size() == 1);
    CHECK(boss.ai().onEnter()[0].type() == "strength");
    CHECK(boss.ai().onEnter()[0].value() == 4);
}

TEST_CASE("S5.1-08 Card: Id - Title - Cost 0..2 - 3 loại - Rarity - IsUpgraded - Effects[] và các lá nêu trong đặc tả") {
    const auto cards = services().content().cards();
    REQUIRE(cards.size() >= 10);
    std::set<core::CardType> types;
    std::set<std::string> ids;
    for (const core::CardDefinition* def : cards) {
        CAPTURE(def->id());
        CHECK(ids.insert(def->id()).second);
        CHECK_FALSE(def->title().empty());
        for (const core::CardVersionDefinition* version : {&def->base(), &def->upgraded()}) {
            CHECK(version->cost() >= 0);
            CHECK(version->cost() <= 2);
            CHECK_FALSE(version->effects().empty());
            CHECK_FALSE(version->description().empty());
        }
        types.insert(def->type());

        const auto plain = services().cards().createCard(def->id(), false);
        const auto plus = services().cards().createCard(def->id(), true);
        CHECK(plain->id() == def->id());
        CHECK(plain->title() == def->title());
        CHECK(plain->cost() == def->base().cost());
        CHECK(plain->type() == def->type());
        CHECK(plain->rarity() == def->rarity());
        CHECK_FALSE(plain->isUpgraded());
        CHECK(plain->canUpgrade());
        CHECK(plus->isUpgraded());
        CHECK(plus->title() == def->title() + "+");
        CHECK(plus->cost() == def->upgraded().cost());
        CHECK_FALSE(plus->canUpgrade());
        CHECK_FALSE(plus->upgrade());  // a card is upgraded at most once
    }
    CHECK(types == std::set<core::CardType>{core::CardType::Attack, core::CardType::Skill, core::CardType::Power});

    const core::IContentCatalog& catalog = services().content();
    for (const char* id : {"strike", "defend", "bash", "iron_wave", "blood_drain"}) CHECK(catalog.hasCard(id));
    CHECK(catalog.card("blood_drain").title() == "Hút Máu");
    CHECK(catalog.card("strike").base().effects()[0].value() == 6);
    CHECK(catalog.card("defend").base().effects()[0].value() == 5);
    CHECK(catalog.card("bash").base().cost() == 2);
    CHECK(catalog.card("bash").base().effects()[0].value() == 8);
    CHECK(catalog.card("bash").base().effects()[1].type() == "vulnerable");
    CHECK(config().maxCardCost() == 2);
}

TEST_CASE("S5.1-09 Relic: Id - Name - TriggerCondition - EffectValue (Máu Quỷ hồi 6 sau trận thắng - Bùa Sức Mạnh +1 đầu trận)") {
    const core::IContentCatalog& catalog = services().content();
    for (const core::RelicDefinition* relic : catalog.relics()) {
        CAPTURE(relic->id());
        CHECK_FALSE(relic->name().empty());
        CHECK_FALSE(relic->description().empty());
        CHECK(relic->effectValue() > 0);
        CHECK(services().relics().createRelic(relic->id())->trigger() == relic->trigger());
    }
    CHECK(catalog.relic("demon_blood").name() == "Máu Quỷ");
    CHECK(catalog.relic("demon_blood").trigger() == core::RelicTrigger::OnBattleWon);
    CHECK(catalog.relic("demon_blood").effectValue() == 6);
    CHECK(catalog.relic("strength_charm").name() == "Bùa Sức Mạnh");
    CHECK(catalog.relic("strength_charm").trigger() == core::RelicTrigger::OnBattleStart);
    CHECK(catalog.relic("strength_charm").effectValue() == 1);

    RunSetup setup = setupAt(1, deckOf("strike", 10));
    setup.relics = {"strength_charm"};
    StageBattle b(setup);
    CHECK(b.player().strength() == 1);
    REQUIRE(b.play(0, 0) == CommandResult::Ok);
    CHECK(b.enemy().currentHp() == 30 - 7);  // Strike 6 + 1 Strength
    CHECK(b.hpLostOverEnemyTurn() == 6);
    CHECK(b.player().strength() == 1);  // passive for the whole battle, granted once
}

TEST_CASE("S5.1-10 Potion: Id - Name - TargetType - EffectValue (Bình Máu hồi 20 - Bình Năng Lượng +2)") {
    const core::IContentCatalog& catalog = services().content();
    for (const core::PotionDefinition* potion : catalog.potions()) {
        CAPTURE(potion->id());
        CHECK_FALSE(potion->name().empty());
        CHECK(potion->effectValue() > 0);
        CHECK(services().potions().createPotion(potion->id())->targeting() == potion->targeting());
    }
    CHECK(catalog.potion("health_potion").name() == "Bình Máu");
    CHECK(catalog.potion("health_potion").effects()[0].type() == "heal");
    CHECK(catalog.potion("health_potion").effectValue() == 20);
    CHECK(catalog.potion("health_potion").targeting() == core::Targeting::Self);
    CHECK(catalog.potion("energy_potion").name() == "Bình Năng Lượng");
    CHECK(catalog.potion("energy_potion").effects()[0].type() == "energy");
    CHECK(catalog.potion("energy_potion").effectValue() == 2);
    CHECK(catalog.potion("fire_potion").targeting() == core::Targeting::SingleEnemy);
}

// ---------------------------------------------------------------- §5.2 ----------------------------------------

TEST_CASE("S5.2-11 Combatant: lớp trừu tượng chung của Player và Enemy - trừ Giáp trước Máu") {
    CHECK(std::is_abstract<core::Combatant>::value);
    CHECK(std::is_base_of<core::Combatant, core::Player>::value);
    CHECK(std::is_base_of<core::Combatant, core::Enemy>::value);
    CHECK(std::has_virtual_destructor<core::Combatant>::value);

    core::Random rng(1);
    const auto enemy = services().enemies().create("dark_knight", rng);
    auto bundle = makeRun();
    for (core::Combatant* who : {static_cast<core::Combatant*>(enemy.get()),
                                 static_cast<core::Combatant*>(&bundle.session().player())}) {
        CAPTURE(who->name());
        const int hp = who->currentHp();
        who->addBlock(10);
        core::DamageResult hit = who->takeDamage(4);
        CHECK(hit.blocked() == 4);
        CHECK(hit.hpLost() == 0);
        CHECK(who->block() == 6);
        CHECK(who->currentHp() == hp);
        hit = who->takeDamage(9);  // 6 absorbed, 3 through
        CHECK(hit.blocked() == 6);
        CHECK(hit.hpLost() == 3);
        CHECK(who->block() == 0);
        CHECK(who->currentHp() == hp - 3);
        CHECK(who->takeDamage(-5).hpLost() == 0);
        CHECK(who->currentHp() == hp - 3);
    }
}

TEST_CASE("S5.2-12 StatusEffect: Strength / Weak / Vulnerable tính hệ số và tự giảm lượt khi hết lượt của chủ") {
    const core::CombatRules& rules = config().combat();
    const auto strength = core::makeStatus(StatusType::Strength, 3, rules);
    const auto weak = core::makeStatus(StatusType::Weak, 2, rules);
    const auto vulnerable = core::makeStatus(StatusType::Vulnerable, 2, rules);
    CHECK(strength->flatDamageBonus() == 3);
    CHECK(strength->outgoingMultiplier() == doctest::Approx(1.0));
    CHECK(weak->outgoingMultiplier() == doctest::Approx(0.75));
    CHECK(weak->incomingMultiplier() == doctest::Approx(1.0));
    CHECK(vulnerable->incomingMultiplier() == doctest::Approx(1.5));
    CHECK(vulnerable->outgoingMultiplier() == doctest::Approx(1.0));
    CHECK_FALSE(strength->decaysAtEndOfTurn());
    CHECK(weak->decaysAtEndOfTurn());
    CHECK(vulnerable->decaysAtEndOfTurn());

    core::Random rng(1);
    const auto enemy = services().enemies().create("slime_small", rng);
    enemy->applyStatus(core::makeStatus(StatusType::Strength, 3, rules));
    enemy->applyStatus(core::makeStatus(StatusType::Weak, 2, rules));
    enemy->applyStatus(core::makeStatus(StatusType::Vulnerable, 1, rules));
    enemy->applyStatus(core::makeStatus(StatusType::Weak, 1, rules));  // same type: stacks add up
    CHECK(stacksOf(*enemy, StatusType::Weak) == 3);
    CHECK(enemy->statuses().size() == 3);
    enemy->tickStatusesEndOfTurn();
    CHECK(stacksOf(*enemy, StatusType::Strength) == 3);
    CHECK(stacksOf(*enemy, StatusType::Weak) == 2);
    CHECK(enemy->findStatus(StatusType::Vulnerable) == nullptr);  // expired statuses are removed, never kept at 0
    enemy->tickStatusesEndOfTurn();
    enemy->tickStatusesEndOfTurn();
    CHECK(enemy->statuses().size() == 1);
}

TEST_CASE("S5.2-13 CombatEngine: TurnCount và 4 trạng thái PlayerTurn - EnemyTurn - Victory - Defeat") {
    StageBattle idle(setupAt(1), false);
    CHECK(idle.engine().phase() == BattlePhase::NotStarted);
    CHECK(idle.engine().turnCount() == 0);
    CHECK(idle.endTurn() == CommandResult::NotPlayerTurn);

    StageBattle b(setupAt(1, jabDeck()));
    std::vector<BattlePhase> seen;
    b.observer.hook = [&](const std::string&) {
        if (seen.empty() || seen.back() != b.engine().phase()) seen.push_back(b.engine().phase());
    };
    CHECK(b.engine().phase() == BattlePhase::PlayerTurn);
    CHECK(b.engine().turnCount() == 1);
    REQUIRE(b.endTurn() == CommandResult::Ok);
    CHECK(b.engine().turnCount() == 2);
    CHECK(b.observer.has("TurnStarted:Enemy:1"));
    CHECK(b.observer.has("TurnStarted:Player:2"));
    CHECK(b.fightToEnd() == core::BattleOutcome::Victory);
    CHECK(b.engine().phase() == BattlePhase::Victory);
    CHECK(seen == std::vector<BattlePhase>{BattlePhase::PlayerTurn, BattlePhase::EnemyTurn, BattlePhase::PlayerTurn,
                                           BattlePhase::Victory});

    RunSetup weak = setupAt(10, deckOf("defend", 10));
    weak.hp = 5;
    weak.potions.clear();
    StageBattle lost(weak);
    REQUIRE(lost.endTurn() == CommandResult::Ok);
    CHECK(lost.engine().phase() == BattlePhase::Defeat);
    CHECK(lost.engine().outcome() == std::optional<core::BattleOutcome>(core::BattleOutcome::Defeat));
    CHECK(std::is_abstract<core::IBattleState>::value);
}

TEST_CASE("S5.2-14 DeckManager: MasterDeck - DrawPile - Hand (tối đa 10) - DiscardPile - ExhaustPile và xào Fisher-Yates") {
    RunSetup setup = setupAt(1, deckOf("strike", 8));
    setup.deck.emplace_back("seeing_red", false);  // exhausts
    setup.deck.emplace_back("seeing_red", false);
    StageBattle b(setup);
    const core::DeckManager& deck = b.engine().deck();
    CHECK(deck.masterSize() == 10);
    CHECK(b.pile(Pile::Hand) == 5);
    CHECK(b.pile(Pile::Draw) == 5);
    CHECK(b.pile(Pile::Discard) == 0);
    CHECK(b.pile(Pile::Exhaust) == 0);
    CHECK(b.engine().rules().maxHandSize() == 10);

    // Fisher-Yates: n-1 swaps, the i-th picks uniformly from the not yet fixed prefix [0, last].
    std::vector<const core::Card*> cards = b.player().masterDeckView();
    const std::vector<const core::Card*> before = cards;
    FakeRandom scripted;
    core::DeckManager::shuffle(cards, scripted);
    REQUIRE(scripted.calls().size() == 9);
    for (std::size_t i = 0; i < 9; ++i) {
        CHECK(scripted.calls()[i].first == 0);
        CHECK(scripted.calls()[i].second == static_cast<int>(9 - i));
    }
    core::Random rng(7);
    core::DeckManager::shuffle(cards, rng);
    CHECK(std::is_permutation(cards.begin(), cards.end(), before.begin(), before.end()));
    CHECK(cards != before);
}

TEST_CASE("S5.2-14 xào bài đều tay: mỗi lá xuất hiện ở mỗi vị trí với tần suất gần 1/n") {
    const auto bundle = makeRun(setupAt(1, deckOf("strike", 5)));
    const std::vector<const core::Card*> master = bundle.session().player().masterDeckView();
    core::Random rng(99);
    const int rounds = 5000;
    std::vector<std::vector<int>> hits(5, std::vector<int>(5, 0));
    for (int round = 0; round < rounds; ++round) {
        std::vector<const core::Card*> cards = master;
        core::DeckManager::shuffle(cards, rng);
        for (std::size_t pos = 0; pos < 5; ++pos)
            ++hits[static_cast<std::size_t>(std::find(master.begin(), master.end(), cards[pos]) - master.begin())][pos];
    }
    for (std::size_t card = 0; card < 5; ++card)
        for (std::size_t pos = 0; pos < 5; ++pos) {
            CAPTURE(card);
            CAPTURE(pos);
            CHECK(hits[card][pos] > rounds / 5 * 85 / 100);  // 1000 expected; a biased shuffle is far outside
            CHECK(hits[card][pos] < rounds / 5 * 115 / 100);
        }
}

TEST_CASE("S5.2-15 StageNode: StageIndex 1..10 - NodeType - EnemyIds[] - IsCompleted chỉ tiến về phía trước") {
    auto bundle = makeRun(setupAt(4));
    core::RunSession& session = bundle.session();
    for (int stage = 1; stage <= 10; ++stage) {
        CAPTURE(stage);
        const core::StageNode& node = session.node(stage);
        CHECK(node.stageIndex() == stage);
        CHECK(node.isCompleted() == (stage < 4));
        CHECK(node.isCombat() == !node.enemyIds().empty());
        const core::NodeState expected = stage < 4   ? core::NodeState::Completed
                                         : stage == 4 ? core::NodeState::Available
                                                      : core::NodeState::Locked;
        CHECK(node.stateFor(session.currentStage()) == expected);
    }
    CHECK_THROWS_AS(session.node(0), std::out_of_range);
    CHECK_THROWS_AS(session.node(11), std::out_of_range);
    session.recordVictory(2);
    session.completeCurrentStage();
    CHECK(session.node(4).isCompleted());
    CHECK(session.node(4).stateFor(session.currentStage()) == core::NodeState::Completed);
}

TEST_CASE("S5.2-16 RunSession: CurrentStage - CurrentHP - MaxHP - Gold - MasterDeckIds[] - RelicIds[] đủ để tuần tự hóa") {
    RunSetup setup = setupAt(6);
    setup.hp = 51;
    setup.gold = 140;
    setup.deck.emplace_back("cleave", true);
    setup.relics = {"iron_anchor", "lantern"};
    setup.potions = {"fire_potion", "block_potion"};
    setup.stats = core::RunStats(4, 0, false);
    const auto bundle = makeRun(setup);
    const core::RunSnapshot snapshot = bundle.session().toSnapshot();
    CHECK(snapshot.currentStage() == 6);
    CHECK(snapshot.currentHp() == 51);
    CHECK(snapshot.maxHp() == 80);
    CHECK(snapshot.gold() == 140);
    CHECK(snapshot.seed() == setup.seed);
    REQUIRE(snapshot.deck().size() == 11);
    CHECK(snapshot.deck().back().cardId() == "cleave");
    CHECK(snapshot.deck().back().upgraded());
    CHECK(snapshot.relicIds() == setup.relics);
    CHECK(snapshot.potionIds() == setup.potions);
    CHECK(snapshot.stats().enemiesKilled() == 4);

    const auto again = services().runs().restore(snapshot);
    CHECK(describeRun(again.session()) == describeRun(bundle.session()));
    CHECK(bundle.session().floorsCleared() == 5);
}

// ---------------------------------------------------------------- §5.3 ----------------------------------------

TEST_CASE("S5.3 không có luật ẩn: mọi id trong stages.json và config.json đều dựng được thành đối tượng qua Factory") {
    const infra::ContentDatabase& content = services().content();
    core::Random rng(3);
    for (int stage = 1; stage <= content.stageCount(); ++stage)
        for (const std::string& id : content.stage(stage).enemyIds()) {
            CAPTURE(id);
            const auto enemy = services().enemies().create(id, rng);
            CHECK(enemy->maxHp() == content.enemy(id).maxHp());
            CHECK(enemy->name() == content.enemy(id).name());
        }
    for (const core::CardCount& entry : config().player().deck()) CHECK(content.hasCard(entry.cardId()));
    for (const std::string& id : config().player().potionIds()) CHECK(content.hasPotion(id));
    CHECK(content.enemies().size() == 6);
    CHECK(content.cards().size() >= 10);
}

TEST_CASE("S5.1-09 Relic bị động theo đúng thời điểm kích hoạt: đầu trận - đầu mỗi lượt - sau trận thắng") {
    RunSetup setup = setupAt(4, deckOf("defend", 10));
    setup.relics = {"iron_anchor", "lantern", "war_drum", "bronze_shield"};
    StageBattle b(setup);
    CHECK(b.player().block() == 10 + 3);       // Mỏ Neo Sắt once + Khiên Đồng every turn
    CHECK(b.player().currentEnergy() == 3 + 1);  // Đèn Lồng, first turn only
    CHECK(stacksOf(b.enemy(0), StatusType::Vulnerable) == 1);  // Trống Trận hits EVERY enemy
    CHECK(stacksOf(b.enemy(1), StatusType::Vulnerable) == 1);
    REQUIRE(b.endTurn() == CommandResult::Ok);
    CHECK(b.player().block() == 3);  // old Block cleared, then the per-turn relic
    CHECK(b.player().currentEnergy() == 3);
    CHECK(stacksOf(b.enemy(0), StatusType::Vulnerable) == 0);
    REQUIRE(b.endTurn() == CommandResult::Ok);
    CHECK(b.player().block() == 3);
}

TEST_CASE("S4.2-M7 giá cửa hàng lấy từ config.json theo độ hiếm - không có giá viết cứng") {
    const core::ShopRules& rules = config().shop();
    for (std::uint32_t seed = 1; seed <= 25; ++seed) {
        CAPTURE(seed);
        AppFixture f;
        RunSetup setup = setupAt(7);
        setup.seed = seed;
        f.startAt(setup);
        app::ShopController shop(f.app, f.run, f.nav);
        for (std::size_t i = 0; i < shop.offerCount(); ++i) {
            const core::ShopOffer& offer = shop.offer(i);
            CAPTURE(offer.id());
            switch (offer.kind()) {
                case core::ItemKind::Card:
                    CHECK(offer.price() == rules.cardPrice(services().content().card(offer.id()).rarity()));
                    break;
                case core::ItemKind::Potion:
                    CHECK(offer.price() == rules.potionPrice(services().content().potion(offer.id()).rarity()));
                    break;
                case core::ItemKind::Relic:
                    CHECK(offer.price() == rules.relicPrice(services().content().relic(offer.id()).tier()));
                    break;
            }
        }
    }
}

// ---------------------------------------------------------------- §7 ------------------------------------------

TEST_CASE("S7.2 quan hệ lớp: kế thừa Combatant - thực thi ICardEffect / IBattleState / ICombatObserver / ISaveRepository") {
    CHECK(std::is_base_of<core::Combatant, core::Player>::value);
    CHECK(std::is_base_of<core::Combatant, core::Enemy>::value);
    CHECK(std::is_abstract<core::ICardEffect>::value);
    CHECK(std::is_base_of<core::ICardEffect, core::DamageEffect>::value);
    CHECK(std::is_base_of<core::ICardEffect, core::BlockEffect>::value);
    CHECK(std::is_abstract<core::IEnemyAI>::value);
    CHECK(std::is_abstract<core::IBattleState>::value);
    CHECK(std::is_base_of<core::IBattleState, core::PlayerTurnState>::value);
    CHECK(std::is_base_of<core::IBattleState, core::EnemyTurnState>::value);
    CHECK(std::is_base_of<core::ICombatObserver, app::BattleHUDView>::value);
    CHECK(std::is_base_of<infra::ISaveRepository, infra::SaveManager>::value);
    CHECK(std::is_base_of<core::ICardFactory, infra::CardFactory>::value);
    // Polymorphic bases can be destroyed through a base pointer.
    CHECK(std::has_virtual_destructor<core::ICardEffect>::value);
    CHECK(std::has_virtual_destructor<core::IEnemyAI>::value);
    CHECK(std::has_virtual_destructor<core::IBattleState>::value);
    CHECK(std::has_virtual_destructor<core::ICombatObserver>::value);
    CHECK(std::has_virtual_destructor<infra::ISaveRepository>::value);
    // Owners of unique state cannot be copied by accident.
    CHECK_FALSE(std::is_copy_constructible<core::Player>::value);
    CHECK_FALSE(std::is_copy_constructible<core::CombatEngine>::value);
    CHECK_FALSE(std::is_copy_constructible<core::RunSession>::value);
}

// ---------------------------------------------------------------- shipped text vs shipped numbers -------------

namespace {

// Every number an effect uses must be readable in the text the player sees.
std::string undocumentedNumbers(const std::string& description, const std::vector<core::EffectSpec>& effects) {
    std::string missing;
    for (const core::EffectSpec& effect : effects) {
        if (description.find(std::to_string(effect.value())) == std::string::npos)
            missing += effect.type() + " " + std::to_string(effect.value()) + "; ";
        if (effect.times() > 1 && description.find(std::to_string(effect.times())) == std::string::npos)
            missing += effect.type() + " x" + std::to_string(effect.times()) + "; ";
    }
    return missing;
}

int effectTotal(const core::CardVersionDefinition& version) {
    int total = 0;
    for (const core::EffectSpec& effect : version.effects())
        if (effect.type() != "loseHp") total += effect.value() * effect.times();
    return total;
}

}  // namespace

TEST_CASE("S5.3 mô tả hiển thị khớp số liệu thật: mọi con số của hiệu ứng (thẻ bài - Relic - Potion) đều có trong câu mô tả") {
    const core::IContentCatalog& catalog = services().content();
    for (const core::CardDefinition* card : catalog.cards())
        for (const core::CardVersionDefinition* version : {&card->base(), &card->upgraded()}) {
            CAPTURE(card->id());
            CAPTURE(version->description());
            CHECK(undocumentedNumbers(version->description(), version->effects()) == "");
            // "Tiêu hao" is printed exactly on the cards that exhaust.
            CHECK((version->description().find("Tiêu hao") != std::string::npos) == version->exhaust());
        }
    for (const core::RelicDefinition* relic : catalog.relics()) {
        CAPTURE(relic->id());
        CHECK(undocumentedNumbers(relic->description(), relic->effects()) == "");
    }
    for (const core::PotionDefinition* potion : catalog.potions()) {
        CAPTURE(potion->id());
        CHECK(undocumentedNumbers(potion->description(), potion->effects()) == "");
    }
}

TEST_CASE("S5.1-08 phiên bản + không bao giờ kém bản thường: Cost không tăng - tổng hiệu ứng không giảm - phải tốt hơn ở ít nhất một điểm") {
    for (const core::CardDefinition* card : services().content().cards()) {
        CAPTURE(card->id());
        const core::CardVersionDefinition& base = card->base();
        const core::CardVersionDefinition& plus = card->upgraded();
        CHECK(plus.cost() <= base.cost());
        CHECK(effectTotal(plus) >= effectTotal(base));
        CHECK(plus.exhaust() == base.exhaust());
        CHECK((plus.cost() < base.cost() || effectTotal(plus) > effectTotal(base)));
    }
}

TEST_CASE("S5.2 ý định khai báo trong enemies.json khớp hiệu ứng thật của chiêu: tấn công có sát thương - phòng thủ có Giáp - buff/debuff có trạng thái") {
    for (const infra::EnemyDefinition* enemy : services().content().enemies()) {
        for (const infra::MoveDefinition& move : enemy->moves()) {
            CAPTURE(enemy->id());
            CAPTURE(move.id());
            bool damage = false;
            bool block = false;
            bool selfStatus = false;
            bool playerStatus = false;
            for (const core::EffectSpec& effect : move.effects()) {
                const bool status = effect.type() == "strength" || effect.type() == "weak" || effect.type() == "vulnerable";
                damage = damage || effect.type() == "damage";
                block = block || effect.type() == "block";
                selfStatus = selfStatus || (status && effect.target() == core::EffectTarget::Self);
                playerStatus = playerStatus || (status && effect.target() != core::EffectTarget::Self);
            }
            const IntentType intent = move.intent();
            const bool attacks = intent == IntentType::Attack || intent == IntentType::AttackBuff ||
                                 intent == IntentType::AttackDebuff || intent == IntentType::AttackDefend;
            CHECK(damage == attacks);
            CHECK(block == (intent == IntentType::Defend || intent == IntentType::AttackDefend));
            CHECK(selfStatus == (intent == IntentType::Buff || intent == IntentType::AttackBuff));
            CHECK(playerStatus == (intent == IntentType::Debuff || intent == IntentType::AttackDebuff));
            CHECK(intent != IntentType::Unknown);
        }
        // Every move the data defines is reachable by the enemy's AI (no dead content).
        const std::vector<std::string> used = enemy->ai().referencedMoves();
        for (const infra::MoveDefinition& move : enemy->moves())
            CHECK_MESSAGE(std::find(used.begin(), used.end(), move.id()) != used.end(), enemy->id() << "/" << move.id());
    }
}
