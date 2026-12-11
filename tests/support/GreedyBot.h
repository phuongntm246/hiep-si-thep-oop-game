#pragma once

// Scripted players for the headless game (see HeadlessGame.h).

#include <algorithm>
#include <cstddef>
#include <deque>
#include <optional>
#include <string>
#include <vector>

#include "HeadlessGame.h"
#include "game/app/BattleLayout.h"
#include "game/core/Card.h"
#include "game/core/DeckManager.h"
#include "game/core/Enemy.h"
#include "game/core/Player.h"
#include "game/core/Potion.h"
#include "game/core/run/CardDefinition.h"
#include "game/core/run/IContentCatalog.h"
#include "game/core/run/ItemDefinitions.h"

namespace game::sim {

// Plays like a careful beginner, through the same input the UI receives (digit keys, clicks, drags):
//  battle: potions when low on HP (any potion in Elite/Boss fights), then the affordable card with the best
//          value per energy (damage on the lowest-HP enemy; block only while the enemies' intents attack), else End Turn;
//  reward: first card; rest site: rest below 50% HP, otherwise smith; shop: buy whatever it can afford
//  (relics, cards, potions), then remove a Strike; treasure: the relic.
class GreedyBot : public IPlayerBot {
public:
    explicit GreedyBot(const core::IContentCatalog& catalog) noexcept : catalog_(catalog) {}

    void onMainMenu(app::MainMenuController& menu) override {
        if (menu.canContinue()) menu.continueRun();
        else menu.newRun();
    }

    void onMap(app::MapController& map) override { map.select(map.session().currentStage()); }

    void onBattleStart() override { pending_.clear(); }

    app::InputSnapshot battleInput(const app::BattleController& battle, const core::RunSession& session) override {
        if (pending_.empty()) plan(battle, session);
        const app::InputSnapshot next = pending_.front();
        pending_.pop_front();
        return next;
    }

    void onResult(app::RewardController& result) override {
        if (result.mode() == app::RewardController::Mode::Summary) {
            result.backToMenu();
            return;
        }
        if (!result.cardChoices().empty()) result.chooseCard(0);
        result.confirm();
    }

    void onRestSite(app::RestSiteController& rest) override {
        const core::RunSession& session = rest.session();
        if (session.currentHp() * 2 < session.maxHp() || !rest.canSmith()) {
            rest.rest();
        } else {
            rest.beginSmith();
            rest.smith(bestUpgrade(session, rest.upgradableIndices()));
        }
        rest.continueToMap();
    }

    void onShop(app::ShopController& shop) override {
        for (const core::ItemKind kind : {core::ItemKind::Relic, core::ItemKind::Card, core::ItemKind::Potion}) {
            for (std::size_t i = 0; i < shop.offers().size(); ++i) {
                const core::ShopOffer& offer = shop.offers()[i];
                if (offer.kind() == kind && !offer.isSold() && offer.price() <= shop.gold()) shop.buy(i);
            }
        }
        if (shop.removalAvailable() && shop.gold() >= shop.removalPrice()) {
            if (const auto strike = firstCard(shop.session(), "strike")) shop.removeCard(*strike);
        }
        shop.leave();
    }

    void onEvent(app::EventController& event) override {
        if (!event.decided()) {
            const auto descriptions = event.optionDescriptions();  // only a relic option has a description
            const auto relic = std::find_if(descriptions.begin(), descriptions.end(),
                                            [](const std::string& text) { return !text.empty(); });
            event.choose(relic == descriptions.end() ? 0 : static_cast<std::size_t>(relic - descriptions.begin()));
        }
        event.continueToMap();
    }

protected:
    static app::InputSnapshot endTurn() {
        app::InputSnapshot input;
        input.endTurnKey = true;
        return input;
    }

    static std::optional<std::size_t> firstCard(const core::RunSession& session, const std::string& id) {
        for (std::size_t i = 0; i < session.player().deckSize(); ++i)
            if (session.player().cardAt(i).id() == id) return i;
        return std::nullopt;
    }

    const core::IContentCatalog& catalog_;

private:
    void plan(const app::BattleController& battle, const core::RunSession& session) {
        const core::CombatEngine& engine = battle.engine();
        const std::size_t target = weakestEnemy(engine);
        const int unblocked = std::max(0, incomingDamage(engine) - engine.player().block());
        if (const auto slot = potionToUse(engine, session, unblocked)) {
            usePotion(battle, *slot, target);
        } else if (const auto card = bestCard(engine, target, unblocked)) {
            playCard(battle, *card, target);
        } else {
            pending_.push_back(endTurn());
        }
    }

    static std::size_t weakestEnemy(const core::CombatEngine& engine) {
        std::size_t best = engine.enemyCount();
        for (std::size_t i = 0; i < engine.enemyCount(); ++i) {
            const core::Enemy& enemy = engine.enemy(i);
            if (enemy.isAlive() && (best == engine.enemyCount() || enemy.currentHp() < engine.enemy(best).currentHp()))
                best = i;
        }
        return best;
    }

    static int livingEnemies(const core::CombatEngine& engine) {
        int count = 0;
        for (std::size_t i = 0; i < engine.enemyCount(); ++i) count += engine.enemy(i).isAlive() ? 1 : 0;
        return count;
    }

    static int incomingDamage(const core::CombatEngine& engine) {
        int total = 0;
        for (std::size_t i = 0; i < engine.enemyCount(); ++i) {
            const core::Enemy& enemy = engine.enemy(i);
            if (enemy.isAlive()) total += engine.previewIntentDamage(i) * enemy.nextIntent().hits();
        }
        return total;
    }

    std::optional<std::size_t> potionToUse(const core::CombatEngine& engine, const core::RunSession& session,
                                           int unblocked) const {
        const core::Player& player = engine.player();
        const bool lowHp = player.currentHp() * 2 < player.maxHp();
        const bool bigFight = session.currentNode().nodeType() != core::NodeType::NormalCombat;
        for (std::size_t slot = 0; slot < static_cast<std::size_t>(player.potionSlots()); ++slot) {
            const core::Potion* potion = player.potionAt(slot);
            if (potion == nullptr) continue;
            const std::string& effect = catalog_.potion(potion->id()).effects().front().type();
            if (effect == "heal" ? lowHp : bigFight && (effect != "block" || unblocked > 0)) return slot;
        }
        return std::nullopt;
    }

    double cardValue(const core::CombatEngine& engine, const core::Card& card, std::size_t target,
                     int unblocked) const {
        const core::CardDefinition& definition = catalog_.card(card.id());
        const core::CardVersionDefinition& version = card.isUpgraded() ? definition.upgraded() : definition.base();
        const int living = livingEnemies(engine);
        double value = card.type() == core::CardType::Power ? 10.0 : 0.0;
        for (const core::EffectSpec& effect : version.effects()) {
            const std::string& type = effect.type();
            const int width = effect.target() == core::EffectTarget::AllEnemies ? living : 1;
            const int amount = effect.value() * effect.times();
            if (type == "damage" || type == "lifesteal")
                value += engine.previewDamage(engine.player(), engine.enemy(target), effect.value()) * effect.times() *
                         width;
            else if (type == "pureDamage") value += amount * width;
            else if (type == "block") value += 1.5 * std::min(amount, unblocked);
            else if (type == "strength") value += 6.0 * amount;
            else if (type == "vulnerable" || type == "weak") value += 3.0 * amount * width;
            else if (type == "energy") value += 5.0 * amount;
            else if (type == "draw") value += 3.0 * amount;
            else if (type == "heal") value += amount;
            else if (type == "loseHp") value -= amount;
        }
        return value;
    }

    std::optional<std::size_t> bestCard(const core::CombatEngine& engine, std::size_t target, int unblocked) const {
        std::optional<std::size_t> best;
        double bestScore = 0.0;
        for (std::size_t i = 0; i < engine.deck().size(core::Pile::Hand); ++i) {
            if (!engine.canPlay(i)) continue;
            const core::Card& card = engine.deck().cardAt(core::Pile::Hand, i);
            const double score = cardValue(engine, card, target, unblocked) / std::max(1, card.cost());
            if (score > bestScore) {
                bestScore = score;
                best = i;
            }
        }
        return best;
    }

    std::size_t bestUpgrade(const core::RunSession& session, const std::vector<std::size_t>& indices) const {
        std::size_t best = indices.front();
        int bestScore = -1;
        for (const std::size_t i : indices) {
            const core::Card& card = session.player().cardAt(i);
            const int score = static_cast<int>(card.rarity()) * 10 + (card.type() == core::CardType::Skill ? 0 : 2) +
                              (card.id() == "bash" ? 5 : 0);
            if (score > bestScore) {
                bestScore = score;
                best = i;
            }
        }
        return best;
    }

    // Keyboard for the first nine cards (digit, then click the enemy or Enter), drag for the tenth.
    void playCard(const app::BattleController& battle, std::size_t index, std::size_t target) {
        const core::CombatEngine& engine = battle.engine();
        const app::BattleLayout& layout = battle.layout();
        const bool needsTarget = engine.deck().cardAt(core::Pile::Hand, index).requiresTarget();
        const app::Vec2 enemyAt = layout.enemy(target, engine.enemyCount()).center();
        if (index < 9) {
            app::InputSnapshot select;
            select.digitPressed = static_cast<int>(index) + 1;
            app::InputSnapshot confirm;
            if (needsTarget) {
                confirm.mouse = enemyAt;
                confirm.leftPressed = confirm.leftDown = true;
            } else {
                confirm.enterPressed = true;
            }
            pending_.push_back(select);
            pending_.push_back(confirm);
            return;
        }
        app::InputSnapshot press;
        press.mouse = layout.handCard(index, engine.deck().size(core::Pile::Hand)).center();
        press.leftPressed = press.leftDown = true;
        app::InputSnapshot release;
        release.mouse = needsTarget ? enemyAt : app::Vec2{layout.player().center().x, layout.playLineY() - 40.0f};
        release.leftReleased = true;
        pending_.push_back(press);
        pending_.push_back(release);
    }

    void usePotion(const app::BattleController& battle, std::size_t slot, std::size_t target) {
        const core::CombatEngine& engine = battle.engine();
        app::InputSnapshot click;
        click.mouse = battle.layout().potionSlot(slot).center();
        click.leftPressed = click.leftDown = true;
        pending_.push_back(click);
        if (engine.player().potionAt(slot)->targeting() == core::Targeting::SingleEnemy) {
            app::InputSnapshot aim;
            aim.mouse = battle.layout().enemy(target, engine.enemyCount()).center();
            aim.leftPressed = aim.leftDown = true;
            pending_.push_back(aim);
        }
    }

    std::deque<app::InputSnapshot> pending_;  // the rest of a multi-frame gesture
};

// Never plays a card or potion: ends every turn (the defeat path).
class PassiveBot final : public GreedyBot {
public:
    using GreedyBot::GreedyBot;
    app::InputSnapshot battleInput(const app::BattleController& /*battle*/,
                                   const core::RunSession& /*session*/) override {
        return endTurn();
    }
};

}  // namespace game::sim
