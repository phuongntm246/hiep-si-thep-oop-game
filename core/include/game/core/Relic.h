#pragma once

#include <memory>
#include <string>
#include <vector>

#include "game/core/ICardEffect.h"
#include "game/core/Types.h"

namespace game::core {

class ICombatContext;
class Player;

// Passive item composed of effects; the engine only says "this moment happened" (OCP).
class Relic final {
public:
    Relic(std::string id, std::string name, RelicTrigger trigger, std::vector<std::unique_ptr<ICardEffect>> effects);

    const std::string& id() const noexcept { return id_; }
    const std::string& name() const noexcept { return name_; }
    RelicTrigger trigger() const noexcept { return trigger_; }
    void onTrigger(RelicTrigger moment, Player& owner, ICombatContext& ctx) const;  // runs only on its own trigger

private:
    std::string id_;
    std::string name_;
    RelicTrigger trigger_;
    std::vector<std::unique_ptr<ICardEffect>> effects_;  // composition
};

}  // namespace game::core
