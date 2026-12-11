// balance_sim [runs=500] [firstSeed=1] [dataDir]
// Plays the greedy bot through `runs` whole runs (seeds firstSeed, firstSeed+1, ...) with the real data files,
// through the same controllers and scene stack the game uses, and prints the win rate and the stage-of-death
// histogram.

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <map>
#include <string>
#include <system_error>
#include <vector>

#include "GreedyBot.h"
#include "HeadlessGame.h"
#include "game/infra/GameServices.h"

namespace {

namespace fs = std::filesystem;

constexpr float kFrameSeconds = 0.25f;  // animations do not change the outcome; long frames just run faster
constexpr long kMaxFramesPerRun = 2000000;

// Scratch directory for save.json/settings.json, removed on exit.
class ScratchDir final {
public:
    ScratchDir()
        : path_(fs::temp_directory_path() /
                ("oop_game_balance_sim_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {
        fs::create_directories(path_);
    }
    ~ScratchDir() {
        std::error_code ignored;
        fs::remove_all(path_, ignored);
    }
    ScratchDir(const ScratchDir&) = delete;
    ScratchDir& operator=(const ScratchDir&) = delete;
    const fs::path& path() const noexcept { return path_; }

private:
    fs::path path_;
};

}  // namespace

int main(int argc, char** argv) {
    try {
        const int runs = argc > 1 ? std::stoi(argv[1]) : 500;
        const auto firstSeed = static_cast<std::uint32_t>(argc > 2 ? std::stoul(argv[2]) : 1UL);
        const fs::path dataDir = argc > 3 ? fs::u8path(argv[3]) : fs::u8path(GAME_DATA_DIR);

        const auto game = game::infra::GameServices::load(dataDir);
        const ScratchDir scratch;
        game::sim::GreedyBot bot(game->content());

        int wins = 0;
        int unfinished = 0;
        std::map<int, int> deaths;  // stage -> runs lost there
        std::vector<std::uint32_t> winningSeeds;
        for (int i = 0; i < runs; ++i) {
            const std::uint32_t seed = firstSeed + static_cast<std::uint32_t>(i);
            game::sim::HeadlessGame headless(*game, dataDir, scratch.path(), seed, bot, kFrameSeconds);
            if (!headless.playRun(kMaxFramesPerRun)) {
                ++unfinished;
                continue;
            }
            const game::sim::RunLog& log = headless.log();
            if (*log.finalStatus == game::core::RunStatus::Won) {
                ++wins;
                winningSeeds.push_back(seed);
            } else {
                ++deaths[log.finalStage];
            }
        }

        std::printf("Greedy bot, %d runs (seeds %u..%u)\n", runs, firstSeed,
                    firstSeed + static_cast<std::uint32_t>(runs) - 1U);
        std::printf("Win rate: %d/%d = %.1f%%\n", wins, runs, runs > 0 ? 100.0 * wins / runs : 0.0);
        if (unfinished > 0) std::printf("Unfinished (frame budget hit): %d\n", unfinished);
        std::printf("Stage of death:\n");
        for (int stage = 1; stage <= 10; ++stage) {
            const int count = deaths.count(stage) != 0 ? deaths.at(stage) : 0;
            std::printf("  stage %2d: %4d  %s\n", stage, count, std::string(static_cast<std::size_t>(count * 60 / std::max(runs, 1)), '#').c_str());
        }
        std::printf("First winning seeds:");
        for (std::size_t i = 0; i < winningSeeds.size() && i < 10; ++i) std::printf(" %u", winningSeeds[i]);
        std::printf("\n");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "balance_sim: %s\n", error.what());
        return 1;
    }
}
