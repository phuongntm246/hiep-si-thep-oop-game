#include "scenes/DeckViewScene.h"

#include "Draw.h"

#include <game/app/SceneNavigator.h>
#include <game/app/UiText.h>
#include <game/core/Player.h>
#include <game/core/run/RunSession.h>

#include <string>
#include <vector>

namespace game::ui {

DeckViewScene::DeckViewScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      run_(ctx.run),
      grid_(app::Rect{50.0f, 110.0f, 1180.0f, 530.0f}),
      back_(app::text::kBack, app::Rect{app::kScreenWidth / 2.0f - 120.0f, 652.0f, 240.0f, 52.0f},
            ButtonStyle::Primary) {}

void DeckViewScene::onEnter() {
    std::vector<const core::Card*> cards;
    if (run_.has()) {
        const core::Player& player = run_.session().player();
        for (std::size_t i = 0; i < player.deckSize(); ++i) {
            cards.push_back(&player.cardAt(i));
        }
    }
    grid_.setCards(std::move(cards));
    grid_.setEnabled(false);  // view only: hovering highlights nothing, clicks select nothing
}

void DeckViewScene::handleInput(const app::InputSnapshot& input) {
    if (input.escPressed || clicked(back_, input)) {
        nav().pop();
        return;
    }
    grid_.handle(input);  // paging only
}

void DeckViewScene::update(float /*dtSeconds*/) {}

void DeckViewScene::draw() const {
    draw::shadeScreen(Color{8, 8, 14, 248});  // nearly opaque: the screen underneath must not bleed through
    const std::size_t count = run_.has() ? run_.session().player().deckSize() : 0;
    draw::textCentered(res(), FontRole::Heading, std::string(app::text::kDeck) + " (" + std::to_string(count) + ")",
                       Vector2{app::kScreenWidth / 2.0f, 70.0f}, theme::gold);
    grid_.draw(res());
    back_.draw(res());
}

}  // namespace game::ui
