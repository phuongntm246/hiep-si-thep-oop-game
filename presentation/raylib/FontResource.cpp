#include "FontResource.h"

#include "FileBytes.h"

#include <initializer_list>
#include <stdexcept>
#include <utility>

namespace game::ui {

namespace {

void appendRange(std::vector<int>& out, int first, int last) {
    for (int cp = first; cp <= last; ++cp) {
        out.push_back(cp);
    }
}

}  // namespace

// Exactly the glyphs Vietnamese UI text needs (all present in Be Vietnam Pro, so raylib reports none missing):
// ASCII, Latin-1, the Vietnamese letters outside Latin-1, the Latin Extended Additional block and a few
// typographic marks (dashes, quotes, bullet, ellipsis, minus sign).
std::vector<int> vietnameseCodepoints() {
    std::vector<int> cps;
    appendRange(cps, 0x0020, 0x007E);
    appendRange(cps, 0x00A0, 0x00FF);
    for (const int cp : {0x0102, 0x0103, 0x0110, 0x0111, 0x0128, 0x0129, 0x0168, 0x0169, 0x01A0, 0x01A1, 0x01AF,
                         0x01B0}) {
        cps.push_back(cp);
    }
    appendRange(cps, 0x1EA0, 0x1EF9);
    for (const int cp : {0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2026, 0x2212}) {
        cps.push_back(cp);
    }
    return cps;
}

FontResource::FontResource(const std::filesystem::path& ttf, int pixelSize, const std::vector<int>& codepoints) {
    const std::vector<unsigned char> bytes = readFileBytes(ttf);
    font_ = LoadFontFromMemory(".ttf", bytes.data(), static_cast<int>(bytes.size()), pixelSize, codepoints.data(),
                               static_cast<int>(codepoints.size()));
    if (!IsFontValid(font_) || font_.texture.id == 0) {
        throw std::runtime_error("Không nạp được phông chữ: " + ttf.u8string());
    }
    owns_ = true;
    SetTextureFilter(font_.texture, TEXTURE_FILTER_BILINEAR);
}

FontResource::~FontResource() { release(); }

FontResource::FontResource(FontResource&& other) noexcept
    : font_(other.font_), owns_(std::exchange(other.owns_, false)) {}

FontResource& FontResource::operator=(FontResource&& other) noexcept {
    if (this != &other) {
        release();
        font_ = other.font_;
        owns_ = std::exchange(other.owns_, false);
    }
    return *this;
}

void FontResource::release() noexcept {
    if (owns_) {
        UnloadFont(font_);
        owns_ = false;
    }
}

}  // namespace game::ui
