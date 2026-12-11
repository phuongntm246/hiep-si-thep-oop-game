#pragma once

#include "scenes/UiScene.h"
#include "widgets/CardGrid.h"

#include <game/app/RestSiteController.h>

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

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
    void refreshGrid();
    void refreshPreview();  // upgraded version of the hovered smith card, built by the controller
    void drawPreview() const;

    app::RestSiteController controller_;
    Button rest_;
    Button smith_;
    Button cancel_;
    Button continue_;
    CardGrid grid_;
    std::vector<std::size_t> gridDeckIndices_;  // grid position -> master-deck index
    std::optional<std::size_t> previewFor_;  // grid position the preview was built for
    std::unique_ptr<core::Card> preview_;
    float time_ = 0.0f;
};

}  // namespace game::ui
