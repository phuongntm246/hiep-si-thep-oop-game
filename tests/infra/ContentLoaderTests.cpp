#include <string>
#include <vector>

#include "doctest/doctest.h"
#include "game/infra/data/ContentDatabase.h"
#include "run/RunTestSupport.h"

using namespace game::core;
using namespace game::infra;
using namespace game::test;

namespace {

// A copy of the shipped data folder that a test can break in one place.
class DataCopy final {
public:
    DataCopy() {
        for (const auto& entry : std::filesystem::directory_iterator(dataDir()))
            std::filesystem::copy_file(entry.path(), dir_.path() / entry.path().filename());
    }
    void patch(const std::string& file, const std::string& from, const std::string& to) const {
        std::string text = readFile(dir_ / file);
        const std::size_t at = text.find(from);
        REQUIRE_MESSAGE(at != std::string::npos, "patch anchor not found in " << file);
        text.replace(at, from.size(), to);
        writeFile(dir_ / file, text);
    }
    const std::filesystem::path& path() const noexcept { return dir_.path(); }

private:
    TempDir dir_;
};

DataLoadError loadError(const std::filesystem::path& dir) {
    try {
        ContentDatabase::loadFrom(dir);
    } catch (const DataLoadError& e) {
        return e;
    }
    FAIL("expected DataLoadError");
    return DataLoadError("", "", "");
}

}  // namespace

TEST_CASE("Loader_LoadsShippedData") {
    const std::unique_ptr<ContentDatabase> db = ContentDatabase::loadFrom(dataDir());
    CHECK(db->cards().size() == 21);
    CHECK(db->enemies().size() == 6);
    CHECK(db->relics().size() == 8);
    CHECK(db->potions().size() == 6);
    CHECK(db->stageCount() == 10);

    int basic = 0, common = 0, uncommon = 0, rare = 0;
    for (const CardDefinition* card : db->cards()) {
        CHECK(card->base().cost() <= 2);
        CHECK(card->upgraded().cost() <= 2);
        switch (card->rarity()) {
            case Rarity::Basic: ++basic; break;
            case Rarity::Common: ++common; break;
            case Rarity::Uncommon: ++uncommon; break;
            case Rarity::Rare: ++rare; break;
        }
    }
    CHECK(basic == 3);
    CHECK(common == 7);
    CHECK(uncommon == 7);
    CHECK(rare == 4);

    const GameConfig& config = db->config();
    CHECK(config.player().maxHp() == 80);
    CHECK(config.player().maxEnergy() == 3);
    CHECK(config.player().gold() == 99);
    CHECK(config.restHealPercent() == 30);
    CHECK(config.combat().weakMultiplier() == doctest::Approx(0.75));
    CHECK(config.combat().vulnerableMultiplier() == doctest::Approx(1.5));
    CHECK(config.reward(NodeType::EliteCombat).relic());
    CHECK_FALSE(config.reward(NodeType::EliteCombat).dropsRelicTier(RelicTier::Starter));
    CHECK(config.reward(NodeType::EliteCombat).dropsRelicTier(RelicTier::Common));
    CHECK(config.reward(NodeType::EliteCombat).dropsRelicTier(RelicTier::Uncommon));
    CHECK_FALSE(config.reward(NodeType::NormalCombat).relic());
    CHECK(config.reward(NodeType::EliteCombat).guaranteedRare() == 1);
    CHECK_THROWS_AS(config.reward(NodeType::Shop), std::out_of_range);

    CHECK(db->card("blood_drain").title() == "Hút Máu");
    CHECK(db->relic("demon_blood").name() == "Máu Quỷ");
    CHECK(db->relic("demon_blood").effectValue() == 6);
    CHECK(db->potion("health_potion").effectValue() == 20);
    CHECK_THROWS_AS(db->card("nope"), std::out_of_range);
}

TEST_CASE("Stages_MatchSpecTable") {
    const ContentDatabase& db = services().content();
    struct Row {
        NodeType type;
        std::vector<std::string> enemies;
        int hp;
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
    for (int i = 1; i <= 10; ++i) {
        CAPTURE(i);
        const StageDefinition& stage = db.stage(i);
        const Row& row = table[static_cast<std::size_t>(i - 1)];
        CHECK(stage.index() == i);
        CHECK(stage.type() == row.type);
        CHECK(stage.enemyIds() == row.enemies);
        for (const std::string& id : stage.enemyIds()) CHECK(db.enemy(id).maxHp() == row.hp);
    }
    CHECK(db.stage(7).shop().cards() == 5);
    CHECK(db.stage(7).shop().potions() == 2);
    CHECK(db.stage(7).shop().relics() == 2);
    CHECK(db.stage(7).shop().cardRemoval());
    REQUIRE(db.stage(3).eventOptions().size() == 2);
    CHECK(db.stage(3).eventOptions()[0].kind() == EventOptionKind::RandomRelic);
    CHECK(db.stage(3).eventOptions()[0].relicTier() == RelicTier::Starter);
    CHECK(db.stage(3).eventOptions()[1].kind() == EventOptionKind::Gold);
    CHECK(db.stage(3).eventOptions()[1].amount() == 50);
    CHECK(db.enemy("dark_knight").tier() == EnemyTier::Elite);
    CHECK(db.enemy("dark_lord").tier() == EnemyTier::Boss);
}

TEST_CASE("Loader_RejectsUnknownEffectType") {
    DataCopy data;
    data.patch("cards.json", R"({"type": "damage", "value": 6})", R"({"type": "explode", "value": 6})");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "cards.json");
    CHECK(e.pointer() == "/cards/0/base/effects/0/type");
    CHECK(std::string(e.what()).find("explode") != std::string::npos);
}

TEST_CASE("Loader_RejectsUnknownAiType") {
    DataCopy data;
    data.patch("enemies.json", R"("ai": {"type": "sequence", "loop": ["tackle", "harden"]})",
               R"("ai": {"type": "teleport", "loop": ["tackle", "harden"]})");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "enemies.json");
    CHECK(e.pointer() == "/enemies/0/ai/type");
}

TEST_CASE("Loader_RejectsDanglingAiMove") {
    DataCopy data;
    data.patch("enemies.json", R"("loop": ["tackle", "harden"])", R"("loop": ["tackle", "jump"])");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "enemies.json");
    CHECK(e.pointer() == "/enemies/0/ai");
}

TEST_CASE("Loader_RejectsPhaseThresholdNotBelowMaxHp") {
    DataCopy data;
    data.patch("enemies.json", R"("thresholdHp": 75)", R"("thresholdHp": 150)");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "enemies.json");
    CHECK(e.pointer() == "/enemies/5/ai");
}

TEST_CASE("Loader_RejectsCostOutOfRange") {
    DataCopy data;
    data.patch("cards.json", R"("cost": 2, "desc": "Gây 8 sát thương. Gây 2 Dễ tổn thương.")",
               R"("cost": 3, "desc": "Gây 8 sát thương. Gây 2 Dễ tổn thương.")");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "cards.json");
    CHECK(e.pointer() == "/cards/2/base/cost");
}

TEST_CASE("Loader_RejectsStageWithUnknownEnemy") {
    DataCopy data;
    data.patch("stages.json", R"("enemies": ["cultist"])", R"("enemies": ["ghost"])");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "stages.json");
    CHECK(e.pointer() == "/stages/1/enemies/0");
}

TEST_CASE("Loader_RejectsDuplicateId") {
    DataCopy data;
    data.patch("cards.json", R"("id": "defend")", R"("id": "strike")");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "cards.json");
    CHECK(e.pointer() == "/cards/1/id");
}

TEST_CASE("Loader_RejectsNonContiguousStageIndices") {
    DataCopy data;
    data.patch("stages.json", R"("index": 5)", R"("index": 6)");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "stages.json");
    CHECK(e.pointer() == "/stages/4/index");
}

TEST_CASE("Loader_RejectsChosenEnemyEffectOnSelfCard") {
    DataCopy data;
    data.patch("cards.json", R"({"type": "block", "value": 5, "target": "self"})", R"({"type": "block", "value": 5})");
    const DataLoadError e = loadError(data.path());
    CHECK(e.pointer() == "/cards/1/base/effects/0");
}

TEST_CASE("Loader_RejectsUnknownStartingCard") {
    DataCopy data;
    data.patch("config.json", R"({"id": "bash", "count": 1})", R"({"id": "bassh", "count": 1})");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "config.json");
    CHECK(e.pointer() == "/player/startingDeck/2/id");
}

TEST_CASE("Loader_RejectsMissingRewardRule") {
    DataCopy data;
    data.patch("config.json", R"("Boss": {)", R"("Bosss": {)");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "config.json");
    CHECK(e.pointer() == "/rewards/Bosss");
}

// Shop rules are validated at load like reward rules, so a bad config never throws on entering a shop.
TEST_CASE("Loader_RejectsShopCardWeightsAllZero") {
    DataCopy data;
    data.patch("config.json", R"("cardRarityWeights": {"common": 60, "uncommon": 30, "rare": 10})",
               R"("cardRarityWeights": {"common": 0, "uncommon": 0, "rare": 0})");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "config.json");
    CHECK(e.pointer() == "/shop");
}

TEST_CASE("Loader_RejectsUnpricedShopCardRarity") {
    // Rare has weight 0 but a sold-out rolled rarity falls back to Rare, so it still needs a price.
    DataCopy data;
    data.patch("config.json", R"("cardPrices": {"common": 50, "uncommon": 75, "rare": 150})",
               R"("cardPrices": {"common": 50, "uncommon": 75})");
    data.patch("config.json", R"("cardRarityWeights": {"common": 60, "uncommon": 30, "rare": 10})",
               R"("cardRarityWeights": {"common": 60, "uncommon": 30, "rare": 0})");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "config.json");
    CHECK(e.pointer() == "/shop");
}

TEST_CASE("Loader_RejectsDuplicateRewardRelicTier") {
    DataCopy data;
    data.patch("config.json", R"("relicTiers": ["common", "uncommon"])", R"("relicTiers": ["common", "common"])");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "config.json");
    CHECK(e.pointer() == "/rewards/EliteCombat/relicTiers/1");
}

TEST_CASE("Loader_RejectsMissingFileAndInvalidJson") {
    {
        DataCopy data;
        std::filesystem::remove(data.path() / "potions.json");
        const DataLoadError e = loadError(data.path());
        CHECK(e.file() == "potions.json");
        CHECK(e.pointer().empty());
    }
    {
        DataCopy data;
        writeFile(data.path() / "relics.json", "{\"relics\": [");
        const DataLoadError e = loadError(data.path());
        CHECK(e.file() == "relics.json");
        CHECK(std::string(e.what()).find("JSON không hợp lệ") != std::string::npos);
    }
}

TEST_CASE("Loader_RejectsWrongFieldType") {
    DataCopy data;
    data.patch("enemies.json", R"("maxHp": 30)", R"("maxHp": "30")");
    const DataLoadError e = loadError(data.path());
    CHECK(e.pointer() == "/enemies/0/maxHp");
}

// A relic is held once: a duplicate starting relic must fail at load, not when the player starts a new run.
TEST_CASE("Loader_RejectsDuplicateStartingRelic") {
    DataCopy data;
    data.patch("config.json", R"("startingRelics": [])", R"("startingRelics": ["demon_blood", "demon_blood"])");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "config.json");
    CHECK(e.pointer() == "/player/startingRelics/1");
}

// A relic option is dropped once its tier is exhausted; an event with relic options only could then offer
// nothing and lock the run on that stage, so it is rejected at load.
TEST_CASE("Loader_RejectsEventWithOnlyRelicOptions") {
    DataCopy data;
    data.patch("stages.json", R"(, {"type": "gold", "value": 50, "label": "Nhận {value} Vàng"})", "");
    const DataLoadError e = loadError(data.path());
    CHECK(e.file() == "stages.json");
    CHECK(e.pointer() == "/stages/2");
}
