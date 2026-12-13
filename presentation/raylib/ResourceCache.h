#pragma once

#include "FontResource.h"
#include "SoundResource.h"
#include "TextureResource.h"

#include <filesystem>
#include <map>
#include <string>

namespace game::ui {

enum class FontRole { Small, Body, Heading, Title, Tiny, Label };  // Tiny: card text; Label: bold small
enum class Sfx { Click, Card, Hit, Block, Buy, Error, Victory, Defeat };

// Owns every font, sound and icon of the game (composition) and plays effects. Lives between the window/audio
// device and the scenes in GameApp, so every handle is unloaded before CloseAudioDevice/CloseWindow.
class ResourceCache final {
public:
    // assetsDir = <exeDir>/assets. Fonts are required (throws std::runtime_error); sounds are loaded only
    // when the audio device works, and a missing .wav just stays silent. Icons (assets/icons/*.png) are
    // optional: a missing or broken file is skipped and draw::icon() falls back to a drawn glyph.
    ResourceCache(const std::filesystem::path& assetsDir, bool audioReady);
    ResourceCache(const ResourceCache&) = delete;
    ResourceCache& operator=(const ResourceCache&) = delete;

    const Font& font(FontRole role) const;
    float fontSize(FontRole role) const;  // the baked pixel size (text is drawn 1:1, never scaled)
    void play(Sfx effect) const;
    // Icon by file stem (e.g. "heart", "card_strike"); nullptr if there is no such icon.
    const Texture2D* icon(const std::string& name) const;

private:
    std::map<FontRole, FontResource> fonts_;
    std::map<Sfx, SoundResource> sounds_;
    std::map<std::string, TextureResource> icons_;
};

}  // namespace game::ui
