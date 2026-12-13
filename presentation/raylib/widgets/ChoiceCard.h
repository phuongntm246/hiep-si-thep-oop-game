#pragma once

#include "widgets/Decor.h"
#include "widgets/Widget.h"

#include <string>

namespace game::ui {

// Large illustrated option ("Nghỉ ngơi" / "Rèn bài", treasure options). Texts come from the controller; a
// disabled card is dimmed and shows why. handle() returns true on click; what the choice does is the
// controller's business.
class ChoiceCard final : public Widget {
public:
    struct Content {
        decor::Icon icon = decor::Icon::Relic;
        Color accent{240, 196, 80, 255};
        std::string title;
        std::string body;
        std::string footer;          // highlighted line (e.g. the exact heal amount)
        std::string disabledReason;  // shown instead of the footer while disabled
        std::string artName;         // painted picture for the medallion (ResourceCache::art); empty = `icon`
    };

    ChoiceCard(Content content, const app::Rect& bounds);

    void draw(const ResourceCache& res) const override;
    bool handle(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;

    void setContent(Content content);
    void setSelected(bool selected) noexcept { selected_ = selected; }
    void setReveal(float reveal) noexcept { reveal_ = reveal; }  // 0 = hidden .. 1 = in place

private:
    Content content_;
    bool hovered_ = false;
    bool selected_ = false;
    float lift_ = 0.0f;  // 0..1 eased hover
    float reveal_ = 1.0f;
};

}  // namespace game::ui
