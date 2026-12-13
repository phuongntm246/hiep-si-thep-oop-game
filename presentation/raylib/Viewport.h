#pragma once

#include <game/app/Geometry.h>

#include <algorithm>

namespace game::ui {

// Letterboxed mapping of the virtual 1280x720 screen into a window of any size (drawing and mouse agree).
struct Viewport {
    float scale = 1.0f;
    float offsetX = 0.0f;
    float offsetY = 0.0f;

    static Viewport fit(int windowWidth, int windowHeight) noexcept {
        Viewport v;
        v.scale = std::max(0.1f, std::min(static_cast<float>(windowWidth) / app::kScreenWidth,
                                          static_cast<float>(windowHeight) / app::kScreenHeight));
        v.offsetX = (static_cast<float>(windowWidth) - app::kScreenWidth * v.scale) / 2.0f;
        v.offsetY = (static_cast<float>(windowHeight) - app::kScreenHeight * v.scale) / 2.0f;
        return v;
    }
    app::Vec2 toVirtual(float windowX, float windowY) const noexcept {
        return {(windowX - offsetX) / scale, (windowY - offsetY) / scale};
    }
};

}  // namespace game::ui
