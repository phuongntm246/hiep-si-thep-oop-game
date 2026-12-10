#include "scenes/RunStatusBar.h"

#include "Draw.h"

#include <game/app/UiText.h>
#include <game/core/Player.h>
#include <game/core/Potion.h>
#include <game/core/Relic.h>
#include <game/core/run/RunSession.h>

#include <string>

namespace game::ui {

void drawRunStatusBar(const ResourceCache& res, const core::RunSession& session) {
    DrawRectangle(0, 0, static_cast<int>(app::kScreenWidth), 48, Color{12, 12, 20, 230});
    DrawLine(0, 48, static_cast<int>(app::kScreenWidth), 48, theme::panelBorder);
    const core::Player& player = session.player();

    draw::text(res, FontRole::Body, player.name(), Vector2{16, 12}, theme::text);
    const std::string hp = std::string(app::text::kHp) + " " + std::to_string(player.currentHp()) + "/" +
                           std::to_string(player.maxHp());
    draw::bar(app::Rect{150, 14, 150, 20}, player.currentHp(), player.maxHp(), theme::hp, theme::hpBack);
    draw::textInBox(res, FontRole::Small, hp, app::Rect{150, 14, 150, 20}, theme::text);
    draw::text(res, FontRole::Body, std::string(app::text::kGold) + ": " + std::to_string(player.gold()),
               Vector2{320, 12}, theme::gold);
    draw::text(res, FontRole::Body,
               "Tầng " + std::to_string(session.currentStage()) + "/" + std::to_string(session.stageCount()),
               Vector2{460, 12}, theme::text);

    std::string relics = std::string(app::text::kRelic) + ":";
    for (std::size_t i = 0; i < player.relicCount(); ++i) {
        relics += (i == 0 ? " " : ", ") + player.relicAt(i).name();
    }
    if (player.relicCount() == 0) {
        relics += " —";
    }
    draw::text(res, FontRole::Small, relics, Vector2{590, 6}, theme::accent);

    std::string potions = std::string(app::text::kPotions) + ":";
    bool any = false;
    for (int slot = 0; slot < player.potionSlots(); ++slot) {
        if (const core::Potion* potion = player.potionAt(static_cast<std::size_t>(slot))) {
            potions += (any ? ", " : " ") + potion->name();
            any = true;
        }
    }
    if (!any) {
        potions += " —";
    }
    draw::text(res, FontRole::Small, potions, Vector2{590, 26}, theme::good);
}

}  // namespace game::ui
