#pragma once

namespace game::core {

// Value returned by a damage call; reports what happened without storing state.
class DamageResult final {
public:
    constexpr DamageResult(int blocked, int hpLost, bool killed) noexcept
        : blocked_(blocked), hpLost_(hpLost), killed_(killed) {}
    constexpr int blocked() const noexcept { return blocked_; }
    constexpr int hpLost() const noexcept { return hpLost_; }
    constexpr bool killed() const noexcept { return killed_; }

private:
    int blocked_;
    int hpLost_;
    bool killed_;
};

}  // namespace game::core
