#include <stdexcept>

#include "doctest/doctest.h"
#include "game/infra/save/SaveManager.h"
#include "run/RunTestSupport.h"

using namespace game::core;
using namespace game::infra;
using namespace game::test;

namespace {

// save.json in a fresh temp dir, optionally seeded from tests/fixtures/saves/<fixture>.
struct SaveSlot {
    explicit SaveSlot(const std::string& fixture = "") : manager(dir / "save.json", services().content()) {
        if (!fixture.empty())
            std::filesystem::copy_file(fixtureDir() / "saves" / fixture, dir / "save.json");
    }
    TempDir dir;
    SaveManager manager;
};

void checkCorrupt(const std::string& fixture, const std::string& expectedInError) {
    CAPTURE(fixture);
    SaveSlot slot(fixture);
    const std::string before = readFile(slot.dir / "save.json");
    const SaveProbe probe = slot.manager.probe();
    CHECK(probe.status == SaveStatus::Corrupt);
    CHECK(probe.reason.find(expectedInError) != std::string::npos);
    CHECK_FALSE(slot.manager.load(services().runs()).has_value());
    CHECK(readFile(slot.dir / "save.json") == before);  // a corrupt file is never modified
}

}  // namespace

TEST_CASE("Save_RoundTripRestoresEverything") {
    RunSetup setup;
    setup.stage = 4;
    setup.hp = 57;
    setup.gold = 164;
    setup.deck = {DeckEntry("strike", false), DeckEntry("strike", true), DeckEntry("defend", false),
                  DeckEntry("bash", true), DeckEntry("twin_strike", false), DeckEntry("uppercut", true)};
    setup.relics = {"demon_blood", "war_drum"};
    setup.potions = {"health_potion", "fire_potion"};
    setup.stats = RunStats(3, 0, false);
    setup.seed = 2718281828u;
    const infra::RunBundle original = makeRun(setup);

    SaveSlot slot;
    slot.manager.save(original.session());
    CHECK(slot.manager.probe().status == SaveStatus::Valid);
    std::optional<RunBundle> loaded = slot.manager.load(services().runs());
    REQUIRE(loaded.has_value());
    const RunSession& session = loaded->session();

    CHECK(session.currentStage() == 4);
    CHECK(session.currentHp() == 57);
    CHECK(session.maxHp() == 80);
    CHECK(session.gold() == 164);
    CHECK(session.seed() == 2718281828u);
    REQUIRE(session.player().deckSize() == setup.deck.size());
    for (std::size_t i = 0; i < setup.deck.size(); ++i) {
        CHECK(session.player().cardAt(i).id() == setup.deck[i].cardId());
        CHECK(session.player().cardAt(i).isUpgraded() == setup.deck[i].upgraded());
    }
    REQUIRE(session.player().relicCount() == 2);
    CHECK(session.player().relicAt(0).id() == "demon_blood");
    CHECK(session.player().relicAt(1).id() == "war_drum");
    CHECK(potionIds(session.player()) == setup.potions);
    CHECK(session.stats().enemiesKilled() == 3);
    for (int i = 1; i <= 10; ++i) CHECK(session.node(i).isCompleted() == (i < 4));
    CHECK(session.canEnter(4) == EnterResult::Ok);
}

TEST_CASE("Save_NewRunAutosaveThenContinueAfterProgress") {
    SaveSlot slot;
    infra::RunBundle run = services().runs().newRun(5);
    slot.manager.save(run.session());  // UC01: autosave right after "Chơi mới"
    CHECK(slot.manager.probe().status == SaveStatus::Valid);

    run.session().recordVictory(1);
    run.session().player().addGold(15);
    run.session().completeCurrentStage();
    slot.manager.save(run.session());  // stage transition

    const std::optional<RunBundle> loaded = slot.manager.load(services().runs());
    REQUIRE(loaded.has_value());
    CHECK(loaded->session().currentStage() == 2);
    CHECK(loaded->session().gold() == 114);
    CHECK(loaded->session().stats().enemiesKilled() == 1);
}

TEST_CASE("Load_ValidFixture") {
    SaveSlot slot("valid_stage4.json");
    REQUIRE(slot.manager.probe().status == SaveStatus::Valid);
    const std::optional<RunBundle> loaded = slot.manager.load(services().runs());
    REQUIRE(loaded.has_value());
    CHECK(loaded->session().currentStage() == 4);
    CHECK(loaded->session().currentHp() == 57);
    CHECK(loaded->session().gold() == 164);
    CHECK(loaded->session().player().cardAt(1).isUpgraded());
    CHECK(deckIds(loaded->session()) ==
          std::vector<std::string>{"strike", "strike", "defend", "bash", "twin_strike"});
    CHECK(loaded->session().seed() == 2718281828u);
}

TEST_CASE("Load_MissingFile_NotFound") {
    SaveSlot slot;
    const SaveProbe probe = slot.manager.probe();
    CHECK(probe.status == SaveStatus::Missing);
    CHECK_FALSE(probe.reason.empty());
    CHECK_FALSE(slot.manager.load(services().runs()).has_value());
}

TEST_CASE("Load_InvalidJson_Corrupt") { checkCorrupt("not_json.json", "JSON không hợp lệ"); }
TEST_CASE("Load_UnknownCardId_Corrupt") { checkCorrupt("unknown_card.json", "/masterDeck/4/id"); }
TEST_CASE("Load_HpAboveMax_Corrupt") { checkCorrupt("hp_above_max.json", "currentHp"); }
TEST_CASE("Load_StageOutOfRange_Corrupt") { checkCorrupt("stage_out_of_range.json", "/currentStage"); }
TEST_CASE("Load_TooManyPotions_Corrupt") { checkCorrupt("too_many_potions.json", "/potions"); }
TEST_CASE("Load_WrongVersion_Corrupt") { checkCorrupt("wrong_version.json", "/version"); }
TEST_CASE("Load_MissingField_Corrupt") { checkCorrupt("missing_field.json", "gold"); }
TEST_CASE("Load_NegativeGold_Corrupt") { checkCorrupt("negative_gold.json", "gold"); }

TEST_CASE("HasValidSave_FalseForCorrupt") {
    SaveSlot slot;
    writeFile(slot.dir / "save.json", "");
    CHECK(slot.manager.probe().status == SaveStatus::Corrupt);
    writeFile(slot.dir / "save.json", "[]");
    CHECK(slot.manager.probe().status == SaveStatus::Corrupt);
    CHECK(slot.manager.probe().status != SaveStatus::Valid);
}

TEST_CASE("Save_OverwritesExistingAtomically") {
    SaveSlot slot;
    RunSetup first;
    first.gold = 10;
    slot.manager.save(makeRun(first).session());
    RunSetup second;
    second.gold = 20;
    slot.manager.save(makeRun(second).session());

    CHECK_FALSE(std::filesystem::exists(slot.dir / "save.json.tmp"));
    std::size_t files = 0;
    for ([[maybe_unused]] const auto& entry : std::filesystem::directory_iterator(slot.dir.path())) ++files;
    CHECK(files == 1);
    const std::optional<RunSnapshot> snapshot = slot.manager.readSnapshot();
    REQUIRE(snapshot.has_value());
    CHECK(snapshot->gold() == 20);
}

TEST_CASE("Erase_RemovesSaveAndIsIdempotent") {
    SaveSlot slot;
    slot.manager.save(makeRun({}).session());
    REQUIRE(std::filesystem::exists(slot.dir / "save.json"));
    slot.manager.erase();
    CHECK_FALSE(std::filesystem::exists(slot.dir / "save.json"));
    CHECK(slot.manager.probe().status == SaveStatus::Missing);
    CHECK_NOTHROW(slot.manager.erase());
}

TEST_CASE("Save_RejectsFinishedRun") {
    SaveSlot slot;
    RunSetup setup;
    setup.stage = 10;
    infra::RunBundle run = makeRun(setup);
    run.session().recordVictory(1);
    run.session().completeCurrentStage();
    CHECK_THROWS_AS(slot.manager.save(run.session()), std::logic_error);
    CHECK_FALSE(std::filesystem::exists(slot.dir / "save.json"));
}

TEST_CASE("Save_FailsWithSaveErrorWhenTargetIsADirectory") {
    TempDir dir;
    std::filesystem::create_directories(dir / "save.json" / "blocker");
    const SaveManager manager(dir / "save.json", services().content());
    CHECK_THROWS_AS(manager.save(makeRun({}).session()), SaveError);
    CHECK_FALSE(std::filesystem::exists(dir / "save.json.tmp"));
}

// UC01 "khôi phục nguyên trạng": a potion keeps its slot across save and load, the gap left by a used one included.
TEST_CASE("Save_RoundTripKeepsPotionSlots") {
    RunSetup setup;
    setup.potions = {"block_potion", "health_potion", "fire_potion"};
    RunBundle original = makeRun(setup);
    original.session().player().takePotion(1);  // drunk during the stage

    SaveSlot slot;
    slot.manager.save(original.session());
    std::optional<RunBundle> loaded = slot.manager.load(services().runs());
    REQUIRE(loaded.has_value());
    const Player& player = loaded->session().player();
    REQUIRE(player.potionAt(0) != nullptr);
    CHECK(player.potionAt(0)->id() == "block_potion");
    CHECK(player.potionAt(1) == nullptr);
    REQUIRE(player.potionAt(2) != nullptr);
    CHECK(player.potionAt(2)->id() == "fire_potion");
    CHECK(loaded->session().toSnapshot().potionIds() == std::vector<std::string>{"block_potion", "", "fire_potion"});
}
