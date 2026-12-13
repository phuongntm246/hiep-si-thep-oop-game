#include "ResourceCache.h"

#include <array>
#include <stdexcept>
#include <system_error>
#include <vector>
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

constexpr std::array<FontSpec, 6> kFonts{{
    {FontRole::Small, "BeVietnamPro-Regular.ttf", 17},
    {FontRole::Body, "BeVietnamPro-Regular.ttf", 21},
    {FontRole::Heading, "BeVietnamPro-Bold.ttf", 28},
    {FontRole::Title, "BeVietnamPro-Bold.ttf", 52},
    {FontRole::Tiny, "BeVietnamPro-Regular.ttf", 14},
    {FontRole::Label, "BeVietnamPro-Bold.ttf", 17},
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
    std::error_code ec;
    for (std::filesystem::directory_iterator it(assetsDir / "icons", ec), end; !ec && it != end; it.increment(ec)) {
        if (it->path().extension() != ".png") {
            continue;
        }
        try {
            icons_.emplace(it->path().stem().string(), TextureResource(it->path()));
        } catch (const std::exception&) {
            // An unreadable icon is only a missing decoration.
        }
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

const Texture2D* ResourceCache::icon(const std::string& name) const {
    const auto it = icons_.find(name);
    return it == icons_.end() ? nullptr : &it->second.get();
}

const Font& ResourceCache::font(FontRole role) const { return fonts_.at(role).get(); }

float ResourceCache::fontSize(FontRole role) const { return fonts_.at(role).size(); }

void ResourceCache::play(Sfx effect) const {
    const auto it = sounds_.find(effect);
    if (it != sounds_.end()) {
        it->second.play();
    }
}

}  // namespace game::ui
