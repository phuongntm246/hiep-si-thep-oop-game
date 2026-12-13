#pragma once

#include "widgets/Widget.h"

#include <cstddef>
#include <string>
#include <vector>

namespace game::ui {

// One pill split into mutually exclusive options (speed 0,5x / 1x / 2x, deck filter tabs).
// handle() returns true on the frame the selection changes; the scene forwards selected() to its controller.
class SegmentedControl final : public Widget {
public:
    SegmentedControl(std::vector<std::string> options, const app::Rect& bounds, std::size_t selected = 0);

    void draw(const ResourceCache& res) const override;
    bool handle(const app::InputSnapshot& input) override;

    std::size_t selected() const noexcept { return selected_; }
    void setSelected(std::size_t index) noexcept;  // out of range: ignored

private:
    app::Rect segment(std::size_t index) const noexcept;

    std::vector<std::string> options_;
    std::size_t selected_;
    std::size_t hovered_;  // == options_.size() when none
};

}  // namespace game::ui
