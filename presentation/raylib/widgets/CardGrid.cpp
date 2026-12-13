#include "widgets/CardGrid.h"

#include "Draw.h"
#include "widgets/CardWidget.h"
#include "widgets/Decor.h"

#include <algorithm>
#include <string>
#include <utility>

namespace game::ui {

namespace {

constexpr float kCellWidth = 132.0f;
constexpr float kCellHeight = 186.0f;
constexpr float kGap = 16.0f;
constexpr float kPagerHeight = 44.0f;
constexpr float kZoom = 1.3f;

}  // namespace

CardGrid::CardGrid(const app::Rect& area)
    : Widget(area),
      previous_("« Trước", app::Rect{area.x, area.y + area.height - kPagerHeight, 130.0f, kPagerHeight}),
      next_("Sau »", app::Rect{area.x + area.width - 130.0f, area.y + area.height - kPagerHeight, 130.0f,
                               kPagerHeight}) {}

void CardGrid::setCards(std::vector<const core::Card*> cards) {
    cards_ = std::move(cards);
    page_ = std::min(page_, pageCount() - 1);
    hovered_.reset();
    clicked_.reset();
}

std::size_t CardGrid::columns() const noexcept {
    return static_cast<std::size_t>(std::max(1.0f, (bounds().width + kGap) / (kCellWidth + kGap)));
}

std::size_t CardGrid::perPage() const noexcept {
    const auto rows = static_cast<std::size_t>(
        std::max(1.0f, (bounds().height - kPagerHeight - 10.0f + kGap) / (kCellHeight + kGap)));
    return columns() * rows;
}

std::size_t CardGrid::pageCount() const noexcept {
    return std::max<std::size_t>(1, (cards_.size() + perPage() - 1) / perPage());
}

app::Rect CardGrid::cellRect(std::size_t slotOnPage) const noexcept {
    const app::Rect& r = bounds();
    const std::size_t cols = columns();
    const float used = static_cast<float>(cols) * (kCellWidth + kGap) - kGap;
    const float left = r.x + (r.width - used) / 2.0f;
    const std::size_t col = slotOnPage % cols;
    const std::size_t row = slotOnPage / cols;
    return app::Rect{left + static_cast<float>(col) * (kCellWidth + kGap),
                     r.y + static_cast<float>(row) * (kCellHeight + kGap), kCellWidth, kCellHeight};
}

bool CardGrid::handle(const app::InputSnapshot& input) {
    hovered_.reset();
    const std::size_t first = page_ * perPage();
    const std::size_t last = std::min(cards_.size(), first + perPage());
    for (std::size_t i = first; i < last; ++i) {
        if (cellRect(i - first).contains(input.mouse)) {
            hovered_ = i;
        }
    }
    previous_.setEnabled(page_ > 0);
    next_.setEnabled(page_ + 1 < pageCount());
    // Raw wheel read: paging is pure view state, so it does not need to travel through InputSnapshot.
    const float wheel = bounds().contains(input.mouse) ? GetMouseWheelMove() : 0.0f;
    if (previous_.handle(input) || (wheel > 0.0f && page_ > 0)) {
        --page_;
        return true;
    }
    if (next_.handle(input) || (wheel < 0.0f && page_ + 1 < pageCount())) {
        ++page_;
        return true;
    }
    if (enabled() && selectable_ && input.leftPressed && hovered_) {
        clicked_ = hovered_;
        return true;
    }
    return false;
}

void CardGrid::update(float dtSeconds) {
    zoom_ += ((hovered_ ? 1.0f : 0.0f) - zoom_) * std::min(1.0f, dtSeconds * 14.0f);
    previous_.update(dtSeconds);
    next_.update(dtSeconds);
}

std::optional<std::size_t> CardGrid::takeClicked() noexcept { return std::exchange(clicked_, std::nullopt); }

std::optional<app::Rect> CardGrid::hoveredCell() const noexcept {
    if (!hovered_) return std::nullopt;
    return cellRect(*hovered_ - page_ * perPage());
}

void CardGrid::draw(const ResourceCache& res) const {
    const std::size_t first = page_ * perPage();
    const std::size_t last = std::min(cards_.size(), first + perPage());
    for (std::size_t i = first; i < last; ++i) {
        if (hovered_ == i && hoverZoom_) {
            continue;  // drawn enlarged after the others
        }
        CardWidget card(*cards_[i], cellRect(i - first));
        card.setHighlighted(hovered_ == i && enabled() && selectable_);
        card.draw(res);
    }
    if (pageCount() > 1) {
        previous_.draw(res);
        next_.draw(res);
        const app::Rect& r = bounds();
        draw::textCentered(res, FontRole::Body,
                           "Trang " + std::to_string(page_ + 1) + "/" + std::to_string(pageCount()),
                           Vector2{r.x + r.width / 2.0f, r.y + r.height - kPagerHeight / 2.0f}, theme::textDim);
    }
    if (hovered_ && hoverZoom_ && *hovered_ >= first && *hovered_ < last) {
        app::Rect cell = decor::scaled(cellRect(*hovered_ - first), 1.0f + (kZoom - 1.0f) * zoom_);
        cell.x = std::clamp(cell.x, 6.0f, app::kScreenWidth - cell.width - 6.0f);
        cell.y = std::clamp(cell.y, 6.0f, app::kScreenHeight - cell.height - 6.0f);
        decor::glow(Vector2{cell.x + cell.width / 2.0f, cell.y + cell.height / 2.0f}, cell.width,
                    decor::alpha(theme::gold, 0.22f * zoom_));
        CardWidget card(*cards_[*hovered_], cell);
        card.setHighlighted(enabled() && selectable_);
        card.draw(res);
    }
}

}  // namespace game::ui
