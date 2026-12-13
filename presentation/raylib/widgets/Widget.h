#pragma once

#include <game/app/Geometry.h>
#include <game/app/InputSnapshot.h>

namespace game::ui {

class ResourceCache;

// Abstract UI element (Inheritance/Polymorphism in the view layer). A widget owns only view state
// (bounds, hover, enabled); what a click means is decided by the scene's controller.
class Widget {
public:
    virtual ~Widget() = default;

    virtual void draw(const ResourceCache& res) const = 0;
    virtual bool handle(const app::InputSnapshot& input) = 0;  // true = the widget consumed the input
    // Advances hover/press tweens by the scene's (animation-speed scaled) frame time; static widgets ignore it.
    virtual void update(float /*dtSeconds*/) {}

    const app::Rect& bounds() const noexcept { return bounds_; }
    void setBounds(const app::Rect& bounds) noexcept { bounds_ = bounds; }
    bool enabled() const noexcept { return enabled_; }
    void setEnabled(bool enabled) noexcept { enabled_ = enabled; }

protected:
    Widget() = default;
    explicit Widget(const app::Rect& bounds) noexcept : bounds_(bounds) {}
    Widget(const Widget&) = default;
    Widget& operator=(const Widget&) = default;

private:
    app::Rect bounds_{};
    bool enabled_ = true;
};

}  // namespace game::ui
