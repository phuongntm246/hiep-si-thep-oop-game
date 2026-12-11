#pragma once

#include <vector>

#include "game/core/Types.h"

namespace game::core {

class CombatRules;
class DeckManager;
class Enemy;
class ICombatContext;
class ICombatObserver;
class Player;

// The engine services the states may use (ISP: states never see the public UI API).
// Names are prefixed `host` so CombatEngine's private overrides never clash with its public queries.
class IBattleStateHost {
public:
    virtual ~IBattleStateHost() = default;
    virtual Player& hostPlayer() = 0;
    virtual const std::vector<Enemy*>& hostEnemies() = 0;  // the list is read-only; the enemies themselves act
    virtual DeckManager& hostDeck() = 0;
    virtual ICombatContext& context() = 0;
    virtual const CombatRules& hostRules() = 0;
    virtual int incrementTurn() = 0;
    virtual int turnCount() const = 0;
    virtual void requestTransition(BattlePhase next) = 0;  // applied by the engine loop, never re-entrant
    virtual bool checkBattleEnd() = 0;                     // requests Defeat/Victory; true if the battle ended
    virtual void triggerRelics(RelicTrigger moment) = 0;
    virtual ICombatObserver& events() = 0;                 // fan-out proxy to all observers
};

}  // namespace game::core
