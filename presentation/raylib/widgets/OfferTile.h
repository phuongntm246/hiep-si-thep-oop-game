#pragma once

#include "widgets/Widget.h"

#include <raylib.h>

#include <string>

namespace game::ui {

// One shop shelf item (or the card-removal service): kind, name, description, price; greyed and stamped when
// sold/used.
// Clicking only reports the click; the Shop decides whether the purchase succeeds.
class OfferTile final : public Widget {
public:
    struct Content {
        std::string kind;
        std::string name;
        std::string description;
        int price = 0;
        bool sold = false;
        Color accent{255, 255, 255, 255};
        bool affordable = true;  // from the controller; an unaffordable price is drawn in red
        std::string soldLabel;   // stamp over a sold/used tile ("Đã bán" / "Đã dùng")
    };

    OfferTile(Content content, const app::Rect& bounds);

    void draw(const ResourceCache& res) const override;
    bool handle(const app::InputSnapshot& input) override;
    void setContent(Content content);

private:
    Content content_;
    bool hovered_ = false;
};

}  // namespace game::ui
