#include "scenes/ShopScene.h"

#include "Draw.h"
#include "scenes/RunStatusBar.h"

#include <game/app/UiText.h>
#include <game/core/Card.h>
#include <game/core/Player.h>
#include <game/core/run/RunSession.h>

#include <cmath>
#include <string>

namespace game::ui {

namespace {

constexpr float kCenterX = app::kScreenWidth / 2.0f;
constexpr float kCardWidth = 150.0f;
constexpr float kCardTileHeight = 256.0f;
constexpr float kCardGap = 30.0f;
constexpr float kCardShelfTop = 122.0f;
constexpr float kItemWidth = 232.0f;
constexpr float kItemHeight = 190.0f;
constexpr float kItemGap = 14.0f;
constexpr float kItemShelfTop = 404.0f;

struct KindStyle {
    const char* label;
    Color color;
    decor::Icon icon;
    std::string (*iconFor)(const ResourceCache&, const std::string&);  // the item's own icon asset, if the kind has one
    std::string (*artFor)(const ResourceCache&, const std::string&);   // generic painting when that icon is missing
};

// Pure presentation of the offer's display category; what an offer does lives in the offer itself.
// Exhaustive switch: with -Werror=switch a new ItemKind does not build until it has a style here.
const KindStyle& styleOf(core::ItemKind kind) {
    static constexpr KindStyle kCard{"Thẻ bài", Color{214, 110, 90, 255}, decor::Icon::Card, nullptr, nullptr};
    static constexpr KindStyle kPotion{app::text::kPotions, Color{110, 200, 120, 255}, decor::Icon::Potion, &icons::potion,
                                       &art::potionFor};
    static constexpr KindStyle kRelic{app::text::kRelic, Color{180, 136, 246, 255}, decor::Icon::Relic, &icons::relic,
                                      &art::relicFor};
    switch (kind) {
        case core::ItemKind::Card: return kCard;
        case core::ItemKind::Potion: return kPotion;
        case core::ItemKind::Relic: return kRelic;
    }
    return kCard;  // unreachable for a valid enum value
}

void drawShelf(float y, float left, float width) {
    DrawRectangleGradientV(static_cast<int>(left), static_cast<int>(y), static_cast<int>(width), 12, Color{120, 82, 46, 255},
                           Color{62, 40, 24, 255});
    DrawRectangle(static_cast<int>(left), static_cast<int>(y), static_cast<int>(width), 2, Color{176, 128, 76, 255});
    DrawRectangleGradientV(static_cast<int>(left), static_cast<int>(y + 12.0f), static_cast<int>(width), 12, Color{0, 0, 0, 110},
                           Color{0, 0, 0, 0});
}

// Hooded trader with a lantern, built from primitives.
void drawMerchant(Vector2 c, float time) {
    const float sway = 2.0f * std::sin(time * 1.6f);
    decor::glow(Vector2{c.x + 40.0f, c.y + 6.0f + sway}, 46.0f, Color{255, 200, 90, 80});
    DrawCircleV(Vector2{c.x, c.y + 26.0f}, 30.0f, Color{38, 70, 66, 255});
    DrawRectangleRounded(Rectangle{c.x - 30.0f, c.y + 20.0f, 60.0f, 30.0f}, 0.3f, 6, Color{38, 70, 66, 255});
    DrawCircleV(Vector2{c.x, c.y - 6.0f}, 20.0f, Color{52, 96, 88, 255});
    DrawTriangle(Vector2{c.x, c.y - 36.0f}, Vector2{c.x - 19.0f, c.y - 10.0f}, Vector2{c.x + 19.0f, c.y - 10.0f}, Color{52, 96, 88, 255});
    DrawCircleV(Vector2{c.x, c.y - 2.0f}, 12.0f, Color{12, 16, 20, 255});
    DrawCircleV(Vector2{c.x - 5.0f, c.y - 3.0f}, 2.0f, Color{255, 220, 120, 255});
    DrawCircleV(Vector2{c.x + 5.0f, c.y - 3.0f}, 2.0f, Color{255, 220, 120, 255});
    DrawLineEx(Vector2{c.x + 22.0f, c.y + 16.0f}, Vector2{c.x + 40.0f, c.y - 8.0f + sway}, 3.0f, Color{120, 90, 50, 255});
    DrawRectangleRounded(Rectangle{c.x + 33.0f, c.y - 6.0f + sway, 14.0f, 20.0f}, 0.4f, 4, Color{255, 214, 120, 255});
    DrawRectangleLinesEx(Rectangle{c.x + 33.0f, c.y - 6.0f + sway, 14.0f, 20.0f}, 2.0f, Color{120, 90, 50, 255});
}

}  // namespace

ShopScene::ShopScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      controller_(ctx.services, ctx.run, nav),
      catalog_(ctx.services.game.content()),
      deck_(app::Rect{50.0f, 136.0f, 1180.0f, 500.0f}),
      leave_(app::text::kLeaveShop, app::Rect{app::kScreenWidth - 296.0f, 644.0f, 260.0f, 54.0f}, ButtonStyle::Primary),
      cancel_(app::text::kCancel, app::Rect{kCenterX - 120.0f, 652.0f, 240.0f, 52.0f}),
      clock_(&ctx.services.settings) {
    // Display-only faces for the card offers; buying still goes through the controller.
    for (std::size_t i = 0; i < controller_.offerCount(); ++i) {
        const core::ShopOffer& offer = controller_.offer(i);
        previews_.push_back(offer.kind() == core::ItemKind::Card ? ctx.services.game.cards().createCard(offer.id(), false)
                                                                 : nullptr);
    }
    layoutTiles();
}

ShopScene::~ShopScene() = default;

OfferTile::Content ShopScene::contentOf(std::size_t offerIndex) const {
    const core::ShopOffer& offer = controller_.offer(offerIndex);
    const KindStyle& style = styleOf(offer.kind());
    return OfferTile::Content{style.label, offer.name(), offer.description(), offer.price(), offer.isSold(), style.color,
                              controller_.canAfford(offerIndex), app::text::kSold, style.icon, previews_[offerIndex].get(),
                              style.iconFor != nullptr ? style.iconFor(res(), offer.id()) : std::string(),
                              style.artFor != nullptr ? style.artFor(res(), offer.id()) : std::string()};
}

OfferTile::Content ShopScene::removalContent() const {
    return OfferTile::Content{"Dịch vụ (1 lần)", app::text::kRemoveCard, "Loại bỏ 1 thẻ khỏi bộ bài.",
                              controller_.removalPrice(), !controller_.removalAvailable(), theme::bad,
                              controller_.canAffordRemoval(), app::text::kUsed, decor::Icon::Trash, nullptr, "", ""};
}

void ShopScene::layoutTiles() {
    const std::size_t offerCount = controller_.offerCount();
    std::size_t cardCount = 0;
    for (std::size_t i = 0; i < offerCount; ++i) {
        cardCount += previews_[i] ? 1U : 0U;
    }
    const std::size_t itemCount = offerCount - cardCount + 1;  // + the removal service
    const float cardsWidth = static_cast<float>(cardCount) * (kCardWidth + kCardGap) - kCardGap;
    const float itemsWidth = static_cast<float>(itemCount) * (kItemWidth + kItemGap) - kItemGap;
    float cardX = kCenterX - cardsWidth / 2.0f;
    float itemX = kCenterX - itemsWidth / 2.0f;
    tiles_.clear();
    for (std::size_t i = 0; i < offerCount; ++i) {
        if (previews_[i]) {
            tiles_.emplace_back(contentOf(i), app::Rect{cardX, kCardShelfTop, kCardWidth, kCardTileHeight});
            cardX += kCardWidth + kCardGap;
        } else {
            tiles_.emplace_back(contentOf(i), app::Rect{itemX, kItemShelfTop, kItemWidth, kItemHeight});
            itemX += kItemWidth + kItemGap;
        }
    }
    tiles_.emplace_back(removalContent(), app::Rect{itemX, kItemShelfTop, kItemWidth, kItemHeight});
}

void ShopScene::refreshTiles() {
    const std::size_t offerCount = controller_.offerCount();
    for (std::size_t i = 0; i < offerCount; ++i) {
        tiles_[i].setContent(contentOf(i));
    }
    tiles_[offerCount].setContent(removalContent());
}

void ShopScene::refreshDeck() {
    std::vector<const core::Card*> cards;
    const core::Player& player = controller_.session().player();
    for (std::size_t i = 0; i < player.deckSize(); ++i) {
        cards.push_back(&player.cardAt(i));
    }
    deck_.setCards(std::move(cards));
}

void ShopScene::showResult(core::ShopResult result, std::size_t tileIndex) {
    if (result == core::ShopResult::Ok) {
        res().play(Sfx::Buy);
        toast_.show("Giao dịch thành công", theme::good, 1.5f);
    } else {
        res().play(Sfx::Error);
        tiles_[tileIndex].reject();
        toast_.show(controller_.message(), theme::bad, 2.0f, true);
    }
    refreshTiles();
}

void ShopScene::handleInput(const app::InputSnapshot& input) {
    mouse_ = input.mouse;
    const std::size_t offerCount = controller_.offerCount();
    if (removing_) {
        if (input.escPressed || clicked(cancel_, input)) {
            removing_ = false;
            return;
        }
        deck_.handle(input);
        if (const auto picked = deck_.takeClicked()) {
            const core::ShopResult result = controller_.removeCard(*picked);
            showResult(result, offerCount);
            removing_ = false;  // success or not, back to the shelves where the message and the shake are visible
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
    bool handled = false;
    for (std::size_t i = 0; i < tiles_.size(); ++i) {
        if (!tiles_[i].handle(input) || handled) {  // every tile still tracks hover and its own tweens
            continue;
        }
        handled = true;
        if (i < offerCount) {
            showResult(controller_.buy(i), i);
        } else {
            res().play(Sfx::Click);
            refreshDeck();
            removing_ = true;
        }
    }
}

void ShopScene::update(float dtSeconds) {
    clock_.tick(dtSeconds);
    toast_.update(dtSeconds);
    for (std::size_t i = 0; i < tiles_.size(); ++i) {
        tiles_[i].setReveal(clock_.progress(0.15f + 0.05f * static_cast<float>(i), 0.4f));
        tiles_[i].update(clock_.step());
    }
    for (Widget* widget : {static_cast<Widget*>(&deck_), static_cast<Widget*>(&leave_), static_cast<Widget*>(&cancel_)}) {
        widget->update(clock_.step());
    }
}

void ShopScene::draw() const {
    decor::backdrop(decor::Mood::Shop, clock_.time());
    // Merchant header.
    drawMerchant(Vector2{70.0f, 88.0f}, clock_.time());
    decor::shadowTextAt(res(), FontRole::Heading, app::text::kShop, Vector2{128.0f, 66.0f}, theme::gold);
    draw::text(res(), FontRole::Small, "“Hàng tốt giá hời, lữ khách cứ xem thoải mái!”", Vector2{128.0f, 98.0f},
               Color{190, 210, 200, 255});
    drawShelf(kCardShelfTop + kCardTileHeight + 6.0f, 150.0f, app::kScreenWidth - 300.0f);
    drawShelf(kItemShelfTop + kItemHeight + 6.0f, 24.0f, app::kScreenWidth - 48.0f);
    // Hovered tile last so its lift and glow sit above the neighbours.
    for (const OfferTile& tile : tiles_) {
        if (!tile.hovered()) tile.draw(res());
    }
    for (const OfferTile& tile : tiles_) {
        if (tile.hovered()) tile.draw(res());
    }
    draw::text(res(), FontRole::Small, "Nhấp vào món hàng để mua", Vector2{36.0f, 650.0f}, theme::textDim);
    draw::text(res(), FontRole::Small, "Giá đỏ: chưa đủ Vàng", Vector2{36.0f, 674.0f}, theme::textDim);
    leave_.draw(res());

    if (removing_) {
        draw::shadeScreen(Color{8, 8, 14, 244});  // nearly opaque: the shelves must not show through the cards
        decor::shadowText(res(), FontRole::Heading,
                          std::string(app::text::kRemoveCard) + " — " + std::to_string(controller_.removalPrice()) + " " +
                              app::text::kGold,
                          Vector2{kCenterX, 92.0f}, theme::gold);
        draw::textCentered(res(), FontRole::Small, "Chọn 1 thẻ để loại khỏi bộ bài", Vector2{kCenterX, 120.0f}, theme::textDim);
        deck_.draw(res());
        cancel_.draw(res());
    }
    drawRunStatusBar(res(), controller_.session(), catalog_, mouse_);
    toast_.draw(res(), 668.0f);
    decor::sceneFade(clock_.progress(0.0f, 0.35f));
}

}  // namespace game::ui
