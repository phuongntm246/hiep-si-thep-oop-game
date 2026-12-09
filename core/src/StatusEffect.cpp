#include "game/core/StatusEffect.h"

#include <stdexcept>

#include "Require.h"
#include "game/core/CombatRules.h"
#include "game/core/statuses/StrengthStatus.h"
#include "game/core/statuses/VulnerableStatus.h"
#include "game/core/statuses/WeakStatus.h"

namespace game::core {

StatusEffect::StatusEffect(int stacks) : stacks_(detail::requireNonNegative(stacks, "StatusEffect stacks")) {}

void StatusEffect::addStacks(int n) { stacks_ += detail::requireNonNegative(n, "StatusEffect::addStacks n"); }

void StatusEffect::onEndOfOwnerTurn() {
    if (decaysAtEndOfTurn() && stacks_ > 0) --stacks_;
}

StrengthStatus::StrengthStatus(int stacks) : StatusEffect(stacks) {}

WeakStatus::WeakStatus(int stacks, double multiplier) : StatusEffect(stacks), multiplier_(multiplier) {}

VulnerableStatus::VulnerableStatus(int stacks, double multiplier) : StatusEffect(stacks), multiplier_(multiplier) {}

std::unique_ptr<StatusEffect> makeStatus(StatusType type, int stacks, const CombatRules& rules) {
    switch (type) {
        case StatusType::Strength: return std::make_unique<StrengthStatus>(stacks);
        case StatusType::Weak: return std::make_unique<WeakStatus>(stacks, rules.weakMultiplier());
        case StatusType::Vulnerable: return std::make_unique<VulnerableStatus>(stacks, rules.vulnerableMultiplier());
    }
    throw std::invalid_argument("makeStatus: unknown StatusType");
}

}  // namespace game::core
