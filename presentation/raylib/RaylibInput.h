#pragma once

#include "IInputSource.h"

namespace game::ui {

// Adapter: polls raylib once per frame and builds the library-independent InputSnapshot the scenes consume.
// The mouse is mapped back through the letterboxed Viewport, so scenes always see 1280x720 coordinates.
class RaylibInput final : public IInputSource {
public:
    app::InputSnapshot poll() override;
    float frameSeconds() const override;
    bool quitRequested() const override { return false; }
    bool takeFullscreenToggle() override;
    std::optional<std::filesystem::path> takeScreenshotRequest() override;  // F12
    std::optional<app::Vec2> virtualCursor() const override { return std::nullopt; }
};

}  // namespace game::ui
