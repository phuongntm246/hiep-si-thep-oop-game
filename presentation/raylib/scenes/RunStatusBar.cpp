#include "scenes/RunStatusBar.h"

#include "Draw.h"
#include "widgets/Decor.h"

#include <game/app/UiText.h>
#include <game/core/Player.h>
#include <game/core/Potion.h>
#include <game/core/Relic.h>
#include <game/core/run/IContentCatalog.h>
#include <game/core/run/RunSession.h>

#include <algorithm>
#include <functional>
#include <string>

namespace game::ui {

namespace {

// Stable per-item tint so the same relic/potion always has the same colour (pure decoration).
Color tintOf(const std::string& id, float saturation) {
    const float hue = static_cast<float>(std::hash<std::string>{}(id) % 360U);
    return ColorFromHSV(hue, saturation, 0.95f);
}

struct Tip {
    std::string title;
    std::string body;
    bool active = false;
};

}  // namespace

void drawRunStatusBar(const ResourceCache& res, const core::RunSession& session, const core::IContentCatalog& catalog,
                      app::Vec2 mouse) {
    const int width = static_cast<int>(app::kScreenWidth);
    const int height = static_cast<int>(kRunStatusBarHeight);
    DrawRectangleGradientV(0, 0, width, height, Color{26, 24, 38, 250}, Color{12, 11, 20, 250});
    DrawRectangle(0, height - 2, width, 2, Color{196, 160, 84, 200});
    DrawRectangleGradientV(0, height, width, 10, Color{0, 0, 0, 110}, Color{0, 0, 0, 0});
    const core::Player& player = session.player();
    const float mid = kRunStatusBarHeight / 2.0f - 1.0f;
    Tip tip;

    // Hero name plate.
    decor::shadowTextAt(res, FontRole::Heading, player.name(), Vector2{20.0f, mid - 15.0f}, theme::gold);
    float x = 30.0f + draw::measure(res, FontRole::Heading, player.name()).x + 26.0f;

    // HP: heart, numbers and a slim bar underneath.
    decor::icon(res, decor::Icon::Heart, Vector2{x, mid}, 12.0f, theme::hp);
    const std::string hp = std::to_string(player.currentHp()) + "/" + std::to_string(player.maxHp());
    decor::shadowTextAt(res, FontRole::Body, hp, Vector2{x + 20.0f, mid - 16.0f}, Color{255, 150, 140, 255});
    const float hpWidth = std::max(72.0f, draw::measure(res, FontRole::Body, hp).x);
    draw::bar(app::Rect{x + 20.0f, mid + 10.0f, hpWidth, 5.0f}, player.currentHp(), player.maxHp(), theme::hp,
              theme::hpBack);
    x += 20.0f + hpWidth + 34.0f;

    decor::icon(res, decor::Icon::Coin, Vector2{x, mid}, 12.0f, theme::gold);
    const std::string gold = std::to_string(player.gold());
    decor::shadowTextAt(res, FontRole::Body, gold, Vector2{x + 20.0f, mid - 11.0f}, theme::gold);
    x += 20.0f + draw::measure(res, FontRole::Body, gold).x + 34.0f;

    decor::icon(res, decor::Icon::Stairs, Vector2{x, mid}, 11.0f, Color{170, 190, 240, 255});
    const std::string floor = "Tầng " + std::to_string(session.currentStage()) + "/" + std::to_string(session.stageCount());
    decor::shadowTextAt(res, FontRole::Body, floor, Vector2{x + 22.0f, mid - 11.0f}, theme::text);
    x += 22.0f + draw::measure(res, FontRole::Body, floor).x + 40.0f;

    // Potion slots (empty slots stay visible so the capacity is clear).
    for (int slot = 0; slot < player.potionSlots(); ++slot) {
        const Vector2 c{x + 16.0f, mid};
        DrawCircleV(c, 17.0f, Color{8, 8, 14, 255});
        DrawRing(c, 15.5f, 17.0f, 0.0f, 360.0f, 28, Color{92, 96, 140, 255});
        if (const core::Potion* potion = player.potionAt(static_cast<std::size_t>(slot))) {
            decor::iconNamed(res, icons::potion(res, potion->id()), decor::Icon::Potion, c, 11.0f, tintOf(potion->id(), 0.45f));
            if (CheckCollisionPointCircle(draw::rl(mouse), c, 17.0f)) {
                tip = Tip{potion->name(), catalog.potion(potion->id()).description(), true};
                DrawRing(c, 17.0f, 19.0f, 0.0f, 360.0f, 28, theme::gold);
            }
        } else if (CheckCollisionPointCircle(draw::rl(mouse), c, 17.0f)) {
            tip = Tip{app::text::kPotions, "Ô trống", true};
        }
        x += 40.0f;
    }
    x += 18.0f;
    DrawRectangleV(Vector2{x - 10.0f, 12.0f}, Vector2{1.0f, kRunStatusBarHeight - 26.0f}, Color{92, 96, 140, 160});

    // Relics.
    if (player.relicCount() == 0) {
        draw::text(res, FontRole::Small, std::string(app::text::kRelic) + ": —", Vector2{x + 4.0f, mid - 9.0f},
                   theme::textDim);
    }
    for (std::size_t i = 0; i < player.relicCount(); ++i) {
        const core::Relic& relic = player.relicAt(i);
        const Vector2 c{x + 18.0f, mid};
        DrawCircleV(c, 17.0f, Color{8, 8, 14, 255});
        DrawRing(c, 15.5f, 17.0f, 0.0f, 360.0f, 28, Color{150, 126, 80, 255});
        decor::iconNamed(res, icons::relic(res, relic.id()), decor::Icon::Relic, c, 11.5f, tintOf(relic.id(), 0.4f));
        if (CheckCollisionPointCircle(draw::rl(mouse), c, 17.0f)) {
            tip = Tip{relic.name(), catalog.relic(relic.id()).description(), true};
            DrawRing(c, 17.0f, 19.0f, 0.0f, 360.0f, 28, theme::gold);
        }
        x += 40.0f;
    }
    if (tip.active) {
        draw::tooltip(res, tip.title, tip.body, mouse);
    }
}

}  // namespace game::ui
