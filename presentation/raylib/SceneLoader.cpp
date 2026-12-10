#include "SceneLoader.h"

#include "scenes/BattleScene.h"
#include "scenes/DeckViewScene.h"
#include "scenes/EventScene.h"
#include "scenes/MainMenuScene.h"
#include "scenes/MapScene.h"
#include "scenes/PauseScene.h"
#include "scenes/RestSiteScene.h"
#include "scenes/ResultScene.h"
#include "scenes/SettingsScene.h"
#include "scenes/ShopScene.h"

#include <stdexcept>

namespace game::ui {

std::unique_ptr<app::Scene> SceneLoader::create(app::SceneId id, app::SceneNavigator& nav) {
    switch (id) {
        case app::SceneId::MainMenu:
            return std::make_unique<MainMenuScene>(nav, context_);
        case app::SceneId::Map:
            return std::make_unique<MapScene>(nav, context_);
        case app::SceneId::Battle:
            return std::make_unique<BattleScene>(nav, context_);
        case app::SceneId::Result:
            return std::make_unique<ResultScene>(nav, context_);
        case app::SceneId::RestSite:
            return std::make_unique<RestSiteScene>(nav, context_);
        case app::SceneId::Shop:
            return std::make_unique<ShopScene>(nav, context_);
        case app::SceneId::Event:
            return std::make_unique<EventScene>(nav, context_);
        case app::SceneId::Pause:
            return std::make_unique<PauseScene>(nav, context_);
        case app::SceneId::DeckView:
            return std::make_unique<DeckViewScene>(nav, context_);
        case app::SceneId::Settings:
            return std::make_unique<SettingsScene>(nav, context_);
    }
    throw std::invalid_argument("SceneLoader: unknown SceneId");
}

}  // namespace game::ui
