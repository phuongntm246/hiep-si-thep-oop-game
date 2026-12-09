#pragma once

#include <memory>
#include <string>
#include <vector>

#include "game/core/ICardEffect.h"

namespace game::core {

// The numbers and effects of one card version (base or upgraded). Invariants: cost >= 0, effects non-empty.
class CardVersion final {
public:
    CardVersion(int cost, bool exhaust, std::string description, std::vector<std::unique_ptr<ICardEffect>> effects);

    int cost() const noexcept { return cost_; }
    bool exhaust() const noexcept { return exhaust_; }
    const std::string& description() const noexcept { return description_; }
    const std::vector<std::unique_ptr<ICardEffect>>& effects() const noexcept { return effects_; }

private:
    int cost_;
    bool exhaust_;
    std::string description_;
    std::vector<std::unique_ptr<ICardEffect>> effects_;  // composition 1..*
};

}  // namespace game::core
