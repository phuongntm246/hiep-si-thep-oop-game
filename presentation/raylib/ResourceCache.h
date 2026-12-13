#pragma once

#include "FontResource.h"
#include "SoundResource.h"
#include "TextureResource.h"

#include <filesystem>
#include <map>
#include <optional>
#include <string>

namespace game::ui {

enum class FontRole { Small, Body, Heading, Title, Tiny, Label };  // Tiny: card text; Label: bold small
enum class Sfx { Click, Card, Hit, Block, Buy, Error, Victory, Defeat };

// Owns every font, sound and icon of the game (composition) and plays effects. Lives between the window/audio
// device and the scenes in GameApp, so every handle is unloaded before CloseAudioDevice/CloseWindow.
class ResourceCache final {
public:
    // assetsDir = <exeDir>/assets. Fonts are required (throws std::runtime_error); sounds are loaded only
    // when the audio device works, and a missing .wav just stays silent. Icons (assets/icons/*.png) and
    // painted art (assets/art/*.png, assets/art/figures/*.png) are optional: a missing or broken file is
    // skipped and every caller falls back to the icon / drawn glyph it used before.
    ResourceCache(const std::filesystem::path& assetsDir, bool audioReady);
    ResourceCache(const ResourceCache&) = delete;
    ResourceCache& operator=(const ResourceCache&) = delete;

    const Font& font(FontRole role) const;
    float fontSize(FontRole role) const;  // the baked pixel size (text is drawn 1:1, never scaled)
    void play(Sfx effect) const;
    // Icon by file stem (e.g. "heart", "card_strike"); nullptr if there is no such icon.
    const Texture2D* icon(const std::string& name) const;
    // Painted illustration by file stem (e.g. "card_back", "enemy_cultist"); nullptr if there is none.
    const Texture2D* art(const std::string& name) const;
    // White silhouette of a battle figure (assets/art/figures only); nullptr if there is none.
    const Texture2D* silhouette(const std::string& name) const;
    // Battle backdrop layer by file stem (assets/art/backdrops/<stem>.jpg or .png), freshly loaded and owned by the
    // caller. The layers are screen-sized, so they are not cached here: a battle loads only its own mood's layers
    // and frees them when it ends. Empty if the file is missing or broken (the caller draws its procedural hall).
    std::optional<TextureResource> loadBackdrop(const std::string& name) const;

private:
    std::filesystem::path backdropDir_;
    std::map<FontRole, FontResource> fonts_;
    std::map<Sfx, SoundResource> sounds_;
    std::map<std::string, TextureResource> icons_;
    std::map<std::string, TextureResource> art_;
    std::map<std::string, TextureResource> silhouettes_;
};

}  // namespace game::ui
