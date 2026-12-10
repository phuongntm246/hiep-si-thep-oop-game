#pragma once

#include <raylib.h>

#include <string>

namespace game::ui {

class ResourceCache;

// Short-lived message banner ("Không đủ năng lượng", "Không đủ Vàng", ...). Pure view state: the text
// comes from game::app::text, the scene decides when to show it.
class Toast final {
public:
    void show(std::string message, Color color, float seconds = 2.0f);
    void update(float dtSeconds) noexcept;
    void draw(const ResourceCache& res, float centerY) const;
    bool visible() const noexcept { return remaining_ > 0.0f && !message_.empty(); }

private:
    std::string message_;
    Color color_{255, 255, 255, 255};
    float remaining_ = 0.0f;
    float total_ = 1.0f;
};

}  // namespace game::ui
