#pragma once

#include "widgets/Widget.h"

#include <string>
#include <utility>

namespace game::ui {

enum class ButtonStyle { Normal, Primary, Danger };

// Clickable labelled box. handle() returns true on the frame the button is clicked (press + release
// inside, enabled); disabled buttons are drawn greyed and never fire.
class Button final : public Widget {
public:
    Button() = default;
    Button(std::string label, const app::Rect& bounds, ButtonStyle style = ButtonStyle::Normal);

    void draw(const ResourceCache& res) const override;
    bool handle(const app::InputSnapshot& input) override;

    const std::string& label() const noexcept { return label_; }
    void setLabel(std::string label) { label_ = std::move(label); }
    void setSelected(bool selected) noexcept { selected_ = selected; }

private:
    std::string label_;
    ButtonStyle style_ = ButtonStyle::Normal;
    bool hovered_ = false;
    bool armed_ = false;  // pressed inside, waiting for the release
    bool selected_ = false;
};

}  // namespace game::ui
