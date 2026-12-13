#pragma once

#include <memory>

#include "game/core/Types.h"

namespace game::core {

class CombatRules;

// Abstraction + Polymorphism: combatants fold over these hooks without asking for the concrete type (OCP, LSP).
class StatusEffect {
public:
    virtual ~StatusEffect() = default;
    StatusEffect(const StatusEffect&) = delete;
    StatusEffect& operator=(const StatusEffect&) = delete;

    virtual StatusType type() const = 0;
    virtual bool decaysAtEndOfTurn() const = 0;
    virtual int flatDamageBonus() const { return 0; }        // additive, outgoing
    virtual double outgoingMultiplier() const { return 1.0; }
    virtual double incomingMultiplier() const { return 1.0; }

    int stacks() const noexcept { return stacks_; }
    void addStacks(int n);
    bool isExpired() const noexcept { return stacks_ <= 0; }
    void onEndOfOwnerTurn();  // decaying statuses lose one stack
    bool expiresAtEndOfOwnerTurn() const { return decaysAtEndOfTurn() && stacks_ <= 1; }

protected:
    explicit StatusEffect(int stacks);

private:
    int stacks_;
};

// The only switch on StatusType in core: a new status = one subclass + one case here.
std::unique_ptr<StatusEffect> makeStatus(StatusType type, int stacks, const CombatRules& rules);

}  // namespace game::core
