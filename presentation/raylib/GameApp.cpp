#include "GameApp.h"

#include "Draw.h"
#include "FileBytes.h"
#include "Viewport.h"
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
#include <functional>
#include <random>
#include <string>
#include <utility>

namespace game::ui {

namespace {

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
    World(const std::filesystem::path& exeDir, const ResourceCache& res, AudioDevice& audio,
          std::function<std::uint32_t()> seedSource)
        : game(infra::GameServices::load(exeDir / "data")),
          saves(exeDir / "save.json", game->content()),
          settingsStore(exeDir / "settings.json", exeDir / "data" / "settings.default.json"),
          settings(settingsStore.load()),
          services{*game, saves, settingsStore, settings, std::move(seedSource)},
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

GameApp::GameApp(std::filesystem::path exeDir, std::unique_ptr<IInputSource> input,
                 std::optional<std::uint32_t> fixedSeed)
    : exeDir_(std::move(exeDir)),
      input_(std::move(input)),
      fixedSeed_(fixedSeed),
      window_(static_cast<int>(app::kScreenWidth), static_cast<int>(app::kScreenHeight), app::text::kGameTitle),
      audio_(),
      resources_(exeDir_ / "assets", audio_.ready()) {
    SetWindowState(FLAG_WINDOW_RESIZABLE);
    SetWindowMinSize(640, 360);
}

GameApp::~GameApp() = default;

int GameApp::run() {
    try {
        std::function<std::uint32_t()> seedSource = &freshSeed;
        if (fixedSeed_) {
            seedSource = [seed = *fixedSeed_] { return seed; };
        }
        world_ = std::make_unique<World>(exeDir_, resources_, audio_, std::move(seedSource));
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
    while (!window_.closeRequested() && !input_->quitRequested() && !scenes.quitRequested() && !scenes.empty()) {
        const app::InputSnapshot input = input_->poll();
        if (input_->takeFullscreenToggle()) {
            ToggleBorderlessWindowed();
        }
        scenes.handleInput(input);
        scenes.update(input_->frameSeconds());

        BeginDrawing();
        drawFrame(scenes);
        if (const auto shot = input_->takeScreenshotRequest()) {
            captureScreenshot(*shot);
        }
        EndDrawing();

        scenes.applyPending();
    }
}

// The scenes draw in virtual 1280x720 coordinates; a camera scales that into the window (letterboxed).
void GameApp::drawFrame(const app::SceneManager& scenes) const {
    const Viewport view = Viewport::fit(GetScreenWidth(), GetScreenHeight());
    ClearBackground(BLACK);
    Camera2D camera{};
    camera.offset = Vector2{view.offsetX, view.offsetY};
    camera.zoom = view.scale;
    BeginMode2D(camera);
    DrawRectangle(0, 0, static_cast<int>(app::kScreenWidth), static_cast<int>(app::kScreenHeight), theme::background);
    scenes.draw();
    if (const auto cursor = input_->virtualCursor()) {
        const Vector2 tip{cursor->x, cursor->y};
        DrawTriangle(tip, Vector2{tip.x + 5.0f, tip.y + 19.0f}, Vector2{tip.x + 15.0f, tip.y + 13.0f}, BLACK);
        DrawTriangle(Vector2{tip.x + 2.0f, tip.y + 4.0f}, Vector2{tip.x + 6.0f, tip.y + 15.5f},
                     Vector2{tip.x + 11.5f, tip.y + 12.0f}, RAYWHITE);
    }
    EndMode2D();
    // Letterbox bars hide anything a scene drew past the virtual screen.
    const int w = GetScreenWidth();
    const int h = GetScreenHeight();
    DrawRectangle(0, 0, static_cast<int>(view.offsetX), h, BLACK);
    DrawRectangle(w - static_cast<int>(view.offsetX), 0, static_cast<int>(view.offsetX), h, BLACK);
    DrawRectangle(0, 0, w, static_cast<int>(view.offsetY), BLACK);
    DrawRectangle(0, h - static_cast<int>(view.offsetY), w, static_cast<int>(view.offsetY), BLACK);
}

void GameApp::captureScreenshot(const std::filesystem::path& target) const {
    rlDrawRenderBatchActive();  // flush queued geometry so the back buffer holds the whole frame
    Image image = LoadImageFromScreen();
    int size = 0;
    unsigned char* png = ExportImageToMemory(image, ".png", &size);
    UnloadImage(image);
    if (png == nullptr) {
        return;
    }
    std::error_code ec;
    if (!target.empty()) {
        if (target.has_parent_path()) {
            std::filesystem::create_directories(target.parent_path(), ec);
        }
        try {
            writeFileBytes(target, png, static_cast<std::size_t>(size));
        } catch (const std::exception&) {
            // A failed screenshot must never end the game.
        }
        MemFree(png);
        return;
    }
    const std::filesystem::path folder = exeDir_ / "screenshots";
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
