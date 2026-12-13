#include "scenes/DeckViewScene.h"

#include "Draw.h"

#include <game/app/SceneNavigator.h>
#include <game/app/UiText.h>
#include <game/core/Card.h>
#include <game/core/Player.h>
#include <game/core/run/RunSession.h>

#include <array>
#include <string>
#include <vector>

namespace game::ui {

namespace {

constexpr float kCenterX = app::kScreenWidth / 2.0f;
constexpr std::array<core::CardType, 3> kTypes{core::CardType::Attack, core::CardType::Skill, core::CardType::Power};

std::vector<std::string> filterLabels() {
    std::vector<std::string> labels{"Tất cả"};
    for (const core::CardType type : kTypes) {
        labels.push_back(app::text::of(type));
    }
    return labels;
}

}  // namespace

DeckViewScene::DeckViewScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      run_(ctx.run),
      filter_(filterLabels(), app::Rect{kCenterX - 300.0f, 84.0f, 600.0f, 46.0f}),
      grid_(app::Rect{50.0f, 152.0f, 1180.0f, 486.0f}),
      back_(app::text::kBack, app::Rect{kCenterX - 120.0f, 652.0f, 240.0f, 52.0f}, ButtonStyle::Primary),
      clock_(&ctx.services.settings) {
    grid_.setSelectable(false);  // view only: hovering zooms, clicks select nothing
}

void DeckViewScene::onEnter() { applyFilter(); }

void DeckViewScene::applyFilter() {
    std::vector<const core::Card*> cards;
    if (run_.has()) {
        const core::Player& player = run_.session().player();
        const std::size_t tab = filter_.selected();
        for (std::size_t i = 0; i < player.deckSize(); ++i) {
            const core::Card& card = player.cardAt(i);
            if (tab == 0 || card.type() == kTypes[tab - 1]) {
                cards.push_back(&card);
            }
        }
    }
    grid_.setCards(std::move(cards));
}

void DeckViewScene::handleInput(const app::InputSnapshot& input) {
    if (input.escPressed || clicked(back_, input)) {
        nav().pop();
        return;
    }
    if (filter_.handle(input)) {
        res().play(Sfx::Click);
        applyFilter();
        return;
    }
    grid_.handle(input);  // paging + hover zoom only
}

void DeckViewScene::update(float dtSeconds) {
    clock_.tick(dtSeconds);
    grid_.update(clock_.step());
    back_.update(clock_.step());
}

void DeckViewScene::draw() const {
    draw::shadeScreen(Color{8, 8, 14, 252});  // nearly opaque: the screen underneath must not bleed through
    decor::vignette(0.5f);
    const std::size_t count = run_.has() ? run_.session().player().deckSize() : 0;
    std::string heading = std::string(app::text::kDeck) + " (" + std::to_string(count) + ")";
    if (filter_.selected() != 0) {
        heading += "  •  đang hiện " + std::to_string(grid_.size());
    }
    const float headingLeft = kCenterX - draw::measure(res(), FontRole::Heading, heading).x / 2.0f;
    if (const Texture2D* back = res().art(art::kCardBack)) {
        // Two painted card backs fanned like a small deck.
        draw::picture(*back, Vector2{headingLeft - 46.0f, 50.0f}, 54.0f, Color{150, 140, 130, 255}, -14.0f);
        draw::picture(*back, Vector2{headingLeft - 34.0f, 49.0f}, 54.0f, WHITE, 6.0f);
    } else {
        decor::icon(res(), decor::Icon::Card, Vector2{headingLeft - 26.0f, 48.0f}, 13.0f, theme::gold);
    }
    decor::shadowText(res(), FontRole::Heading, heading, Vector2{kCenterX, 48.0f}, theme::gold);
    filter_.draw(res());
    if (grid_.size() == 0) {
        draw::textCentered(res(), FontRole::Body, "Không có thẻ nào thuộc loại này", Vector2{kCenterX, 360.0f}, theme::textDim);
    }
    back_.draw(res());
    grid_.draw(res());
    decor::sceneFade(clock_.progress(0.0f, 0.2f) * 0.5f + 0.5f);
}

}  // namespace game::ui
