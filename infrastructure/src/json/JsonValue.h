#pragma once

// Internal (not installed): the only header that includes nlohmann/json.hpp. Wraps a JSON value with the
// file name and JSON pointer it came from, so every rule violation becomes a precise DataLoadError.

#include <cstdint>
#include <filesystem>
#include <initializer_list>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "game/infra/data/DataLoadError.h"
#include "nlohmann/json.hpp"

namespace game::infra::json {

using Json = nlohmann::json;

class JsonValue final {
public:
    JsonValue(const Json& value, const std::string& file, std::string pointer)
        : value_(&value), file_(&file), pointer_(std::move(pointer)) {}

    [[noreturn]] void fail(const std::string& message) const;

    const std::string& pointer() const noexcept { return pointer_; }
    const std::string& file() const noexcept { return *file_; }

    // objects
    JsonValue at(const std::string& key) const;                // required member
    std::optional<JsonValue> find(const std::string& key) const;  // optional member
    std::vector<std::pair<std::string, JsonValue>> members() const;
    // arrays
    std::vector<JsonValue> items() const;
    // scalars
    bool isNull() const noexcept { return value_->is_null(); }
    std::string text() const;
    int integer() const;
    std::uint32_t uint32() const;
    double number() const;
    bool boolean() const;

    // convenience for optional members
    int integerOr(const std::string& key, int fallback) const;
    bool booleanOr(const std::string& key, bool fallback) const;

    template <class E>
    E enumeration(std::initializer_list<std::pair<const char*, E>> names) const {
        const std::string name = text();
        for (const auto& entry : names)
            if (name == entry.first) return entry.second;
        fail("giá trị không hợp lệ \"" + name + "\"");
    }

private:
    const Json* value_;
    const std::string* file_;
    std::string pointer_;
};

// A parsed file; owns the JSON tree that JsonValue views point into.
class JsonDocument final {
public:
    // Reads and parses; throws DataLoadError (pointer "") if the file is missing/unreadable or not JSON.
    static JsonDocument load(const std::filesystem::path& path);
    static JsonDocument parse(const std::string& text, std::string fileLabel);

    JsonValue root() const { return JsonValue(json_, file_, ""); }

private:
    JsonDocument(Json json, std::string file) : json_(std::move(json)), file_(std::move(file)) {}

    Json json_;
    std::string file_;
};

}  // namespace game::infra::json
