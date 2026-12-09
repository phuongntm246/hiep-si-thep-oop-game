#pragma once

#include <stdexcept>
#include <string>

namespace game::infra {

// A data file is missing, is not valid JSON or breaks a rule. Names the file and the JSON pointer of the
// offending value so the fatal dialog / log can say exactly what to fix.
class DataLoadError final : public std::runtime_error {
public:
    DataLoadError(std::string file, std::string pointer, const std::string& message);

    const std::string& file() const noexcept { return file_; }
    const std::string& pointer() const noexcept { return pointer_; }  // "" = whole file

private:
    std::string file_;
    std::string pointer_;
};

}  // namespace game::infra
