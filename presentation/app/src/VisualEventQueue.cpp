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

void VisualEventQueue::clear() noexcept {
    events_.clear();
    elapsed_ = 0.0f;
}

}  // namespace game::app
