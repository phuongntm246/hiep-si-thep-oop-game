#pragma once

#include "scenes/UiScene.h"
#include "widgets/CardGrid.h"
#include "widgets/ChoiceCard.h"
#include "widgets/Decor.h"

#include <game/app/RestSiteController.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace game::core {
class IContentCatalog;
}

namespace game::ui {

// UC07 view: "Nghỉ ngơi" (heal) or "Rèn bài" (pick a card to upgrade), then "Tiếp tục".
class RestSiteScene final : public UiScene {
public:
    RestSiteScene(app::SceneNavigator& nav, const SceneContext& ctx);

    void onEnter() override;
    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;

private:
    void refreshChoices();  // heal amount / smith availability straight from the controller
    void refreshGrid();
    void refreshPreview();  // upgraded version of the hovered smith card, built by the controller
    void drawSmithing() const;

    app::RestSiteController controller_;
    const core::IContentCatalog& catalog_;  // status-bar tooltips
    ChoiceCard rest_;
    ChoiceCard smith_;
    Button cancel_;
    Button continue_;
    CardGrid grid_;
    std::vector<std::size_t> gridDeckIndices_;  // grid position -> master-deck index
    std::optional<std::size_t> previewFor_;  // grid position the preview was built for
    std::unique_ptr<core::Card> preview_;
    app::Vec2 mouse_{};
    float doneAt_ = -1.0f;  // clock time when the action finished (drives the outcome reveal)
    decor::AnimClock clock_;
};

}  // namespace game::ui
