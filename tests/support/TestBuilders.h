#pragma once

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "game/core/Card.h"
#include "game/core/CombatRules.h"
#include "game/core/Combatant.h"
#include "game/core/Enemy.h"
#include "game/core/EnemyMove.h"
#include "game/core/Player.h"
#include "game/core/Potion.h"
#include "game/core/Relic.h"
#include "game/core/ai/SequenceAI.h"
#include "game/core/effects/ApplyStatusEffect.h"
#include "game/core/effects/BlockEffect.h"
#include "game/core/effects/DamageEffect.h"
#include "game/core/effects/DrawCardsEffect.h"
#include "game/core/effects/GainEnergyEffect.h"
#include "game/core/effects/HealEffect.h"
#include "game/core/effects/LifestealEffect.h"
#include "game/core/effects/LoseHpEffect.h"
#include "game/core/effects/PureDamageEffect.h"

// Literal numbers below are test data (the game reads them from JSON).
namespace game::test {

using namespace game::core;

inline CombatRules standardRules() { return CombatRules(5, 10, 0.75, 1.5); }

inline std::unique_ptr<StatusEffect> status(StatusType type, int stacks) {
    return makeStatus(type, stacks, standardRules());
}

// Minimal concrete Combatant for formula tests.
class Dummy final : public Combatant {
public:
    explicit Dummy(int hp, std::string name = "Dummy") : Combatant(std::move(name), hp, hp) {}
    Dummy(int maxHp, int currentHp, std::string name) : Combatant(std::move(name), maxHp, currentHp) {}

protected:
    void onStartTurn() override {}
};

template <class... Effects>
std::vector<std::unique_ptr<ICardEffect>> effects(Effects&&... items) {
    std::vector<std::unique_ptr<ICardEffect>> list;
    (list.push_back(std::forward<Effects>(items)), ...);
    return list;
}

template <class... Moves>
std::vector<EnemyMove> moves(Moves&&... items) {
    std::vector<EnemyMove> list;
    (list.push_back(std::forward<Moves>(items)), ...);
    return list;
}

inline Player makePlayer(int hp = 80, int maxEnergy = 3) { return Player("Hero", 80, hp, maxEnergy, 99, 3); }

// ---- cards (spec §3.6 values) ----
inline std::unique_ptr<Card> strike() {
    return std::make_unique<Card>("strike", "Strike", CardType::Attack, Rarity::Basic, Targeting::SingleEnemy,
                                  CardVersion(1, false, "Deal 6", effects(std::make_unique<DamageEffect>(6, EffectTarget::Enemy))),
                                  CardVersion(1, false, "Deal 9", effects(std::make_unique<DamageEffect>(9, EffectTarget::Enemy))));
}
inline std::unique_ptr<Card> defend() {
    return std::make_unique<Card>("defend", "Defend", CardType::Skill, Rarity::Basic, Targeting::Self,
                                  CardVersion(1, false, "Block 5", effects(std::make_unique<BlockEffect>(5, EffectTarget::Self))),
                                  CardVersion(1, false, "Block 8", effects(std::make_unique<BlockEffect>(8, EffectTarget::Self))));
}
inline std::unique_ptr<Card> bash() {
    return std::make_unique<Card>(
        "bash", "Bash", CardType::Attack, Rarity::Basic, Targeting::SingleEnemy,
        CardVersion(2, false, "Deal 8, Vulnerable 2",
                    effects(std::make_unique<DamageEffect>(8, EffectTarget::Enemy),
                            std::make_unique<ApplyStatusEffect>(StatusType::Vulnerable, 2, EffectTarget::Enemy))),
        std::nullopt);
}
inline std::unique_ptr<Card> ironWave() {
    return std::make_unique<Card>("iron_wave", "Iron Wave", CardType::Attack, Rarity::Common, Targeting::SingleEnemy,
                                  CardVersion(1, false, "Block 5, deal 5",
                                              effects(std::make_unique<BlockEffect>(5, EffectTarget::Self),
                                                      std::make_unique<DamageEffect>(5, EffectTarget::Enemy))),
                                  std::nullopt);
}
inline std::unique_ptr<Card> hutMau() {
    return std::make_unique<Card>("hut_mau", "Hut Mau", CardType::Attack, Rarity::Rare, Targeting::SingleEnemy,
                                  CardVersion(2, true, "Lifesteal 10",
                                              effects(std::make_unique<LifestealEffect>(10, EffectTarget::Enemy))),
                                  std::nullopt);
}
inline std::unique_ptr<Card> cleave() {
    return std::make_unique<Card>("cleave", "Cleave", CardType::Attack, Rarity::Common, Targeting::AllEnemies,
                                  CardVersion(1, false, "Deal 8 to all",
                                              effects(std::make_unique<DamageEffect>(8, EffectTarget::AllEnemies))),
                                  std::nullopt);
}
inline std::unique_ptr<Card> inflame() {
    return std::make_unique<Card>("inflame", "Inflame", CardType::Power, Rarity::Uncommon, Targeting::Self,
                                  CardVersion(1, false, "Strength 2",
                                              effects(std::make_unique<ApplyStatusEffect>(StatusType::Strength, 2,
                                                                                          EffectTarget::Self))),
                                  std::nullopt);
}
// Cost 0, Self: draw `n` cards.
inline std::unique_ptr<Card> drawCard(int n = 1) {
    return std::make_unique<Card>("draw", "Draw", CardType::Skill, Rarity::Common, Targeting::Self,
                                  CardVersion(0, false, "Draw", effects(std::make_unique<DrawCardsEffect>(n))),
                                  std::nullopt);
}
// Cost 0, applies a status to the chosen side.
inline std::unique_ptr<Card> statusCard(StatusType type, int stacks, EffectTarget side) {
    const Targeting targeting = side == EffectTarget::Self ? Targeting::Self : Targeting::SingleEnemy;
    return std::make_unique<Card>("status", "Status", CardType::Skill, Rarity::Common, targeting,
                                  CardVersion(0, false, "Status",
                                              effects(std::make_unique<ApplyStatusEffect>(type, stacks, side))),
                                  std::nullopt);
}
inline std::unique_ptr<Card> costly(int cost) {
    return std::make_unique<Card>("costly", "Costly", CardType::Attack, Rarity::Common, Targeting::SingleEnemy,
                                  CardVersion(cost, false, "Deal 1", effects(std::make_unique<DamageEffect>(1, EffectTarget::Enemy))),
                                  std::nullopt);
}
inline std::unique_ptr<Card> plainCard(std::string id) {
    return std::make_unique<Card>(std::move(id), "Plain", CardType::Skill, Rarity::Common, Targeting::Self,
                                  CardVersion(1, false, "Block 1", effects(std::make_unique<BlockEffect>(1, EffectTarget::Self))),
                                  std::nullopt);
}

// ---- enemy moves and enemies ----
inline EnemyMove attackMove(int damage, int hits = 1) {
    return EnemyMove("attack", "Attack", IntentType::Attack,
                     effects(std::make_unique<DamageEffect>(damage, EffectTarget::Enemy, hits)));
}
inline EnemyMove defendMove(int block) {
    return EnemyMove("defend", "Defend", IntentType::Defend, effects(std::make_unique<BlockEffect>(block, EffectTarget::Self)));
}
inline EnemyMove buffMove(int strength) {
    return EnemyMove("buff", "Buff", IntentType::Buff,
                     effects(std::make_unique<ApplyStatusEffect>(StatusType::Strength, strength, EffectTarget::Self)));
}
inline EnemyMove weakenMove(int stacks) {
    return EnemyMove("weaken", "Weaken", IntentType::Debuff,
                     effects(std::make_unique<ApplyStatusEffect>(StatusType::Weak, stacks, EffectTarget::Enemy)));
}

inline std::unique_ptr<Enemy> loopEnemy(std::string name, int hp, std::vector<EnemyMove> loop) {
    return std::make_unique<Enemy>(name, name, hp, std::make_unique<SequenceAI>(std::vector<EnemyMove>{}, std::move(loop)));
}
inline std::unique_ptr<Enemy> slime(int hp = 30) { return loopEnemy("Slime", hp, moves(attackMove(6), defendMove(5))); }
inline std::unique_ptr<Enemy> cultist() {
    auto attackBuff = EnemyMove("attack_buff", "Ritual Strike", IntentType::AttackBuff,
                                effects(std::make_unique<DamageEffect>(5, EffectTarget::Enemy),
                                        std::make_unique<ApplyStatusEffect>(StatusType::Strength, 2, EffectTarget::Self)));
    return std::make_unique<Enemy>("cultist", "Cultist", 40,
                                   std::make_unique<SequenceAI>(moves(buffMove(2)), moves(std::move(attackBuff))));
}

// ---- items ----
inline std::unique_ptr<Relic> relic(std::string id, RelicTrigger trigger, std::unique_ptr<ICardEffect> effect) {
    return std::make_unique<Relic>(id, id, trigger, effects(std::move(effect)));
}
inline std::unique_ptr<Potion> potion(std::string id, Targeting targeting, std::unique_ptr<ICardEffect> effect) {
    return std::make_unique<Potion>(id, id, targeting, effects(std::move(effect)));
}

}  // namespace game::test
