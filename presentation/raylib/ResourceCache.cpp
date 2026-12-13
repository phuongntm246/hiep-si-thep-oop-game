#include "ResourceCache.h"

#include <array>
#include <initializer_list>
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

// Every *.png of `dir` keyed by file stem. A missing folder or an unreadable file is only a missing
// decoration: callers fall back to an icon or a drawn glyph.
void loadTextures(const std::filesystem::path& dir, std::map<std::string, TextureResource>& into,
                  TextureResource::Fill fill = TextureResource::Fill::Picture) {
    std::error_code ec;
    for (std::filesystem::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        if (it->path().extension() != ".png") {
            continue;
        }
        try {
            into.emplace(it->path().stem().string(), TextureResource(it->path(), fill));
        } catch (const std::exception&) {
        }
    }
}

}  // namespace

ResourceCache::ResourceCache(const std::filesystem::path& assetsDir, bool audioReady)
    : backdropDir_(assetsDir / "art" / "backdrops") {
    const std::vector<int> codepoints = vietnameseCodepoints();
    for (const FontSpec& spec : kFonts) {
        fonts_.emplace(spec.role, FontResource(assetsDir / "fonts" / spec.file, spec.pixels, codepoints));
    }
    loadTextures(assetsDir / "icons", icons_);
    loadTextures(assetsDir / "art", art_);
    loadTextures(assetsDir / "art" / "figures", art_);
    loadTextures(assetsDir / "art" / "figures", silhouettes_, TextureResource::Fill::Silhouette);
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

const Texture2D* ResourceCache::art(const std::string& name) const {
    const auto it = art_.find(name);
    return it == art_.end() ? nullptr : &it->second.get();
}

const Texture2D* ResourceCache::silhouette(const std::string& name) const {
    const auto it = silhouettes_.find(name);
    return it == silhouettes_.end() ? nullptr : &it->second.get();
}

std::optional<TextureResource> ResourceCache::loadBackdrop(const std::string& name) const {
    for (const char* extension : {".jpg", ".png"}) {
        const std::filesystem::path file = backdropDir_ / (name + extension);
        std::error_code ec;
        if (!std::filesystem::is_regular_file(file, ec)) {
            continue;
        }
        try {
            return TextureResource(file, TextureResource::Fill::Picture, TextureResource::Sampling::OneToOne);
        } catch (const std::exception&) {
            return std::nullopt;
        }
    }
    return std::nullopt;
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
