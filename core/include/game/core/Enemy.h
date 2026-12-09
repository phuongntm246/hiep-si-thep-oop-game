#pragma once

#include <memory>
#include <string>

#include "game/core/Combatant.h"
#include "game/core/IEnemyAI.h"
#include "game/core/Intent.h"

namespace game::core {

class ICombatContext;

// Concrete Combatant. Behaviour is delegated to an IEnemyAI strategy (composition: one AI per enemy),
// so new enemies are data, not subclasses.
class Enemy final : public Combatant {
public:
    Enemy(std::string id, std::string name, int maxHp, std::unique_ptr<IEnemyAI> ai);  // ai != nullptr

    const std::string& id() const noexcept { return id_; }
    const Intent& nextIntent() const noexcept { return intent_; }
    void decideNextMove();
    void replan(const EnemyMove& move);    // phase change replaces the planned move
    void executeMove(ICombatContext& ctx);  // a defeated enemy takes no action

protected:
    void onStartTurn() override {}  // enemies only clear Block (done by the template method)

private:
    std::string id_;
    std::unique_ptr<IEnemyAI> ai_;  // composition: the AI is stateful and belongs to this enemy
    Intent intent_;
};

}  // namespace game::core
