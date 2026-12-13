#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "game/core/CombatRules.h"
#include "game/core/Commands.h"
#include "game/core/DeckManager.h"
#include "game/core/IBattleCommand.h"
#include "game/core/IBattleStateHost.h"
#include "game/core/ICombatContext.h"
#include "game/core/ICombatObserver.h"
#include "game/core/IRandom.h"
#include "game/core/Types.h"
#include "game/core/states/DefeatState.h"
#include "game/core/states/EnemyTurnState.h"
#include "game/core/states/PlayerTurnState.h"
#include "game/core/states/VictoryState.h"

namespace game::core {

class Combatant;
class Enemy;
class Player;

// Runs one battle. Context of the State pattern, Subject of the Observer pattern, and the private
// implementation of ICombatContext/IBattleStateHost (the UI cannot reach those through this class).
// Lifetime: player, every enemy, rng and every attached observer must outlive the engine.
class CombatEngine final : private ICombatContext, private IBattleStateHost {
public:
    CombatEngine(Player& player, std::vector<Enemy*> enemies, IRandom& rng, CombatRules rules);  // enemies non-empty
    ~CombatEngine() override;
    CombatEngine(const CombatEngine&) = delete;
    CombatEngine& operator=(const CombatEngine&) = delete;

    void attach(ICombatObserver& observer);
    void detach(ICombatObserver& observer);

    void startBattle();  // throws std::logic_error if called twice
    // Runs a player command on the current state; NotPlayerTurn before startBattle. A rejection is also
    // reported to observers (onCommandRejected).
    CommandResult execute(const IBattleCommand& command);

    BattlePhase phase() const noexcept;
    int turnCount() const override { return turn_; }
    std::optional<BattleOutcome> outcome() const noexcept;
    const Player& player() const noexcept { return player_; }
    std::size_t enemyCount() const noexcept { return enemies_.size(); }
    const Enemy& enemy(std::size_t index) const { return *enemies_.at(index); }
    const DeckManager& deck() const noexcept { return deck_; }
    const CombatRules& rules() const noexcept { return rules_; }
    int previewDamage(const Combatant& attacker, const Combatant& defender, int base) const;
    // Per hit, as it will land: on the player's turn the player's statuses are taken as they will be after the
    // end-of-turn tick that precedes the enemies' moves. 0 if the intent has no attack.
    int previewIntentDamage(std::size_t enemyIndex) const;
    bool canPlay(std::size_t handIndex) const;
    bool canUsePotions() const noexcept { return phase() == BattlePhase::PlayerTurn; }
    int enemiesDefeated() const noexcept { return enemiesDefeated_; }

private:
    // Forwards each event to every observer still attached; iterates a copy so detaching mid-event is safe.
    class EventFanout final : public ICombatObserver {
    public:
        explicit EventFanout(const std::vector<ICombatObserver*>& observers) noexcept : observers_(observers) {}
        void onHpChanged(const Combatant& who, int oldHp, int newHp) override;
        void onBlockChanged(const Combatant& who, int newBlock) override;
        void onStatusesChanged(const Combatant& who) override;
        void onEnergyChanged(int current, int max) override;
        void onTurnStarted(Side side, int turnNumber) override;
        void onHandChanged() override;
        void onDeckReshuffled() override;
        void onCardPlayed(const Card& card) override;
        void onPotionUsed(const Potion& potion) override;
        void onIntentChanged(const Enemy& enemy) override;
        void onEnemyPhaseChanged(const Enemy& enemy, int phase) override;
        void onEnemyDefeated(const Enemy& enemy) override;
        void onCommandRejected(CommandResult reason) override;
        void onBattleEnded(BattleOutcome outcome) override;

    private:
        template <class Event>
        void forEach(Event&& event);

        const std::vector<ICombatObserver*>& observers_;  // the engine's list
    };

    // ICombatContext
    Player& combatPlayer() override { return player_; }
    std::vector<Enemy*> livingEnemies() override;
    DamageResult dealAttackDamage(Combatant& source, Combatant& target, int base) override;
    DamageResult dealPureDamage(Combatant& target, int amount) override;
    int loseHp(Combatant& target, int amount) override;
    void gainBlock(Combatant& target, int amount) override;
    void applyStatus(Combatant& target, StatusType type, int stacks) override;
    int heal(Combatant& target, int amount) override;
    void gainEnergy(int amount) override;
    int drawCards(int count) override;
    void reportPhaseChange(const Enemy& enemy, int phase) override;

    // IBattleStateHost
    Player& hostPlayer() override { return player_; }
    const std::vector<Enemy*>& hostEnemies() override { return enemies_; }
    DeckManager& hostDeck() override { return deck_; }
    ICombatContext& context() override { return *this; }
    const CombatRules& hostRules() override { return rules_; }
    int incrementTurn() override { return ++turn_; }
    void requestTransition(BattlePhase next) override { pending_ = next; }
    bool checkBattleEnd() override;
    void triggerRelics(RelicTrigger moment) override;
    ICombatObserver& events() override { return fanout_; }

    DamageResult applyDamage(Combatant& target, int amount);
    void noteIfKilled(const Combatant& target);  // call only for a target that was alive
    const Enemy* findEnemy(const Combatant& combatant) const;
    IBattleState& stateFor(BattlePhase phase);
    CommandResult finishCommand(CommandResult result);
    void runTransitions();

    Player& player_;                           // aggregation (borrowed; RunSession owns it)
    std::vector<Enemy*> enemies_;              // aggregation (the battle scene owns the enemies)
    CombatRules rules_;
    DeckManager deck_;                         // composition
    std::vector<ICombatObserver*> observers_;  // non-owning
    EventFanout fanout_;                       // composition
    PlayerTurnState playerTurn_;               // composition (the four states)
    EnemyTurnState enemyTurn_;
    VictoryState victory_;
    DefeatState defeat_;
    IBattleState* current_ = nullptr;          // association: the current state
    std::optional<BattlePhase> pending_;       // transition queue
    bool transitioning_ = false;
    int turn_ = 0;
    int enemiesDefeated_ = 0;
};

}  // namespace game::core
