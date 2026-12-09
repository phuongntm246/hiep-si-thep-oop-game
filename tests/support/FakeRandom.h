#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include "game/core/IRandom.h"

namespace game::test {

// Scripted IRandom. Unscripted calls return `hi`, which makes Fisher-Yates an identity shuffle.
class FakeRandom final : public core::IRandom {
public:
    explicit FakeRandom(std::vector<int> script = {}) : script_(std::move(script)) {}

    int nextInt(int lo, int hi) override {
        calls_.emplace_back(lo, hi);
        if (next_ >= script_.size()) return hi;
        const int value = script_[next_++];
        if (value < lo || value > hi) throw std::out_of_range("FakeRandom: scripted value outside [lo, hi]");
        return value;
    }

    const std::vector<std::pair<int, int>>& calls() const noexcept { return calls_; }

private:
    std::vector<int> script_;
    std::size_t next_ = 0;
    std::vector<std::pair<int, int>> calls_;
};

}  // namespace game::test
