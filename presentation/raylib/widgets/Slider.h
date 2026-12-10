#pragma once

#include "widgets/Widget.h"

#include <string>

namespace game::ui {

// Horizontal slider over [min, max] snapped to `step`. handle() returns true while the value changes;
// the scene forwards value() to its controller (the controller validates and stores it).
class Slider final : public Widget {
public:
    Slider(std::string label, const app::Rect& track, float min, float max, float step, float value);

    void draw(const ResourceCache& res) const override;
    bool handle(const app::InputSnapshot& input) override;

    float value() const noexcept { return value_; }
    void setValue(float value) noexcept;
    bool dragging() const noexcept { return dragging_; }

private:
    float valueAt(float mouseX) const noexcept;

    std::string label_;
    float min_;
    float max_;
    float step_;
    float value_;
    bool dragging_ = false;
    bool hovered_ = false;
};

}  // namespace game::ui
