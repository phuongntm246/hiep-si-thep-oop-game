#include "game/app/VisualEventQueue.h"

#include <algorithm>

namespace game::app {

void VisualEventQueue::push(const VisualEvent& event) {
    if (events_.empty()) ++started_;
    events_.push_back(event);
}

void VisualEventQueue::update(float dtSeconds, float speed) {
    float budget = dtSeconds * speed;
    while (!events_.empty() && budget > 0.0f) {
        const float left = events_.front().duration - elapsed_;
        if (budget < left) {
            elapsed_ += budget;
            return;
        }
        budget -= left;
        pop();
    }
    while (!events_.empty() && events_.front().duration <= 0.0f) pop();
}

void VisualEventQueue::pop() noexcept {
    events_.pop_front();
    elapsed_ = 0.0f;
    if (!events_.empty()) ++started_;
}

float VisualEventQueue::progress() const noexcept {
    if (events_.empty() || events_.front().duration <= 0.0f) return 0.0f;
    return std::min(1.0f, elapsed_ / events_.front().duration);
}

namespace {

bool concerns(const VisualEventQueue::VisualEvent& event, core::Side side, std::size_t enemyIndex) noexcept {
    return event.side == side && (side == core::Side::Player || event.enemyIndex == enemyIndex);
}

}  // namespace

int VisualEventQueue::pendingHpLoss(core::Side side, std::size_t enemyIndex) const noexcept {
    int loss = 0;
    for (std::size_t i = 1; i < events_.size(); ++i) {
        const VisualEvent& event = events_[i];
        if (!concerns(event, side, enemyIndex)) continue;
        if (event.kind == Kind::Damage) loss += event.amount;
        else if (event.kind == Kind::Heal) loss -= event.amount;
    }
    return loss;
}

const VisualEventQueue::VisualEvent* VisualEventQueue::firstPending(Kind kind, core::Side side,
                                                                    std::size_t enemyIndex) const noexcept {
    for (std::size_t i = 1; i < events_.size(); ++i) {
        if (events_[i].kind == kind && concerns(events_[i], side, enemyIndex)) return &events_[i];
    }
    return nullptr;
}

bool VisualEventQueue::contains(Kind kind, core::Side side) const noexcept {
    return std::any_of(events_.begin(), events_.end(),
                       [&](const VisualEvent& event) { return event.kind == kind && event.side == side; });
}

void VisualEventQueue::clear() noexcept {
    events_.clear();
    elapsed_ = 0.0f;
}

}  // namespace game::app
