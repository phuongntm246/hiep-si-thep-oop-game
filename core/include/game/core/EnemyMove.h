#pragma once

#include <memory>
#include <string>
#include <vector>

#include "game/core/ICardEffect.h"
#include "game/core/Intent.h"
#include "game/core/Types.h"

namespace game::core {

class Enemy;
class ICombatContext;

// One enemy action, composed of effect strategies (the same ones cards use). Move-only.
class EnemyMove final {
public:
    EnemyMove(std::string id, std::string name, IntentType type, std::vector<std::unique_ptr<ICardEffect>> effects);

    const std::string& id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
    const Intent& intent() const noexcept { return intent_; }  // built once from the effects: cannot disagree
    void execute(Enemy& self, ICombatContext& ctx) const;  // the player is the "Enemy" target of enemy moves

private:
    std::string id_;
    std::string name_;
    IntentType type_;
    std::vector<std::unique_ptr<ICardEffect>> effects_;  // composition
    Intent intent_;
};

}  // namespace game::core
