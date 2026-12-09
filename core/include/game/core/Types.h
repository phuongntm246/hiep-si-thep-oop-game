#pragma once

namespace game::core {

enum class CardType { Attack, Skill, Power };
enum class Rarity { Basic, Common, Uncommon, Rare };
enum class Targeting { Self, SingleEnemy, AllEnemies };   // what the player must pick (Card, Potion)
enum class EffectTarget { Enemy, Self, AllEnemies };      // Enemy = chosen target; for enemy moves = the player
enum class StatusType { Strength, Weak, Vulnerable };
enum class IntentType { Attack, Defend, Buff, Debuff, AttackBuff, AttackDebuff, AttackDefend, Unknown };
enum class Side { Player, Enemy };
enum class BattlePhase { NotStarted, PlayerTurn, EnemyTurn, Victory, Defeat };
enum class BattleOutcome { Victory, Defeat };
enum class RelicTrigger { OnBattleStart, OnTurnStart, OnBattleWon };
enum class CommandResult { Ok, NotPlayerTurn, BattleOver, InvalidCard, NotEnoughEnergy, InvalidTarget, NoPotion };

}  // namespace game::core
