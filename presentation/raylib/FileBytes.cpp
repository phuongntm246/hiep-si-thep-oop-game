#include "FileBytes.h"

#include <fstream>
#include <iterator>
#include <stdexcept>

namespace game::ui {

std::vector<unsigned char> readFileBytes(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Không mở được tệp: " + file.u8string());
    }
    return std::vector<unsigned char>(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void writeFileBytes(const std::filesystem::path& file, const unsigned char* data, std::size_t size) {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(data), static_cast<std::streamsize>(size));
    if (!out) {
        throw std::runtime_error("Không ghi được tệp: " + file.u8string());
    }
}

}  // namespace game::ui
