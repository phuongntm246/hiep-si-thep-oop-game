#pragma once

#include <raylib.h>

#include <filesystem>
#include <vector>

namespace game::ui {

// RAII, move-only owner of one baked raylib Font (Encapsulation: the handle never leaves as non-const).
// Loads through readFileBytes + LoadFontFromMemory so non-ASCII paths work.
class FontResource final {
public:
    // Throws std::runtime_error if the file is unreadable or raylib cannot bake the font.
    FontResource(const std::filesystem::path& ttf, int pixelSize, const std::vector<int>& codepoints);
    ~FontResource();
    FontResource(FontResource&& other) noexcept;
    FontResource& operator=(FontResource&& other) noexcept;
    FontResource(const FontResource&) = delete;
    FontResource& operator=(const FontResource&) = delete;

    const Font& get() const noexcept { return font_; }
    float size() const noexcept { return static_cast<float>(font_.baseSize); }

private:
    void release() noexcept;

    Font font_{};
    bool owns_ = false;
};

// The glyph set the game needs: ASCII, Latin-1/Extended-A, Ơ/Ư, Vietnamese tone marks (U+1EA0-1EF9),
// punctuation (dashes, quotes, ellipsis). Every UI string and data string is NFC.
std::vector<int> vietnameseCodepoints();

}  // namespace game::ui
