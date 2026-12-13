#pragma once

#include "widgets/Widget.h"

#include <string>
#include <utility>

namespace game::ui {

enum class ButtonStyle { Normal, Primary, Danger };

// Clickable labelled box. handle() returns true on the frame the button is clicked (press + release
// inside, enabled); disabled buttons are drawn greyed, never fire and explain why on hover.
class Button final : public Widget {
public:
    Button() = default;
    Button(std::string label, const app::Rect& bounds, ButtonStyle style = ButtonStyle::Normal);

    void draw(const ResourceCache& res) const override;
    bool handle(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;

    const std::string& label() const noexcept { return label_; }
    void setLabel(std::string label) { label_ = std::move(label); }
    void setSelected(bool selected) noexcept { selected_ = selected; }
    void setDisabledReason(std::string reason) { disabledReason_ = std::move(reason); }  // tooltip while disabled
    void setReveal(float reveal) noexcept { reveal_ = reveal; }  // 0 = hidden .. 1 = in place (stagger-in)

private:
    std::string label_;
    std::string disabledReason_;
    ButtonStyle style_ = ButtonStyle::Normal;
    bool hovered_ = false;
    bool armed_ = false;  // pressed inside, waiting for the release
    bool selected_ = false;
    float hoverGlow_ = 0.0f;  // 0..1, eased towards the hover state
    float reveal_ = 1.0f;
    app::Vec2 mouse_{};
};

}  // namespace game::ui
