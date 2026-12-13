#pragma once

#include "AudioDevice.h"
#include "IInputSource.h"
#include "RaylibWindow.h"
#include "ResourceCache.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>

namespace game::app {
class SceneManager;
}

namespace game::ui {

// Composition root + main loop. Member order is construction order and the reverse of destruction order:
// window -> audio -> resources -> world (data services, run, scenes), so every scene and every font/sound
// is released before CloseAudioDevice()/CloseWindow().
class GameApp final {
public:
    // `input` decides where input comes from (real devices or a script); `fixedSeed` replaces the random
    // seed of new runs (script mode: reproducible screens).
    GameApp(std::filesystem::path exeDir, std::unique_ptr<IInputSource> input,
            std::optional<std::uint32_t> fixedSeed = std::nullopt);
    ~GameApp();
    GameApp(const GameApp&) = delete;
    GameApp& operator=(const GameApp&) = delete;

    // Loads the data and runs until the window closes or a scene quits. A DataLoadError shows the error
    // screen instead of the menu. Returns the process exit code.
    int run();

private:
    struct World;  // data services + run + scene stack (only exists when the data loaded)

    void loop(app::SceneManager& scenes);
    void drawFrame(const app::SceneManager& scenes) const;
    void captureScreenshot(const std::filesystem::path& target) const;  // empty = auto-named

    std::filesystem::path exeDir_;
    std::unique_ptr<IInputSource> input_;  // composition; polymorphic (RaylibInput / ScriptedInput)
    std::optional<std::uint32_t> fixedSeed_;
    RaylibWindow window_;
    AudioDevice audio_;
    ResourceCache resources_;
    std::unique_ptr<World> world_;
};

}  // namespace game::ui
