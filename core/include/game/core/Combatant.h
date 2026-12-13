#pragma once

#include <memory>
#include <string>
#include <vector>

#include "game/core/DamageResult.h"
#include "game/core/StatusEffect.h"
#include "game/core/Types.h"

namespace game::core {

// Abstract base of Player and Enemy (Inheritance). Encapsulates HP/Block/statuses; the shared
// "Block before HP" rule is non-virtual so no subclass can change it. startTurn() is a Template Method.
class Combatant {
public:
    virtual ~Combatant() = default;
    Combatant(const Combatant&) = delete;
    Combatant& operator=(const Combatant&) = delete;

    const std::string& name() const noexcept { return name_; }
    int currentHp() const noexcept { return currentHp_; }
    int maxHp() const noexcept { return maxHp_; }
    int block() const noexcept { return block_; }
    bool isAlive() const noexcept { return currentHp_ > 0; }
    int strength() const;  // Strength stacks, 0 if none

    // Public per spec §7.1 (Combatant: TakeDamage/AddBlock). In battle, effects must go through ICombatContext instead, so
    // the Observer events fire and kills are counted in one place.
    DamageResult takeDamage(int amount);  // Block first, then HP; amount < 0 counts as 0
    int loseHp(int amount);               // ignores Block; returns HP actually lost
    int heal(int amount);                 // capped at maxHp; returns amount healed; no-op if dead
    void addBlock(int amount);
    void clearBlock() noexcept { block_ = 0; }

    void applyStatus(std::unique_ptr<StatusEffect> status);  // same type present -> add stacks
    const StatusEffect* findStatus(StatusType type) const;
    std::vector<const StatusEffect*> statuses() const;       // read-only view for the HUD
    int flatDamageBonus() const;
    double outgoingMultiplier() const;
    double incomingMultiplier() const;
    double incomingMultiplierAfterOwnTurn() const;  // as it will be once this turn's status tick has run
    void tickStatusesEndOfTurn();  // decay, then erase expired
    void clearStatuses() noexcept { statuses_.clear(); }

    void startTurn();  // Template Method: clearBlock(), then the subclass hook

protected:
    Combatant(std::string name, int maxHp, int currentHp);  // 0 < currentHp <= maxHp
    virtual void onStartTurn() = 0;                          // hook that makes the class abstract

private:
    std::string name_;
    int maxHp_;
    int currentHp_;
    int block_ = 0;
    std::vector<std::unique_ptr<StatusEffect>> statuses_;  // composition
};

}  // namespace game::core
