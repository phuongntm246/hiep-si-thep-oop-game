#include "GameApp.h"

#include "Draw.h"
#include "FileBytes.h"
#include "RaylibInput.h"
#include "SceneLoader.h"
#include "scenes/ErrorScene.h"

#include <game/app/ActiveRun.h>
#include <game/app/AppServices.h>
#include <game/app/SceneManager.h>
#include <game/app/UiText.h>
#include <game/infra/GameServices.h>
#include <game/infra/data/DataLoadError.h>
#include <game/infra/save/SaveManager.h>
#include <game/infra/save/SettingsStore.h>

#include <raylib.h>
#include <rlgl.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <random>
#include <string>
#include <utility>

namespace game::ui {

namespace {

constexpr float kMaxFrameSeconds = 0.1f;  // a dragged/blocked window must not fast-forward animations

std::uint32_t freshSeed() {
    const auto ticks = static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
    return std::random_device{}() ^ static_cast<std::uint32_t>(ticks) ^ static_cast<std::uint32_t>(ticks >> 32);
}

std::string describe(const infra::DataLoadError& error) {
    std::string text = error.what();
    if (!error.file().empty()) {
        text = "Tệp: " + error.file() + (error.pointer().empty() ? "" : "  (" + error.pointer() + ")") + "\n" + text;
    }
    return text + "\nHãy kiểm tra thư mục data/ cạnh tệp chạy rồi mở lại trò chơi.";
}

}  // namespace

// Everything that needs the data files. Members are destroyed bottom-up: scenes (whose controllers borrow the
// run and services) first, the GameServices last.
struct GameApp::World {
    World(const std::filesystem::path& exeDir, const ResourceCache& res, AudioDevice& audio)
        : game(infra::GameServices::load(exeDir / "data")),
          saves(exeDir / "save.json", game->content()),
          settingsStore(exeDir / "settings.json", exeDir / "data" / "settings.default.json"),
          settings(settingsStore.load()),
          services{*game, saves, settingsStore, settings, &freshSeed},
          loader(SceneContext{services, run, res, audio}),
          scenes(loader) {}

    std::unique_ptr<infra::GameServices> game;
    infra::SaveManager saves;
    infra::SettingsStore settingsStore;
    infra::GameSettings settings;
    app::AppServices services;
    app::ActiveRun run;
    SceneLoader loader;
    app::SceneManager scenes;
};

GameApp::GameApp(std::filesystem::path exeDir)
    : exeDir_(std::move(exeDir)),
      window_(static_cast<int>(app::kScreenWidth), static_cast<int>(app::kScreenHeight), app::text::kGameTitle),
      audio_(),
      resources_(exeDir_ / "assets", audio_.ready()) {}

GameApp::~GameApp() = default;

int GameApp::run() {
    try {
        world_ = std::make_unique<World>(exeDir_, resources_, audio_);
    } catch (const infra::DataLoadError& error) {
        ErrorSceneFactory errors(resources_, describe(error));
        app::SceneManager scenes(errors);
        scenes.push(app::SceneId::MainMenu);
        loop(scenes);
        return 1;
    }
    audio_.setMasterVolume(world_->settings.masterVolume());
    world_->scenes.push(app::SceneId::MainMenu);
    loop(world_->scenes);
    return 0;
}

void GameApp::loop(app::SceneManager& scenes) {
    scenes.applyPending();
    while (!window_.closeRequested() && !scenes.quitRequested() && !scenes.empty()) {
        const app::InputSnapshot input = RaylibInput::poll();
        scenes.handleInput(input);
        scenes.update(std::min(GetFrameTime(), kMaxFrameSeconds));

        BeginDrawing();
        ClearBackground(theme::background);
        scenes.draw();
        if (IsKeyPressed(KEY_F12)) {
            captureScreenshot();
        }
        EndDrawing();

        scenes.applyPending();
    }
}

void GameApp::captureScreenshot() const {
    rlDrawRenderBatchActive();  // flush queued geometry so the back buffer holds the whole frame
    Image image = LoadImageFromScreen();
    int size = 0;
    unsigned char* png = ExportImageToMemory(image, ".png", &size);
    UnloadImage(image);
    if (png == nullptr) {
        return;
    }
    const std::filesystem::path folder = exeDir_ / "screenshots";
    std::error_code ec;
    std::filesystem::create_directories(folder, ec);
    const std::time_t now = std::time(nullptr);
    char stamp[32];
    std::strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", std::localtime(&now));
    std::filesystem::path file = folder / (std::string("screenshot-") + stamp + ".png");
    for (int n = 2; std::filesystem::exists(file); ++n) {
        file = folder / (std::string("screenshot-") + stamp + "-" + std::to_string(n) + ".png");
    }
    try {
        writeFileBytes(file, png, static_cast<std::size_t>(size));
    } catch (const std::exception&) {
        // A failed screenshot must never end the game.
    }
    MemFree(png);
}

}  // namespace game::ui
