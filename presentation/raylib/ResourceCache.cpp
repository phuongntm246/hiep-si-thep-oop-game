#include "ResourceCache.h"

#include <array>
#include <stdexcept>
#include <utility>

namespace game::ui {

namespace {

struct FontSpec {
    FontRole role;
    const char* file;
    int pixels;
};

struct SfxSpec {
    Sfx effect;
    const char* file;
};

constexpr std::array<FontSpec, 4> kFonts{{
    {FontRole::Small, "BeVietnamPro-Regular.ttf", 17},
    {FontRole::Body, "BeVietnamPro-Regular.ttf", 21},
    {FontRole::Heading, "BeVietnamPro-Bold.ttf", 28},
    {FontRole::Title, "BeVietnamPro-Bold.ttf", 52},
}};

constexpr std::array<SfxSpec, 8> kSounds{{
    {Sfx::Click, "click.wav"},
    {Sfx::Card, "card.wav"},
    {Sfx::Hit, "hit.wav"},
    {Sfx::Block, "block.wav"},
    {Sfx::Buy, "buy.wav"},
    {Sfx::Error, "error.wav"},
    {Sfx::Victory, "victory.wav"},
    {Sfx::Defeat, "defeat.wav"},
}};

}  // namespace

ResourceCache::ResourceCache(const std::filesystem::path& assetsDir, bool audioReady) {
    const std::vector<int> codepoints = vietnameseCodepoints();
    for (const FontSpec& spec : kFonts) {
        fonts_.emplace(spec.role, FontResource(assetsDir / "fonts" / spec.file, spec.pixels, codepoints));
    }
    if (!audioReady) {
        return;
    }
    for (const SfxSpec& spec : kSounds) {
        const std::filesystem::path file = assetsDir / "sfx" / spec.file;
        if (std::filesystem::exists(file)) {
            sounds_.emplace(spec.effect, SoundResource(file));
        }
    }
}

const Font& ResourceCache::font(FontRole role) const { return fonts_.at(role).get(); }

float ResourceCache::fontSize(FontRole role) const { return fonts_.at(role).size(); }

void ResourceCache::play(Sfx effect) const {
    const auto it = sounds_.find(effect);
    if (it != sounds_.end()) {
        it->second.play();
    }
}

void ResourceCache::setMasterVolume(float volume01) const {
    if (IsAudioDeviceReady()) {
        SetMasterVolume(volume01);
    }
}

}  // namespace game::ui
