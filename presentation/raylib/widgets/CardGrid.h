#pragma once

#include "widgets/Button.h"
#include "widgets/Widget.h"

#include <optional>
#include <vector>

namespace game::core {
class Card;
}

namespace game::ui {

// Paged grid of card faces (Composite: built from CardWidgets + two paging Buttons). Used by the deck view,
// the rest-site smith list and the shop's card removal. handle() reports a click via takeClicked().
// The mouse wheel turns pages; the hovered card is drawn enlarged on top.
class CardGrid final : public Widget {
public:
    explicit CardGrid(const app::Rect& area);

    void setCards(std::vector<const core::Card*> cards);  // non-owning; caller keeps them alive while shown
    void draw(const ResourceCache& res) const override;
    bool handle(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    std::optional<std::size_t> takeClicked() noexcept;  // index into the vector given to setCards
    std::optional<std::size_t> hovered() const noexcept { return hovered_; }  // same indexing as takeClicked()
    std::optional<app::Rect> hoveredCell() const noexcept;                    // screen rect of the hovered card
    void setHoverZoom(bool zoom) noexcept { hoverZoom_ = zoom; }
    void setSelectable(bool selectable) noexcept { selectable_ = selectable; }  // false: browse only, no clicks
    std::size_t size() const noexcept { return cards_.size(); }

private:
    std::size_t columns() const noexcept;
    std::size_t perPage() const noexcept;
    std::size_t pageCount() const noexcept;
    app::Rect cellRect(std::size_t slotOnPage) const noexcept;

    std::vector<const core::Card*> cards_;
    std::size_t page_ = 0;
    std::optional<std::size_t> hovered_;
    std::optional<std::size_t> clicked_;
    Button previous_;
    Button next_;
    bool hoverZoom_ = true;
    bool selectable_ = true;
    float zoom_ = 0.0f;  // 0..1 eased while a card is hovered
};

}  // namespace game::ui
