#pragma once

// Shared helpers for run-progression and infrastructure tests: the shipped data loaded once, runs
// positioned at any stage, and a self-cleaning temp directory.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include "game/core/run/RunSnapshot.h"
#include "game/infra/GameServices.h"

namespace game::test {

namespace infra = game::infra;

inline std::filesystem::path dataDir() { return std::filesystem::u8path(GAME_DATA_DIR); }
inline std::filesystem::path fixtureDir() { return std::filesystem::u8path(GAME_FIXTURE_DIR); }

// The shipped data, loaded once per test process (read-only, so sharing is safe).
inline const infra::GameServices& services() {
    static const std::unique_ptr<infra::GameServices> instance = infra::GameServices::load(dataDir());
    return *instance;
}

inline std::vector<core::DeckEntry> starterDeck() {
    std::vector<core::DeckEntry> deck;
    for (int i = 0; i < 5; ++i) deck.emplace_back("strike", false);
    for (int i = 0; i < 4; ++i) deck.emplace_back("defend", false);
    deck.emplace_back("bash", false);
    return deck;
}

// Literal values below are test data (the game reads its numbers from data/config.json).
struct RunSetup {
    int stage = 1;
    int hp = 80;
    int maxHp = 80;
    int gold = 99;
    std::vector<core::DeckEntry> deck = starterDeck();
    std::vector<std::string> relics;
    std::vector<std::string> potions{"health_potion"};
    core::RunStats stats;
    std::uint32_t seed = 12345;

    core::RunSnapshot snapshot() const {
        return core::RunSnapshot(seed, stage, hp, maxHp, gold, deck, relics, potions, stats);
    }
};

inline infra::RunBundle makeRun(const RunSetup& setup = {}) { return services().runs().restore(setup.snapshot()); }

inline std::vector<std::string> deckIds(const core::RunSession& session) {
    std::vector<std::string> ids;
    for (std::size_t i = 0; i < session.player().deckSize(); ++i) ids.push_back(session.player().cardAt(i).id());
    return ids;
}

inline std::vector<std::string> potionIds(const core::Player& player) {
    std::vector<std::string> ids;
    for (std::size_t slot = 0; slot < static_cast<std::size_t>(player.potionSlots()); ++slot)
        if (const core::Potion* potion = player.potionAt(slot)) ids.push_back(potion->id());
    return ids;
}

// Unique directory under the system temp dir, removed (with its content) on destruction.
class TempDir final {
public:
    TempDir() {
        static std::atomic<int> counter{0};
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path() /
                ("oop_game_test_" + std::to_string(stamp) + "_" + std::to_string(counter++));
        std::filesystem::create_directories(path_);
    }
    ~TempDir() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }
    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    const std::filesystem::path& path() const noexcept { return path_; }
    std::filesystem::path operator/(const std::string& name) const { return path_ / name; }

private:
    std::filesystem::path path_;
};

inline std::string readFile(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

inline void writeFile(const std::filesystem::path& file, const std::string& content) {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out << content;
}

}  // namespace game::test
