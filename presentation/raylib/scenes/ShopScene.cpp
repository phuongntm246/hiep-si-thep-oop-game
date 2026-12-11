#include "scenes/ShopScene.h"

#include "Draw.h"
#include "scenes/RunStatusBar.h"

#include <game/app/UiText.h>
#include <game/core/Player.h>
#include <game/core/run/RunSession.h>

#include <string>

namespace game::ui {

namespace {

constexpr std::size_t kColumns = 5;
constexpr float kTileWidth = 224.0f;
constexpr float kTileHeight = 200.0f;
constexpr float kGap = 16.0f;

app::Rect tileRect(std::size_t index) {
    const float total = static_cast<float>(kColumns) * kTileWidth + static_cast<float>(kColumns - 1) * kGap;
    const float left = (app::kScreenWidth - total) / 2.0f;
    const auto col = static_cast<float>(index % kColumns);
    const auto row = static_cast<float>(index / kColumns);
    return app::Rect{left + col * (kTileWidth + kGap), 130.0f + row * (kTileHeight + kGap), kTileWidth, kTileHeight};
}

struct KindStyle {
    const char* label;
    Color color;
};

// Pure presentation of the offer's display category; what an offer does lives in the offer itself.
// Exhaustive switch: with -Werror=switch a new ItemKind does not build until it has a style here.
const KindStyle& styleOf(core::ItemKind kind) {
    static constexpr KindStyle kCard{"Thẻ bài", Color{200, 90, 80, 255}};
    static constexpr KindStyle kPotion{app::text::kPotions, theme::good};
    static constexpr KindStyle kRelic{app::text::kRelic, theme::accent};
    switch (kind) {
        case core::ItemKind::Card: return kCard;
        case core::ItemKind::Potion: return kPotion;
        case core::ItemKind::Relic: return kRelic;
    }
    return kCard;  // unreachable for a valid enum value
}

}  // namespace

ShopScene::ShopScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      controller_(ctx.services, ctx.run, nav),
      deck_(app::Rect{60.0f, 130.0f, 1160.0f, 500.0f}),
      leave_(app::text::kLeaveShop, app::Rect{app::kScreenWidth - 300.0f, 650.0f, 260.0f, 54.0f},
             ButtonStyle::Primary),
      cancel_(app::text::kCancel, app::Rect{app::kScreenWidth / 2.0f - 120.0f, 650.0f, 240.0f, 52.0f}) {
    refreshTiles();
}

void ShopScene::refreshTiles() {
    tiles_.clear();
    const std::size_t offerCount = controller_.offerCount();
    for (std::size_t i = 0; i < offerCount; ++i) {
        const core::ShopOffer& offer = controller_.offer(i);
        const KindStyle& style = styleOf(offer.kind());
        OfferTile::Content content{style.label, offer.name(), offer.description(), offer.price(), offer.isSold(),
                                   style.color, controller_.canAfford(i), app::text::kSold};
        tiles_.emplace_back(std::move(content), tileRect(i));
    }
    OfferTile::Content removal{app::text::kRemoveCard, "Loại bỏ 1 thẻ khỏi bộ bài", "Chỉ dùng được một lần mỗi cửa hàng.",
                               controller_.removalPrice(), !controller_.removalAvailable(), theme::bad,
                               controller_.canAffordRemoval(), app::text::kUsed};
    tiles_.emplace_back(std::move(removal), tileRect(offerCount));
}

void ShopScene::refreshDeck() {
    std::vector<const core::Card*> cards;
    const core::Player& player = controller_.session().player();
    for (std::size_t i = 0; i < player.deckSize(); ++i) {
        cards.push_back(&player.cardAt(i));
    }
    deck_.setCards(std::move(cards));
}

void ShopScene::showResult(core::ShopResult result) {
    if (result == core::ShopResult::Ok) {
        res().play(Sfx::Buy);
        toast_.show("Giao dịch thành công", theme::good, 1.5f);
    } else {
        res().play(Sfx::Error);
        toast_.show(controller_.message(), theme::bad);
    }
    refreshTiles();
}

void ShopScene::handleInput(const app::InputSnapshot& input) {
    if (removing_) {
        if (input.escPressed || clicked(cancel_, input)) {
            removing_ = false;
            return;
        }
        deck_.handle(input);
        if (const auto picked = deck_.takeClicked()) {
            const core::ShopResult result = controller_.removeCard(*picked);
            showResult(result);
            if (result == core::ShopResult::Ok) {
                removing_ = false;
            }
        }
        return;
    }
    if (input.escPressed) {
        controller_.openPause();
        return;
    }
    if (clicked(leave_, input)) {
        controller_.leave();
        return;
    }
    const std::size_t offerCount = controller_.offerCount();
    for (std::size_t i = 0; i < tiles_.size(); ++i) {
        if (!tiles_[i].handle(input)) {
            continue;
        }
        if (i < offerCount) {
            showResult(controller_.buy(i));
        } else {
            res().play(Sfx::Click);
            refreshDeck();
            removing_ = true;
        }
        return;
    }
}

void ShopScene::update(float dtSeconds) { toast_.update(dtSeconds); }

void ShopScene::draw() const {
    draw::backgroundGradient();
    drawRunStatusBar(res(), controller_.session());
    if (removing_) {
        draw::textCentered(res(), FontRole::Heading,
                           std::string(app::text::kRemoveCard) + " — " + std::to_string(controller_.removalPrice()) +
                               " " + app::text::kGold,
                           Vector2{app::kScreenWidth / 2.0f, 92.0f}, theme::gold);
        deck_.draw(res());
        cancel_.draw(res());
    } else {
        draw::textCentered(res(), FontRole::Heading, app::text::kShop, Vector2{app::kScreenWidth / 2.0f, 86.0f},
                           theme::gold);
        for (const OfferTile& tile : tiles_) {
            tile.draw(res());
        }
        draw::text(res(), FontRole::Heading,
                   std::string(app::text::kGold) + ": " + std::to_string(controller_.gold()), Vector2{48.0f, 660.0f},
                   theme::gold);
        leave_.draw(res());
    }
    toast_.draw(res(), 610.0f);
}

}  // namespace game::ui
