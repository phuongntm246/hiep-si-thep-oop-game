#include "scenes/MainMenuScene.h"

#include "Draw.h"

#include <game/app/UiText.h>

#include <cmath>

namespace game::ui {

namespace {

constexpr float kButtonWidth = 360.0f;
constexpr float kButtonHeight = 58.0f;
constexpr float kButtonX = (app::kScreenWidth - kButtonWidth) / 2.0f;
constexpr float kCenterX = app::kScreenWidth / 2.0f;

app::Rect menuSlot(int row) {
    return app::Rect{kButtonX, 322.0f + 72.0f * static_cast<float>(row), kButtonWidth, kButtonHeight};
}

// Slowly turning rune circle behind the title.
void drawSigil(Vector2 c, float time, float opacity) {
    const Color gold = decor::alpha(theme::gold, 0.30f * opacity);
    decor::glow(c, 330.0f, decor::alpha(Color{255, 150, 60, 255}, 0.13f * opacity));
    DrawRing(c, 150.0f, 152.0f, 0.0f, 360.0f, 96, gold);
    DrawRing(c, 122.0f, 123.0f, 0.0f, 360.0f, 96, decor::alpha(gold, 0.6f));
    for (int i = 0; i < 24; ++i) {
        const float angle = time * 0.12f + static_cast<float>(i) * 0.2618f;
        const float inner = i % 2 == 0 ? 126.0f : 136.0f;
        DrawLineEx(Vector2{c.x + inner * std::cos(angle), c.y + inner * std::sin(angle)},
                   Vector2{c.x + 148.0f * std::cos(angle), c.y + 148.0f * std::sin(angle)}, 2.0f, gold);
    }
    for (int i = 0; i < 6; ++i) {
        const float angle = -time * 0.08f + static_cast<float>(i) * 1.0472f;
        DrawPoly(Vector2{c.x + 164.0f * std::cos(angle), c.y + 164.0f * std::sin(angle)}, 4, 6.0f, 0.0f, gold);
    }
}

}  // namespace

MainMenuScene::MainMenuScene(app::SceneNavigator& nav, const SceneContext& ctx)
    : UiScene(nav, ctx.res),
      controller_(ctx.services, ctx.run, nav),
      newRun_(app::text::kNewRun, menuSlot(0), ButtonStyle::Primary),
      continue_(app::text::kContinue, menuSlot(1)),
      settings_(app::text::kSettings, menuSlot(2)),
      quit_(app::text::kQuit, menuSlot(3), ButtonStyle::Danger),
      clock_(&ctx.services.settings) {}

void MainMenuScene::refresh() {
    controller_.refresh();
    continue_.setEnabled(controller_.canContinue());
    continue_.setDisabledReason(controller_.notice());
}

void MainMenuScene::onEnter() { refresh(); }

void MainMenuScene::onResume() { refresh(); }

void MainMenuScene::handleInput(const app::InputSnapshot& input) {
    if (clicked(newRun_, input)) {
        controller_.newRun();
    } else if (clicked(continue_, input)) {
        controller_.continueRun();
        continue_.setEnabled(controller_.canContinue());
        continue_.setDisabledReason(controller_.notice());
    } else if (clicked(settings_, input)) {
        controller_.openSettings();
    } else if (clicked(quit_, input)) {
        controller_.quitGame();
    }
}

void MainMenuScene::update(float dtSeconds) {
    clock_.tick(dtSeconds);
    Button* const buttons[] = {&newRun_, &continue_, &settings_, &quit_};
    for (int i = 0; i < 4; ++i) {
        buttons[i]->setReveal(clock_.progress(0.30f + 0.09f * static_cast<float>(i), 0.40f));
        buttons[i]->update(clock_.step());
    }
}

void MainMenuScene::draw() const {
    const float time = clock_.time();
    decor::backdrop(decor::Mood::Menu, time);

    // Key art: the knight on the left faces the beast on the right (both slide in and breathe slightly). The two
    // halves of the painted duel when the art exists, the icon pair otherwise.
    const float artIn = decor::easeOutCubic(clock_.progress(0.1f, 0.9f));
    const float breath = 4.0f * std::sin(time * 1.3f);
    const Texture2D* knight = res().art(art::kDuelLeft);
    const Texture2D* beast = res().art(art::kDuelRight);
    if (knight != nullptr && beast != nullptr) {
        decor::glow(Vector2{250.0f, 470.0f}, 280.0f, decor::alpha(Color{255, 150, 80, 255}, 0.12f * artIn));
        draw::picture(*knight, Vector2{210.0f - (1.0f - artIn) * 60.0f, 420.0f + breath}, 600.0f, Fade(WHITE, artIn));
        decor::glow(Vector2{1030.0f, 470.0f}, 280.0f, decor::alpha(Color{140, 90, 230, 255}, 0.12f * artIn));
        draw::picture(*beast, Vector2{1070.0f + (1.0f - artIn) * 60.0f, 420.0f - breath}, 600.0f, Fade(WHITE, artIn));
    } else {
        decor::glow(Vector2{226.0f, 470.0f}, 250.0f, decor::alpha(Color{255, 180, 80, 255}, 0.14f * artIn));
        draw::iconShaded(res(), icons::kHero, Vector2{226.0f - (1.0f - artIn) * 60.0f, 462.0f + breath}, 330.0f,
                         Color{255, 226, 160, 255}, Color{150, 90, 40, 255}, 0.0f, 0.62f * artIn);
        decor::glow(Vector2{1054.0f, 470.0f}, 250.0f, decor::alpha(Color{220, 50, 70, 255}, 0.15f * artIn));
        draw::iconShaded(res(), icons::enemy(res(), "dark_lord"), Vector2{1054.0f + (1.0f - artIn) * 60.0f, 462.0f - breath},
                         330.0f, Color{240, 110, 120, 255}, Color{90, 20, 40, 255}, 0.0f, 0.55f * artIn);
    }

    const float titleIn = decor::easeOutCubic(clock_.progress(0.05f, 0.6f));
    const Vector2 titleAt{kCenterX, 168.0f - (1.0f - titleIn) * 24.0f};
    drawSigil(Vector2{kCenterX, 172.0f}, time, titleIn);
    decor::titleText(res(), FontRole::Title, app::text::kGameTitle, titleAt, decor::alpha(Color{255, 214, 120, 255}, titleIn),
                     Color{255, 140, 40, 255});
    decor::divider(Vector2{kCenterX, 214.0f}, 230.0f, decor::alpha(theme::gold, 0.8f * titleIn));
    decor::shadowText(res(), FontRole::Body, "Leo 10 tầng ngục tối bằng bộ bài của bạn", Vector2{kCenterX, 244.0f},
                      decor::alpha(Color{214, 206, 190, 255}, titleIn));

    newRun_.draw(res());
    settings_.draw(res());
    quit_.draw(res());
    continue_.draw(res());  // last: its "why disabled" tooltip must sit above the other buttons

    if (!controller_.notice().empty()) {
        const float in = clock_.progress(0.75f, 0.4f);
        const Vector2 size = draw::measure(res(), FontRole::Small, controller_.notice());
        const app::Rect tag{kCenterX - size.x / 2.0f - 40.0f, 622.0f, size.x + 64.0f, 38.0f};
        decor::plaque(tag, decor::alpha(Color{24, 14, 18, 230}, in), decor::alpha(theme::bad, 0.7f * in));
        decor::icon(res(), decor::Icon::Warning, Vector2{tag.x + 24.0f, tag.y + 19.0f}, 9.0f, decor::alpha(theme::bad, in));
        draw::text(res(), FontRole::Small, controller_.notice(), Vector2{tag.x + 44.0f, tag.y + 19.0f - size.y / 2.0f},
                   decor::alpha(Color{255, 170, 160, 255}, in));
    }
    draw::text(res(), FontRole::Small, "Phiên bản 1.0  •  MI4090 — Lập trình Hướng đối tượng", Vector2{20.0f, 690.0f},
               Color{150, 150, 165, 170});
    const std::string keys = "F11: toàn màn hình  •  F12: chụp màn hình";
    draw::text(res(), FontRole::Small, keys,
               Vector2{app::kScreenWidth - 20.0f - draw::measure(res(), FontRole::Small, keys).x, 690.0f},
               Color{150, 150, 165, 170});
    decor::sceneFade(clock_.progress(0.0f, 0.45f));
}

}  // namespace game::ui
