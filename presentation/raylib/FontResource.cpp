#include "FontResource.h"

#include "FileBytes.h"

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

std::vector<int> vietnameseCodepoints() {
    std::vector<int> cps;
    appendRange(cps, 0x0020, 0x007E);
    appendRange(cps, 0x00A0, 0x017F);
    appendRange(cps, 0x01A0, 0x01B0);
    appendRange(cps, 0x0300, 0x0323);  // combining marks, in case a string slips through un-normalised
    appendRange(cps, 0x1EA0, 0x1EF9);
    appendRange(cps, 0x2010, 0x2026);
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
