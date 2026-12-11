#include "game/infra/save/SettingsStore.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>
#include <utility>

#include "io/FileIO.h"
#include "json/JsonValue.h"

namespace game::infra {

namespace {

constexpr int kSettingsVersion = 1;
constexpr float kSpeedTolerance = 1e-4f;

GameSettings parseSettings(const json::JsonValue& root) {
    const json::JsonValue version = root.at("version");
    if (version.integer() != kSettingsVersion) version.fail("phiên bản cài đặt không được hỗ trợ");
    try {
        return GameSettings(static_cast<float>(root.at("masterVolume").number()),
                            static_cast<float>(root.at("animationSpeed").number()));
    } catch (const std::invalid_argument& e) {
        root.fail(std::string("giá trị không hợp lệ: ") + e.what());
    }
}

std::vector<float> parseSpeeds(const json::JsonValue& root) {
    const json::JsonValue list = root.at("animationSpeeds");
    std::vector<float> speeds;
    for (const json::JsonValue& item : list.items()) {
        const double speed = item.number();
        if (speed <= 0.0) item.fail("tốc độ hoạt ảnh phải > 0");
        speeds.push_back(static_cast<float>(speed));
    }
    if (speeds.empty()) list.fail("cần ít nhất một tốc độ hoạt ảnh");
    return speeds;
}

}  // namespace

GameSettings::GameSettings(float masterVolume, float animationSpeed)
    : masterVolume_(masterVolume), animationSpeed_(animationSpeed) {
    if (!(masterVolume_ >= 0.0f && masterVolume_ <= 1.0f)) throw std::invalid_argument("masterVolume must be in [0, 1]");
    if (!(animationSpeed_ > 0.0f)) throw std::invalid_argument("animationSpeed must be > 0");
}

void GameSettings::setMasterVolume(float volume) noexcept {
    masterVolume_ = std::isnan(volume) ? 0.0f : std::clamp(volume, 0.0f, 1.0f);
}

void GameSettings::setAnimationSpeed(float speed) {
    if (!(speed > 0.0f)) throw std::invalid_argument("animationSpeed must be > 0");
    animationSpeed_ = speed;
}

SettingsStore::Defaults SettingsStore::readDefaults(const std::filesystem::path& defaultsFile) {
    const json::JsonDocument doc = json::JsonDocument::load(defaultsFile);
    Defaults defaults{parseSpeeds(doc.root()), parseSettings(doc.root())};
    const float speed = defaults.settings.animationSpeed();
    if (std::none_of(defaults.speeds.begin(), defaults.speeds.end(),
                     [speed](float allowed) { return std::fabs(allowed - speed) < kSpeedTolerance; }))
        doc.root().at("animationSpeed").fail("không thuộc animationSpeeds");
    return defaults;
}

SettingsStore::SettingsStore(std::filesystem::path file, const std::filesystem::path& defaultsFile)
    : SettingsStore(std::move(file), readDefaults(defaultsFile)) {}

SettingsStore::SettingsStore(std::filesystem::path file, Defaults defaults)
    : file_(std::move(file)), speeds_(std::move(defaults.speeds)), defaults_(defaults.settings) {}

bool SettingsStore::isAllowedSpeed(float speed) const noexcept {
    return std::any_of(speeds_.begin(), speeds_.end(),
                       [speed](float allowed) { return std::fabs(allowed - speed) < kSpeedTolerance; });
}

GameSettings SettingsStore::load() const {
    const std::optional<std::string> text = io::readTextFile(file_);
    if (!text) return defaults_;
    try {
        const json::JsonDocument doc = json::JsonDocument::parse(*text, file_.filename().string());
        GameSettings settings = parseSettings(doc.root());
        return isAllowedSpeed(settings.animationSpeed()) ? settings : defaults_;
    } catch (const DataLoadError&) {  // unreadable user settings never block startup
        return defaults_;
    }
}

void SettingsStore::save(const GameSettings& settings) const {
    if (!isAllowedSpeed(settings.animationSpeed())) throw std::invalid_argument("animationSpeed is not an allowed speed");
    const json::Json content{{"version", kSettingsVersion},
                             {"masterVolume", settings.masterVolume()},
                             {"animationSpeed", settings.animationSpeed()}};
    io::writeFileAtomically(file_, content.dump(2));
}

}  // namespace game::infra
