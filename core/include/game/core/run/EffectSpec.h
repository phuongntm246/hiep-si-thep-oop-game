#pragma once

#include <string>

#include "game/core/Types.h"

namespace game::core {

// Data record for one effect as written in the data files. Infrastructure turns it into an
// ICardEffect through its registry, so cards, enemy moves, relics and potions share one format.
// Invariants: type non-empty, value >= 0, times >= 1.
class EffectSpec final {
public:
    EffectSpec(std::string type, int value, int times, EffectTarget target);

    const std::string& type() const noexcept { return type_; }
    int value() const noexcept { return value_; }
    int times() const noexcept { return times_; }
    EffectTarget target() const noexcept { return target_; }

private:
    std::string type_;
    int value_;
    int times_;
    EffectTarget target_;
};

}  // namespace game::core
