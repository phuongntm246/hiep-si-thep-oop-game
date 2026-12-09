#pragma once

#include <memory>
#include <string>
#include <vector>

#include "game/core/ICardEffect.h"
#include "game/core/Types.h"

namespace game::core {

class Combatant;
class ICombatContext;
class Player;

// Single-use item composed of effects; costs no energy.
class Potion final {
public:
    Potion(std::string id, std::string name, Targeting targeting, std::vector<std::unique_ptr<ICardEffect>> effects);

    const std::string& id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
    Targeting targeting() const noexcept { return targeting_; }
    void use(Player& user, Combatant* target, ICombatContext& ctx) const;

private:
    std::string id_;
    std::string name_;
    Targeting targeting_;
    std::vector<std::unique_ptr<ICardEffect>> effects_;  // composition
};

}  // namespace game::core
