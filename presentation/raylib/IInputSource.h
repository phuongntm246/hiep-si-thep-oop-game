#pragma once

#include <game/app/Geometry.h>
#include <game/app/InputSnapshot.h>

#include <filesystem>
#include <optional>

namespace game::ui {

// Where a frame of input comes from (Abstraction + Polymorphism): the real devices (RaylibInput) or a
// recorded script (ScriptedInput, used for headless visual checks). GameApp only knows this interface.
class IInputSource {
public:
    virtual ~IInputSource() = default;

    virtual app::InputSnapshot poll() = 0;      // once per frame, in virtual 1280x720 coordinates
    virtual float frameSeconds() const = 0;     // time step of this frame
    virtual bool quitRequested() const = 0;     // the source wants the game to close
    virtual bool takeFullscreenToggle() = 0;    // F11, true once
    // A screenshot to save after this frame is drawn; an empty path means "auto-named in <exe>/screenshots".
    virtual std::optional<std::filesystem::path> takeScreenshotRequest() = 0;
    // Pointer to draw on screen when the OS cursor is not the one driving the game.
    virtual std::optional<app::Vec2> virtualCursor() const = 0;

protected:
    IInputSource() = default;
    IInputSource(const IInputSource&) = default;
    IInputSource& operator=(const IInputSource&) = default;
};

}  // namespace game::ui
