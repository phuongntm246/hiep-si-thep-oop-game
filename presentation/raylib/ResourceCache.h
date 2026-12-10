#pragma once

#include "FontResource.h"
#include "SoundResource.h"

#include <filesystem>
#include <map>

namespace game::ui {

enum class FontRole { Small, Body, Heading, Title };
enum class Sfx { Click, Card, Hit, Block, Buy, Error, Victory, Defeat };

// Owns every font and sound of the game (composition) and plays effects. Lives between the window/audio
// device and the scenes in GameApp, so every handle is unloaded before CloseAudioDevice/CloseWindow.
class ResourceCache final {
public:
    // assetsDir = <exeDir>/assets. Fonts are required (throws std::runtime_error); sounds are loaded only
    // when the audio device works, and a missing .wav just stays silent.
    ResourceCache(const std::filesystem::path& assetsDir, bool audioReady);
    ResourceCache(const ResourceCache&) = delete;
    ResourceCache& operator=(const ResourceCache&) = delete;

    const Font& font(FontRole role) const;
    float fontSize(FontRole role) const;  // the baked pixel size (text is drawn 1:1, never scaled)
    void play(Sfx effect) const;
    void setMasterVolume(float volume01) const;

private:
    std::map<FontRole, FontResource> fonts_;
    std::map<Sfx, SoundResource> sounds_;
};

}  // namespace game::ui
