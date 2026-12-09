#pragma once

// Internal: parses and validates every data file into definitions (the only place that knows the content
// JSON schemas). Every rule violation is reported as DataLoadError(file, JSON pointer, reason).

#include <filesystem>
#include <memory>

#include "game/infra/data/ContentDatabase.h"
#include "game/infra/factories/AiRegistry.h"
#include "game/infra/factories/EffectRegistry.h"

namespace game::infra {

class JsonContentParser final {
public:
    JsonContentParser(std::filesystem::path dataDir, const EffectRegistry& effects, const AiRegistry& ais)
        : dataDir_(std::move(dataDir)), effects_(effects), ais_(ais) {}

    std::unique_ptr<ContentDatabase> load() const;

private:
    std::filesystem::path dataDir_;
    const EffectRegistry& effects_;
    const AiRegistry& ais_;
};

}  // namespace game::infra
