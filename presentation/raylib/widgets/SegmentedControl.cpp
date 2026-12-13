#include "widgets/SegmentedControl.h"

#include "Draw.h"
#include "widgets/Decor.h"

#include <utility>

namespace game::ui {

SegmentedControl::SegmentedControl(std::vector<std::string> options, const app::Rect& bounds, std::size_t selected)
    : Widget(bounds), options_(std::move(options)), selected_(0), hovered_(options_.size()) {
    setSelected(selected);
}

void SegmentedControl::setSelected(std::size_t index) noexcept {
    if (index < options_.size()) {
        selected_ = index;
    }
}

app::Rect SegmentedControl::segment(std::size_t index) const noexcept {
    const app::Rect& b = bounds();
    const float width = options_.empty() ? b.width : b.width / static_cast<float>(options_.size());
    return app::Rect{b.x + width * static_cast<float>(index), b.y, width, b.height};
}

bool SegmentedControl::handle(const app::InputSnapshot& input) {
    hovered_ = options_.size();
    for (std::size_t i = 0; i < options_.size(); ++i) {
        if (segment(i).contains(input.mouse)) {
            hovered_ = i;
        }
    }
    if (enabled() && input.leftPressed && hovered_ < options_.size() && hovered_ != selected_) {
        selected_ = hovered_;
        return true;
    }
    return false;
}

void SegmentedControl::draw(const ResourceCache& res) const {
    const Rectangle whole = draw::rl(bounds());
    DrawRectangleRounded(Rectangle{whole.x + 2.0f, whole.y + 4.0f, whole.width, whole.height}, 0.5f, 10, Color{0, 0, 0, 110});
    DrawRectangleRounded(whole, 0.5f, 10, Color{30, 32, 48, 255});
    for (std::size_t i = 0; i < options_.size(); ++i) {
        const app::Rect cell = segment(i);
        const Rectangle inner{cell.x + 4.0f, cell.y + 4.0f, cell.width - 8.0f, cell.height - 8.0f};
        const bool chosen = i == selected_;
        if (chosen) {
            draw::gradientRounded(app::Rect{inner.x, inner.y, inner.width, inner.height}, inner.height * 0.25f,
                                  Color{216, 160, 64, 255}, Color{150, 92, 30, 255});
        } else if (i == hovered_ && enabled()) {
            DrawRectangleRounded(inner, 0.5f, 10, Color{58, 62, 92, 255});
        }
        decor::shadowText(res, FontRole::Body, options_[i],
                          Vector2{cell.x + cell.width / 2.0f, cell.y + cell.height / 2.0f - 1.0f},
                          chosen ? Color{255, 250, 236, 255} : theme::textDim);
    }
    DrawRectangleRoundedLinesEx(whole, 0.5f, 10, 1.5f, Color{150, 158, 210, 150});
}

}  // namespace game::ui
