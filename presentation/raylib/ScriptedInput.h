#pragma once

#include "IInputSource.h"

#include <cstddef>
#include <string>
#include <vector>

namespace game::ui {

// Script mode: `oop_game.exe --script <file> [--seed N]` replays a text script instead of reading the real
// mouse/keyboard, so screens can be checked and captured without touching the user's devices. Time advances
// by a fixed 1/60 s per frame, so a script always produces the same frames. One command per line
// (coordinates are virtual 1280x720 pixels, `#` starts a comment):
//   wait <sec>                   let the game run
//   move <x> <y>                 move the pointer (hover)
//   click <x> <y>                left press + release
//   rclick <x> <y>               right click
//   drag <x1> <y1> <x2> <y2> [sec]   press, glide (default 0.4 s), release
//   press <x> <y> / release <x> <y>  hold the left button across other commands (e.g. a shot mid-drag)
//   key <NAME>                   ESC, ENTER, E, 1..9, F11
//   shot <path.png>              save the frame (relative paths: current directory)
//   quit                         close the game (also happens at the end of the script)
class ScriptedInput final : public IInputSource {
public:
    // Throws std::runtime_error naming the file and line on an unreadable file or a malformed command.
    explicit ScriptedInput(const std::filesystem::path& scriptFile);

    app::InputSnapshot poll() override;
    float frameSeconds() const override { return kFrameSeconds; }
    bool quitRequested() const override { return quit_; }
    bool takeFullscreenToggle() override;
    std::optional<std::filesystem::path> takeScreenshotRequest() override;
    std::optional<app::Vec2> virtualCursor() const override { return mouse_; }

    static constexpr float kFrameSeconds = 1.0f / 60.0f;

private:
    // One frame of scripted input (a script line expands to one or more steps).
    struct Step {
        enum class Kind { Idle, Pointer, Key, Shot, Quit };
        Kind kind = Kind::Idle;
        app::Vec2 pos{};
        bool leftPressed = false;
        bool leftReleased = false;
        bool rightPressed = false;
        std::string key;
        std::filesystem::path shot;
    };

    void parseLine(const std::string& line, int lineNumber, const std::string& fileName);
    void addWait(float seconds);
    void addPointer(app::Vec2 pos, bool pressed = false, bool released = false, bool right = false);

    std::vector<Step> steps_;
    std::size_t next_ = 0;
    app::Vec2 mouse_{640.0f, 360.0f};
    bool leftDown_ = false;
    bool quit_ = false;
    bool fullscreenToggle_ = false;
    std::optional<std::filesystem::path> shot_;
};

}  // namespace game::ui
