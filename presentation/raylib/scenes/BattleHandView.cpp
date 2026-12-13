#include "scenes/BattleHandView.h"

#include "Draw.h"
#include "widgets/CardWidget.h"

#include <game/core/Card.h>
#include <game/core/CombatEngine.h>
#include <game/core/DeckManager.h>

#include <algorithm>
#include <cmath>

namespace game::ui {

namespace {

using Mode = app::BattleInputController::Mode;

constexpr float kCardW = app::BattleLayout::kCardWidth;
constexpr float kCardH = app::BattleLayout::kCardHeight;
constexpr float kHoverScale = 1.36f;
constexpr float kGhostSeconds = 0.34f;
constexpr float kDealStagger = 0.07f;
constexpr Color kPlayableGlow{110, 232, 214, 210};

Vector2 centerOf(const app::Rect& r) { return Vector2{r.x + r.width / 2.0f, r.y + r.height / 2.0f}; }

}  // namespace

void BattleHandView::update(float dtSeconds, const app::BattleController& battle, app::Vec2 mouse, bool visible) {
    const core::CombatEngine& engine = battle.engine();
    const core::DeckManager& deck = engine.deck();
    const app::BattleLayout& layout = battle.layout();
    const auto& input = battle.input();
    const std::vector<const core::Card*> hand = visible ? deck.cards(core::Pile::Hand) : std::vector<const core::Card*>{};

    // Cards that left the hand become ghosts flying to their new pile.
    const std::vector<const core::Card*> exhausted = deck.cards(core::Pile::Exhaust);
    for (const CardView& view : cards_) {
        if (std::find(hand.begin(), hand.end(), view.card) != hand.end()) {
            continue;
        }
        Ghost ghost;
        ghost.card = view.card;
        ghost.from = view.pos.value();
        ghost.rot = view.rot.value;
        ghost.scale = view.scale.value;
        ghost.exhaust = std::find(exhausted.begin(), exhausted.end(), view.card) != exhausted.end();
        ghost.to = ghost.exhaust ? Vector2{ghost.from.x, ghost.from.y - 70.0f} : centerOf(layout.discardPile());
        ghosts_.push_back(ghost);
    }
    // Rebuild in hand order, keeping the springs of cards that stayed; newcomers start on the draw pile.
    std::vector<CardView> next;
    next.reserve(hand.size());
    int newcomers = 0;
    for (const core::Card* card : hand) {
        const auto old = std::find_if(cards_.begin(), cards_.end(), [card](const CardView& v) { return v.card == card; });
        if (old != cards_.end()) {
            next.push_back(*old);
            continue;
        }
        CardView view;
        view.card = card;
        view.pos.snap(centerOf(layout.drawPile()));
        view.rot.snap(-50.0f);
        view.scale.snap(0.25f);
        view.delay = kDealStagger * static_cast<float>(newcomers++);
        next.push_back(view);
    }
    cards_ = std::move(next);

    const std::size_t count = cards_.size();
    interactive_ = visible && !battle.inputLocked();
    dragging_ = input.mode() == Mode::DraggingCard;
    active_ = visible && input.activeCard() && *input.activeCard() < count ? input.activeCard() : std::nullopt;
    if (active_) {
        lastActive_ = cards_[*active_].card;
    }
    hovered_.reset();
    if (interactive_ && input.mode() == Mode::Idle) {
        for (std::size_t i = count; i-- > 0;) {  // same order as the controller's hit-test: topmost first
            if (layout.handCard(i, count).contains(mouse)) {
                hovered_ = i;
                break;
            }
        }
    }

    for (std::size_t i = 0; i < count; ++i) {
        CardView& view = cards_[i];
        view.playable = engine.canPlay(i);
        view.shake.update(dtSeconds);
        if (view.delay > 0.0f) {
            view.delay -= dtSeconds;
            continue;
        }
        const app::Rect rest = layout.handCard(i, count);
        Vector2 target = centerOf(rest);
        float angle = layout.handCardAngle(i, count);
        float scale = 1.0f;
        float stiffness = 200.0f;
        if (hovered_ && *hovered_ != i) {
            // Neighbours make room for the enlarged card.
            const float distance = static_cast<float>(i) - static_cast<float>(*hovered_);
            target.x += (distance > 0.0f ? 1.0f : -1.0f) * 46.0f / std::fabs(distance);
        }
        if (hovered_ == i) {
            scale = kHoverScale;
            angle = 0.0f;
            target.y = app::kScreenHeight - kCardH * kHoverScale / 2.0f - 10.0f;
            stiffness = 320.0f;
        }
        if (active_ == i) {
            angle = 0.0f;
            if (dragging_ && !view.card->requiresTarget()) {
                // Follows the pointer, leaning into the movement.
                const app::Vec2 p = input.dragPos();
                target = Vector2{p.x, p.y};
                angle = std::clamp((p.x - lastDrag_.x) * 1.4f + view.rot.value * 0.8f, -16.0f, 16.0f);
                lastDrag_ = target;
                scale = 1.08f;
                stiffness = 520.0f;
            } else {
                // Targeted (or keyboard-selected) cards rise and wait while the arrow picks the target.
                scale = 1.16f;
                target.y = rest.y + kCardH / 2.0f - 78.0f;
                stiffness = 320.0f;
            }
        }
        view.pos.setTarget(target);
        view.rot.target = angle;
        view.scale.target = scale;
        view.pos.update(dtSeconds, stiffness, 2.0f * std::sqrt(stiffness) * 0.82f);
        view.rot.update(dtSeconds, 160.0f, 20.0f);
        view.scale.update(dtSeconds, 260.0f, 26.0f);
    }
    if (!dragging_ && active_) {
        lastDrag_ = cards_[*active_].pos.value();
    }

    for (Ghost& ghost : ghosts_) {
        const float before = ghost.age;
        ghost.age += dtSeconds;
        if (ghost.exhaust && before < kGhostSeconds * 0.4f && ghost.age >= kGhostSeconds * 0.4f) {
            fx::ParticleStyle style;
            style.color = theme::energy;
            style.speedMin = 30.0f;
            style.speedMax = 150.0f;
            style.gravity = -120.0f;
            style.lifeMax = 0.9f;
            embers_.emit(ghost.from, 26, style);
        }
    }
    ghosts_.erase(std::remove_if(ghosts_.begin(), ghosts_.end(),
                                 [](const Ghost& g) { return g.age >= kGhostSeconds * (g.exhaust ? 1.6f : 1.0f); }),
                  ghosts_.end());
    embers_.update(dtSeconds);
}

void BattleHandView::shakeActive() {
    for (CardView& view : cards_) {
        if (view.card == lastActive_) {
            view.shake.start(0.4f);
        }
    }
}

std::optional<Vector2> BattleHandView::activeCardTop() const {
    if (!active_ || *active_ >= cards_.size()) {
        return std::nullopt;
    }
    const CardView& view = cards_[*active_];
    return Vector2{view.pos.x.value, view.pos.y.value - kCardH * view.scale.value / 2.0f + 6.0f};
}

void BattleHandView::drawCard(const ResourceCache& res, const CardView& view, std::size_t index, bool lifted) const {
    CardWidget widget(*view.card, app::Rect{0.0f, 0.0f, kCardW, kCardH}, view.playable);
    if (active_ == index) {
        widget.setHighlighted(true);
    } else if (view.playable && interactive_) {
        widget.setGlow(kPlayableGlow);
    }
    Vector2 at = view.pos.value();
    if (view.shake.active()) {
        at.x += 10.0f * (1.0f - view.shake.t()) * std::sin(view.shake.t() * 46.0f);
    }
    widget.drawAt(res, at, view.rot.value, view.scale.value);
    if (!lifted && view.delay <= 0.0f && index < 9) {
        // Keyboard shortcut of the card, tucked above its top edge.
        const float rad = view.rot.value * DEG2RAD;
        const float up = kCardH * view.scale.value / 2.0f + 9.0f;
        draw::textShadowed(res, FontRole::Tiny, std::to_string(index + 1),
                           Vector2{at.x + std::sin(rad) * up, at.y - std::cos(rad) * up}, Fade(theme::textDim, 0.9f));
    }
}

void BattleHandView::draw(const ResourceCache& res) const {
    for (const Ghost& ghost : ghosts_) {
        const float t = ease::clamp01(ghost.age / (kGhostSeconds * (ghost.exhaust ? 1.6f : 1.0f)));
        const float e = ease::inOutCubic(t);
        const Vector2 at{ease::lerp(ghost.from.x, ghost.to.x, e), ease::lerp(ghost.from.y, ghost.to.y, e)};
        CardWidget widget(*ghost.card, app::Rect{0.0f, 0.0f, kCardW, kCardH}, true);
        if (ghost.exhaust) {
            widget.setGlow(Fade(theme::energy, 1.0f - t));
            widget.drawAt(res, at, ghost.rot, ghost.scale * (1.0f + 0.1f * t), 1.0f - t);
        } else {
            widget.drawAt(res, at, ghost.rot + 80.0f * e, ease::lerp(ghost.scale, 0.2f, e), 1.0f - 0.7f * t);
        }
    }
    embers_.draw();
    for (std::size_t i = 0; i < cards_.size(); ++i) {
        if (hovered_ != i && active_ != i) {
            drawCard(res, cards_[i], i, false);
        }
    }
    if (hovered_ && hovered_ != active_) {
        drawCard(res, cards_[*hovered_], *hovered_, true);
    }
    if (active_) {
        drawCard(res, cards_[*active_], *active_, true);
    }
}

}  // namespace game::ui
