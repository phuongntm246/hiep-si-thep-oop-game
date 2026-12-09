#include "game/infra/GameServices.h"

#include <stdexcept>
#include <utility>

namespace game::infra {

std::unique_ptr<GameServices> GameServices::load(const std::filesystem::path& dataDir) {
    EffectRegistry effects = EffectRegistry::withDefaults();
    AiRegistry ais = AiRegistry::withDefaults();
    std::unique_ptr<ContentDatabase> content = ContentDatabase::loadFrom(dataDir, effects, ais);
    return std::make_unique<GameServices>(std::move(effects), std::move(ais), std::move(content));
}

GameServices::GameServices(EffectRegistry effects, AiRegistry ais, std::unique_ptr<ContentDatabase> content)
    : effects_(std::move(effects)),
      ais_(std::move(ais)),
      content_(content ? std::move(content) : throw std::invalid_argument("GameServices: null content")),
      cards_(*content_, effects_),
      relics_(*content_, effects_),
      potions_(*content_, effects_),
      enemies_(*content_, effects_, ais_),
      stages_(*content_),
      runs_(*content_, cards_, relics_, potions_, stages_),
      rewards_(*content_, cards_, relics_),
      shops_(*content_, cards_, relics_, potions_),
      treasures_(*content_, relics_),
      score_(content_->config().score()) {}

}  // namespace game::infra
