#pragma once

#include "ResourceCache.h"
#include "fx/Spring.h"

#include <game/app/Geometry.h>
#include <game/app/VisualEventQueue.h>

#include <raylib.h>

#include <cstddef>
#include <string>
#include <vector>

namespace game::ui {

// What the battle renderer feeds a figure each frame: values the animations have reached, never rules.
struct CombatantFrame {
    app::Rect box;  // layout slot of the figure (HP bar, name and badges hang below it)
    std::string name;
    int hp = 0;
    int maxHp = 1;
    int block = 0;
    std::vector<app::VisualEventQueue::StatusChip> statuses;
    bool targeted = false;  // highlighted as the current drop target
    float alpha = 1.0f;     // < 1 while the defeat animation plays
    float time = 0.0f;
};

// Animated battle figure (Inheritance + Template Method in the view layer): draw() fixes the order
// aura -> shadow -> illustration -> HP bar -> name -> status badges; subclasses only say what they look like.
// The illustration is the painted picture (assets/art/figures) when it exists, else the tinted icon.
class CombatantView {
public:
    virtual ~CombatantView() = default;

    void update(float dtSeconds, int shownHp);
    void hit();    // shake + white flash
    void lunge();  // attack step towards the opponent
    void draw(const ResourceCache& res, const CombatantFrame& frame) const;

    Vector2 figureCenter(const CombatantFrame& frame) const;
    // Both sit inside BattleLayout::combatantFooter(box).
    static app::Rect healthBar(const app::Rect& box);
    static app::Rect statusBadge(const app::Rect& box, std::size_t index, std::size_t count);

protected:
    CombatantView() = default;
    CombatantView(const CombatantView&) = default;
    CombatantView& operator=(const CombatantView&) = default;

    void flash();  // white flash without the shake (a figure changing form)

    virtual std::string artName(const ResourceCache& res) const = 0;  // painted picture (ResourceCache::art)
    virtual std::string iconName(const ResourceCache& res) const = 0;  // drawn when the picture is missing
    virtual Color bodyColor() const = 0;
    virtual float facing() const = 0;                    // +1 looks/lunges right, -1 left
    virtual float figureSize() const { return 168.0f; }  // drawn height of the figure, feet on the slot's floor
    virtual void drawAura(const CombatantFrame& /*frame*/, Vector2 /*center*/) const {}

private:
    void drawPainted(const Texture2D& picture, const Texture2D* silhouette, const CombatantFrame& frame, Vector2 center,
                     float breath) const;
    void drawIcon(const ResourceCache& res, const CombatantFrame& frame, Vector2 center, float breath) const;
    void drawHealth(const ResourceCache& res, const CombatantFrame& frame) const;
    void drawStatuses(const ResourceCache& res, const CombatantFrame& frame) const;

    fx::Tween hit_;
    fx::Tween flash_;
    fx::Tween lunge_;
    float trailHp_ = -1.0f;   // the pale "damage just taken" part of the HP bar
    float trailHold_ = 0.0f;  // seconds before the trail starts shrinking
    int lastHp_ = -1;
};

class HeroView final : public CombatantView {
protected:
    std::string artName(const ResourceCache& res) const override;
    std::string iconName(const ResourceCache& res) const override;
    Color bodyColor() const override { return Color{150, 176, 214, 255}; }
    float facing() const override { return 1.0f; }
    float figureSize() const override { return 212.0f; }
};

class EnemyView final : public CombatantView {
public:
    enum class Tier { Normal, Elite, Boss };
    EnemyView(std::string enemyId, Tier tier) : id_(std::move(enemyId)), tier_(tier) {}

    // Phase 2 of the boss: red aura and, when the picture exists, the enraged art (swapped in with a flash).
    void setEnraged(bool enraged);

protected:
    std::string artName(const ResourceCache& res) const override;
    std::string iconName(const ResourceCache& res) const override;
    Color bodyColor() const override;
    float facing() const override { return -1.0f; }
    float figureSize() const override;
    void drawAura(const CombatantFrame& frame, Vector2 center) const override;

private:
    std::string id_;
    Tier tier_;
    bool enraged_ = false;
};

}  // namespace game::ui
