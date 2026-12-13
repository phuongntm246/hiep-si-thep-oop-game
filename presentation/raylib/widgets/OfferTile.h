#pragma once

#include "widgets/Decor.h"
#include "widgets/Widget.h"

#include <raylib.h>

#include <string>

namespace game::core {
class Card;
}

namespace game::ui {

// One shop shelf item (or the card-removal service): kind, name, description, price tag; dimmed and stamped
// when sold/used. A card offer shows the card face itself.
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
        decor::Icon icon = decor::Icon::Relic;
        const core::Card* card = nullptr;  // non-owning preview of a card offer; null for other goods
        std::string iconName;              // the item's own icon asset; empty = the generic `icon`
        std::string artName;               // painted picture for an item without its own icon; empty = icon
    };

    OfferTile(Content content, const app::Rect& bounds);

    void draw(const ResourceCache& res) const override;
    bool handle(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void setContent(Content content);
    void reject() noexcept { shake_ = 1.0f; }  // a refused purchase jolts the tile
    void setReveal(float reveal) noexcept { reveal_ = reveal; }
    bool hovered() const noexcept { return hovered_; }

private:
    void drawPriceTag(const ResourceCache& res, const app::Rect& tag) const;

    Content content_;
    bool hovered_ = false;
    float lift_ = 0.0f;   // 0..1 eased hover
    float shake_ = 0.0f;  // 1 -> 0 after reject()
    float reveal_ = 1.0f;
};

}  // namespace game::ui
