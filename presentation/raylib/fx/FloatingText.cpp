#include "fx/FloatingText.h"

#include "Draw.h"
#include "fx/Easing.h"

#include <algorithm>
#include <utility>

namespace game::ui::fx {

void FloatingTextLayer::add(std::string text, Vector2 origin, Color color, FontRole role, float seconds) {
    const float drift = static_cast<float>((spawned_++ % 3) - 1) * 26.0f;
    items_.push_back(Item{std::move(text), origin, color, role, 0.0f, seconds, drift});
}

void FloatingTextLayer::update(float dt) {
    for (Item& item : items_) {
        item.age += dt;
    }
    items_.erase(std::remove_if(items_.begin(), items_.end(), [](const Item& i) { return i.age >= i.life; }),
                 items_.end());
}

void FloatingTextLayer::draw(const ResourceCache& res) const {
    for (const Item& item : items_) {
        const float t = item.age / item.life;
        const float rise = 70.0f * ease::outCubic(t);
        const float alpha = t < 0.7f ? 1.0f : 1.0f - (t - 0.7f) / 0.3f;
        const Vector2 at{item.origin.x + item.drift * t, item.origin.y - rise};
        draw::textShadowed(res, item.role, item.text, at, Fade(item.color, alpha));
    }
}

void ScreenFade::draw() const {
    if (left_ > 0.0f && duration_ > 0.0f) {
        draw::shadeScreen(Fade(BLACK, ease::inQuad(left_ / duration_)));
    }
}

}  // namespace game::ui::fx
