#include "game/core/Intent.h"

#include "Require.h"

namespace game::core {

void Intent::addAttack(int baseDamage, int hits) {
    baseDamage_ = detail::requireNonNegative(baseDamage, "Intent::addAttack baseDamage");
    hits_ += detail::requireNonNegative(hits, "Intent::addAttack hits");
}

void Intent::addBlock(int amount) { block_ += detail::requireNonNegative(amount, "Intent::addBlock amount"); }

void Intent::addStatus(StatusGrant grant) { statuses_.push_back(grant); }

}  // namespace game::core
