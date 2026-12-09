#include "game/core/Random.h"

#include <stdexcept>

namespace game::core {

Random::Random(unsigned seed) : gen_(seed) {}

int Random::nextInt(int lo, int hi) {
    if (lo > hi) throw std::invalid_argument("Random::nextInt: lo > hi");
    std::uniform_int_distribution<int> dist(lo, hi);
    return dist(gen_);
}

}  // namespace game::core
