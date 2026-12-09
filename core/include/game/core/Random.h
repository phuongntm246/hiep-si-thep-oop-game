#pragma once

#include <random>

#include "game/core/IRandom.h"

namespace game::core {

// Production random source (mt19937); one implementation of IRandom.
class Random final : public IRandom {
public:
    explicit Random(unsigned seed);
    int nextInt(int lo, int hi) override;

private:
    std::mt19937 gen_;
};

}  // namespace game::core
