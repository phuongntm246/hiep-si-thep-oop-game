#pragma once

#include <vector>

#include "game/core/DamageResult.h"
#include "game/core/Types.h"

namespace game::core {

class Combatant;
class Enemy;
class Player;

// Narrow battle surface that effects and AIs act through (DIP, ISP). CombatEngine implements it
// privately so it can raise every Observer event in one place; tests use a fake.
class ICombatContext {
public:
    virtual ~ICombatContext() = default;
    virtual Player& combatPlayer() = 0;
    virtual std::vector<Enemy*> livingEnemies() = 0;  // snapshot, stable order
    virtual DamageResult dealAttackDamage(Combatant& source, Combatant& target, int base) = 0;  // full formula
    virtual DamageResult dealPureDamage(Combatant& target, int amount) = 0;  // no attacker modifiers; Block absorbs
    virtual int loseHp(Combatant& target, int amount) = 0;
    virtual void gainBlock(Combatant& target, int amount) = 0;
    virtual void applyStatus(Combatant& target, StatusType type, int stacks) = 0;
    virtual int heal(Combatant& target, int amount) = 0;
    virtual void gainEnergy(int amount) = 0;
    virtual int drawCards(int count) = 0;  // returns cards actually drawn
    virtual void reportPhaseChange(const Enemy& enemy, int phase) = 0;
};

}  // namespace game::core
