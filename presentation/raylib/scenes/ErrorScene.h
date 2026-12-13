#pragma once

#include "ResourceCache.h"
#include "scenes/UiScene.h"
#include "widgets/Button.h"
#include "widgets/Decor.h"

#include <game/app/ISceneFactory.h>

#include <string>

namespace game::ui {

// Fatal start-up screen (F1.3.3): the data files could not be loaded, so no run can start. Shows which file
// and JSON value are wrong; the only action is "Thoát".
class ErrorScene final : public UiScene {
public:
    ErrorScene(app::SceneNavigator& nav, const ResourceCache& res, std::string details);

    void handleInput(const app::InputSnapshot& input) override;
    void update(float dtSeconds) override;
    void draw() const override;

private:
    std::string details_;
    Button quit_;
    decor::AnimClock clock_;  // no settings exist when the data failed to load: plain speed
};

// Scene factory used when the data failed to load: every request yields the error screen.
class ErrorSceneFactory final : public app::ISceneFactory {
public:
    ErrorSceneFactory(const ResourceCache& res, std::string details) : res_(res), details_(std::move(details)) {}
    std::unique_ptr<app::Scene> create(app::SceneId id, app::SceneNavigator& nav) override;

private:
    const ResourceCache& res_;
    std::string details_;
};

}  // namespace game::ui
