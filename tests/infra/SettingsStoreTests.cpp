#include <stdexcept>

#include "doctest/doctest.h"
#include "game/infra/data/DataLoadError.h"
#include "game/infra/save/SettingsStore.h"
#include "run/RunTestSupport.h"

using namespace game::infra;
using namespace game::test;

namespace {

std::filesystem::path defaultsFile() { return dataDir() / "settings.default.json"; }

GameSettings loadWithFixture(const std::string& fixture) {
    TempDir dir;
    std::filesystem::copy_file(fixtureDir() / "settings" / fixture, dir / "settings.json");
    return SettingsStore(dir / "settings.json", defaultsFile()).load();
}

}  // namespace

TEST_CASE("Settings_MissingFileGivesDefaults") {
    TempDir dir;
    const SettingsStore store(dir / "settings.json", defaultsFile());
    const GameSettings settings = store.load();
    CHECK(settings.masterVolume() == doctest::Approx(0.8));
    CHECK(settings.animationSpeed() == doctest::Approx(1.0));
    CHECK(store.animationSpeeds() == std::vector<float>{0.5f, 1.0f, 2.0f});
}

TEST_CASE("Settings_CorruptFileGivesDefaults") {
    const GameSettings settings = loadWithFixture("corrupt.json");
    CHECK(settings.masterVolume() == doctest::Approx(0.8));
    CHECK(settings.animationSpeed() == doctest::Approx(1.0));
}

TEST_CASE("Settings_OutOfRangeValuesGiveDefaults") {
    CHECK(loadWithFixture("volume_out_of_range.json").masterVolume() == doctest::Approx(0.8));
    CHECK(loadWithFixture("speed_not_allowed.json").animationSpeed() == doctest::Approx(1.0));
    CHECK(loadWithFixture("speed_not_allowed.json").masterVolume() == doctest::Approx(0.8));
}

TEST_CASE("Settings_RoundTrip") {
    TempDir dir;
    const SettingsStore store(dir / "settings.json", defaultsFile());
    GameSettings settings = store.load();
    settings.setMasterVolume(0.25f);
    settings.setAnimationSpeed(2.0f);
    store.save(settings);
    const GameSettings reloaded = store.load();
    CHECK(reloaded.masterVolume() == doctest::Approx(0.25));
    CHECK(reloaded.animationSpeed() == doctest::Approx(2.0));
    CHECK_FALSE(std::filesystem::exists(dir / "settings.json.tmp"));
}

TEST_CASE("Settings_RejectsDisallowedSpeedAndClampsVolume") {
    TempDir dir;
    const SettingsStore store(dir / "settings.json", defaultsFile());
    GameSettings settings = store.load();
    settings.setAnimationSpeed(1.5f);
    CHECK_THROWS_AS(store.save(settings), std::invalid_argument);
    CHECK_FALSE(std::filesystem::exists(dir / "settings.json"));
    CHECK_THROWS_AS(settings.setAnimationSpeed(0.0f), std::invalid_argument);

    settings.setMasterVolume(1.7f);
    CHECK(settings.masterVolume() == doctest::Approx(1.0));
    settings.setMasterVolume(-0.2f);
    CHECK(settings.masterVolume() == doctest::Approx(0.0));
    CHECK_THROWS_AS(GameSettings(1.5f, 1.0f), std::invalid_argument);
}

TEST_CASE("Settings_BadDefaultsFileIsFatal") {
    TempDir dir;
    CHECK_THROWS_AS(SettingsStore(dir / "settings.json", dir / "missing.default.json"), DataLoadError);
    writeFile(dir / "bad.default.json", R"({"version":1,"masterVolume":0.8,"animationSpeed":3.0,"animationSpeeds":[1.0]})");
    CHECK_THROWS_AS(SettingsStore(dir / "settings.json", dir / "bad.default.json"), DataLoadError);
}
