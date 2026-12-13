#include "game/core/CombatEngine.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "game/core/DamageCalculator.h"
#include "game/core/Enemy.h"
#include "game/core/Player.h"

namespace game::core {

// ---- EventFanout -------------------------------------------------------------------------------

template <class Event>
void CombatEngine::EventFanout::forEach(Event&& event) {
    const std::vector<ICombatObserver*> snapshot = observers_;
    for (ICombatObserver* observer : snapshot) {
        if (std::find(observers_.begin(), observers_.end(), observer) != observers_.end()) event(*observer);
    }
}

void CombatEngine::EventFanout::onHpChanged(const Combatant& who, int oldHp, int newHp) {
    forEach([&](ICombatObserver& o) { o.onHpChanged(who, oldHp, newHp); });
}
void CombatEngine::EventFanout::onBlockChanged(const Combatant& who, int newBlock) {
    forEach([&](ICombatObserver& o) { o.onBlockChanged(who, newBlock); });
}
void CombatEngine::EventFanout::onStatusesChanged(const Combatant& who) {
    forEach([&](ICombatObserver& o) { o.onStatusesChanged(who); });
}
void CombatEngine::EventFanout::onEnergyChanged(int current, int max) {
    forEach([&](ICombatObserver& o) { o.onEnergyChanged(current, max); });
}
void CombatEngine::EventFanout::onTurnStarted(Side side, int turnNumber) {
    forEach([&](ICombatObserver& o) { o.onTurnStarted(side, turnNumber); });
}
void CombatEngine::EventFanout::onHandChanged() {
    forEach([](ICombatObserver& o) { o.onHandChanged(); });
}
void CombatEngine::EventFanout::onDeckReshuffled() {
    forEach([](ICombatObserver& o) { o.onDeckReshuffled(); });
}
void CombatEngine::EventFanout::onCardPlayed(const Card& card) {
    forEach([&](ICombatObserver& o) { o.onCardPlayed(card); });
}
void CombatEngine::EventFanout::onPotionUsed(const Potion& potion) {
    forEach([&](ICombatObserver& o) { o.onPotionUsed(potion); });
}
void CombatEngine::EventFanout::onIntentChanged(const Enemy& enemy) {
    forEach([&](ICombatObserver& o) { o.onIntentChanged(enemy); });
}
void CombatEngine::EventFanout::onEnemyPhaseChanged(const Enemy& enemy, int phase) {
    forEach([&](ICombatObserver& o) { o.onEnemyPhaseChanged(enemy, phase); });
}
void CombatEngine::EventFanout::onEnemyDefeated(const Enemy& enemy) {
    forEach([&](ICombatObserver& o) { o.onEnemyDefeated(enemy); });
}
void CombatEngine::EventFanout::onCommandRejected(CommandResult reason) {
    forEach([&](ICombatObserver& o) { o.onCommandRejected(reason); });
}
void CombatEngine::EventFanout::onBattleEnded(BattleOutcome outcome) {
    forEach([&](ICombatObserver& o) { o.onBattleEnded(outcome); });
}

// ---- Construction and public API ---------------------------------------------------------------

CombatEngine::CombatEngine(Player& player, std::vector<Enemy*> enemies, IRandom& rng, CombatRules rules)
    : player_(player),
      enemies_(std::move(enemies)),
      rules_(rules),
      deck_(player.masterDeckView(), rng, rules_.maxHandSize()),
      fanout_(observers_),
      playerTurn_(*this),
      enemyTurn_(*this),
      victory_(*this),
      defeat_(*this) {
    if (enemies_.empty()) throw std::invalid_argument("CombatEngine: no enemies");
    if (std::find(enemies_.begin(), enemies_.end(), nullptr) != enemies_.end())
        throw std::invalid_argument("CombatEngine: null enemy");
}

CombatEngine::~CombatEngine() = default;

void CombatEngine::attach(ICombatObserver& observer) {
    if (std::find(observers_.begin(), observers_.end(), &observer) == observers_.end())
        observers_.push_back(&observer);
}

void CombatEngine::detach(ICombatObserver& observer) {
    observers_.erase(std::remove(observers_.begin(), observers_.end(), &observer), observers_.end());
}

void CombatEngine::startBattle() {
    if (current_) throw std::logic_error("CombatEngine::startBattle called twice");
    player_.resetCombatState();
    deck_.startBattle();
    requestTransition(BattlePhase::PlayerTurn);
    runTransitions();
}

CommandResult CombatEngine::execute(const IBattleCommand& command) {
    return finishCommand(current_ ? command.execute(*current_) : CommandResult::NotPlayerTurn);
}

BattlePhase CombatEngine::phase() const noexcept { return current_ ? current_->phase() : BattlePhase::NotStarted; }

std::optional<BattleOutcome> CombatEngine::outcome() const noexcept {
    switch (phase()) {
        case BattlePhase::Victory: return BattleOutcome::Victory;
        case BattlePhase::Defeat: return BattleOutcome::Defeat;
        case BattlePhase::NotStarted:
        case BattlePhase::PlayerTurn:
        case BattlePhase::EnemyTurn: return std::nullopt;
    }
    return std::nullopt;
}

int CombatEngine::previewDamage(const Combatant& attacker, const Combatant& defender, int base) const {
    return DamageCalculator::compute(base, &attacker, defender);
}

int CombatEngine::previewIntentDamage(std::size_t enemyIndex) const {
    const Enemy& attacker = enemy(enemyIndex);
    const Intent& intent = attacker.nextIntent();
    if (!intent.hasAttack()) return 0;
    // The player's statuses tick at End Turn, before any enemy acts: a Vulnerable on its last stack never applies.
    const double incoming = phase() == BattlePhase::PlayerTurn ? player_.incomingMultiplierAfterOwnTurn()
                                                                : player_.incomingMultiplier();
    return DamageCalculator::compute(intent.baseDamage(), &attacker, incoming);
}

bool CombatEngine::canPlay(std::size_t handIndex) const {
    return phase() == BattlePhase::PlayerTurn && handIndex < deck_.size(Pile::Hand) &&
           deck_.cardAt(Pile::Hand, handIndex).cost() <= player_.currentEnergy();
}

// ---- ICombatContext: every battle state change passes through here, so events are raised in one place ----

std::vector<Enemy*> CombatEngine::livingEnemies() {
    std::vector<Enemy*> living;
    for (Enemy* e : enemies_)
        if (e->isAlive()) living.push_back(e);
    return living;
}

DamageResult CombatEngine::dealAttackDamage(Combatant& source, Combatant& target, int base) {
    if (!target.isAlive()) return {0, 0, false};
    return applyDamage(target, DamageCalculator::compute(base, &source, target));
}

DamageResult CombatEngine::dealPureDamage(Combatant& target, int amount) {
    if (!target.isAlive()) return {0, 0, false};
    return applyDamage(target, DamageCalculator::compute(amount, nullptr, target));
}

int CombatEngine::loseHp(Combatant& target, int amount) {
    if (!target.isAlive()) return 0;
    const int oldHp = target.currentHp();
    const int lost = target.loseHp(amount);
    if (lost > 0) fanout_.onHpChanged(target, oldHp, target.currentHp());
    noteIfKilled(target);
    return lost;
}

void CombatEngine::gainBlock(Combatant& target, int amount) {
    if (!target.isAlive()) return;
    target.addBlock(amount);
    fanout_.onBlockChanged(target, target.block());
}

void CombatEngine::applyStatus(Combatant& target, StatusType type, int stacks) {
    if (!target.isAlive()) return;
    target.applyStatus(makeStatus(type, stacks, rules_));
    fanout_.onStatusesChanged(target);
}

int CombatEngine::heal(Combatant& target, int amount) {
    const int oldHp = target.currentHp();
    const int healed = target.heal(amount);
    if (healed > 0) fanout_.onHpChanged(target, oldHp, target.currentHp());
    return healed;
}

void CombatEngine::gainEnergy(int amount) {
    player_.gainEnergy(amount);
    fanout_.onEnergyChanged(player_.currentEnergy(), player_.maxEnergy());
}

int CombatEngine::drawCards(int count) {
    const DrawResult result = deck_.draw(count);
    if (result.reshuffled()) fanout_.onDeckReshuffled();
    if (result.drawn() > 0 || result.reshuffled()) fanout_.onHandChanged();
    return result.drawn();
}

void CombatEngine::reportPhaseChange(const Enemy& enemy, int phase) {
    fanout_.onEnemyPhaseChanged(enemy, phase);
    fanout_.onIntentChanged(enemy);  // the planned move was replaced
}

// ---- IBattleStateHost ---------------------------------------------------------------------------

bool CombatEngine::checkBattleEnd() {
    if (!player_.isAlive()) {  // checked first: a simultaneous death is a loss
        requestTransition(BattlePhase::Defeat);
        return true;
    }
    if (std::none_of(enemies_.begin(), enemies_.end(), [](const Enemy* e) { return e->isAlive(); })) {
        requestTransition(BattlePhase::Victory);
        return true;
    }
    return false;
}

void CombatEngine::triggerRelics(RelicTrigger moment) {
    for (std::size_t i = 0; i < player_.relicCount(); ++i) player_.relicAt(i).onTrigger(moment, player_, *this);
}

// ---- Helpers ------------------------------------------------------------------------------------

DamageResult CombatEngine::applyDamage(Combatant& target, int amount) {
    const int oldHp = target.currentHp();
    const DamageResult result = target.takeDamage(amount);
    if (result.blocked() > 0) fanout_.onBlockChanged(target, target.block());
    if (result.hpLost() > 0) fanout_.onHpChanged(target, oldHp, target.currentHp());
    noteIfKilled(target);
    return result;
}

void CombatEngine::noteIfKilled(const Combatant& target) {
    if (target.isAlive()) return;
    if (const Enemy* e = findEnemy(target)) {
        ++enemiesDefeated_;
        fanout_.onEnemyDefeated(*e);
    }
}

const Enemy* CombatEngine::findEnemy(const Combatant& combatant) const {
    for (const Enemy* e : enemies_)
        if (e == &combatant) return e;
    return nullptr;
}

IBattleState& CombatEngine::stateFor(BattlePhase phase) {
    switch (phase) {
        case BattlePhase::PlayerTurn: return playerTurn_;
        case BattlePhase::EnemyTurn: return enemyTurn_;
        case BattlePhase::Victory: return victory_;
        case BattlePhase::Defeat: return defeat_;
        case BattlePhase::NotStarted: break;
    }
    throw std::logic_error("CombatEngine: no state for this phase");
}

CommandResult CombatEngine::finishCommand(CommandResult result) {
    runTransitions();
    if (result != CommandResult::Ok) fanout_.onCommandRejected(result);
    return result;
}

void CombatEngine::runTransitions() {
    if (transitioning_) return;  // re-entry (an observer calling back in) is drained by the outer loop
    transitioning_ = true;
    while (pending_) {
        const BattlePhase next = *pending_;
        pending_.reset();
        current_ = &stateFor(next);
        current_->enter();
    }
    transitioning_ = false;
}

}  // namespace game::core
