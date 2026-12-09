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
    Intent intent() const;                                 // built from the effects, so it can never disagree
    void execute(Enemy& self, ICombatContext& ctx) const;  // the player is the "Enemy" target of enemy moves

private:
    std::string id_;
    std::string name_;
    IntentType type_;
    std::vector<std::unique_ptr<ICardEffect>> effects_;  // composition
};

}  // namespace game::core
