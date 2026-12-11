#pragma once

#include <cstdint>
#include <functional>

#include "game/infra/GameServices.h"
#include "game/infra/save/ISaveRepository.h"
#include "game/infra/save/SettingsStore.h"

namespace game::app {

// Application context handed to scenes and controllers (no singletons). Non-owning; GameApp owns everything.
struct AppServices {
    const infra::GameServices& game;          // content, factories, reward/shop/treasure/score services
    const infra::ISaveRepository& saves;      // run persistence port (SaveManager = save.json)
    const infra::SettingsStore& settingsStore;  // settings.json
    infra::GameSettings& settings;            // live settings (volume, animation speed)
    std::function<std::uint32_t()> newSeed;   // seed of a new run (e.g. std::random_device)
};

}  // namespace game::app
