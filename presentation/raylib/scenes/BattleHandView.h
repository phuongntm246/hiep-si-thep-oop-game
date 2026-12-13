#pragma once

#include "ResourceCache.h"
#include "fx/ParticleEmitter.h"
#include "fx/Spring.h"

#include <game/app/BattleController.h>

#include <raylib.h>

#include <optional>
#include <vector>

namespace game::core {
class Card;
}

namespace game::ui {

// The hand as a fanned arc of spring-driven cards. Pure view state: which cards are in hand, which are playable
// and what is dragged all come from the controller/engine every frame; this class only decides where each card
// is drawn. Cards entering fly in from the draw pile, cards leaving fly to the discard pile or dissolve (exhaust).
class BattleHandView final {
public:
    // `visible` is false while the enemy turn is still being animated (the new hand is dealt afterwards).
    void update(float dtSeconds, const app::BattleController& battle, app::Vec2 mouse, bool visible);
    void draw(const ResourceCache& res) const;
    void shakeActive();  // the last dragged/selected card was rejected

    std::optional<Vector2> activeCardTop() const;  // where the targeting arrow starts

private:
    struct CardView {
        const core::Card* card = nullptr;  // association: owned by the player's deck
        fx::Spring2 pos;
        fx::Spring rot;
        fx::Spring scale;
        fx::Tween shake;
        float delay = 0.0f;  // seconds before a freshly drawn card leaves the pile
        bool playable = false;
    };
    struct Ghost {
        const core::Card* card = nullptr;
        Vector2 from{};
        Vector2 to{};
        float rot = 0.0f;
        float scale = 1.0f;
        float age = 0.0f;
        bool exhaust = false;
    };

    void drawCard(const ResourceCache& res, const CardView& view, std::size_t index, bool lifted) const;

    std::vector<CardView> cards_;
    std::vector<Ghost> ghosts_;
    fx::ParticleEmitter embers_;  // exhaust dissolve
    std::optional<std::size_t> hovered_;
    std::optional<std::size_t> active_;
    const core::Card* lastActive_ = nullptr;
    bool dragging_ = false;
    bool interactive_ = false;
    Vector2 lastDrag_{};
};

}  // namespace game::ui
