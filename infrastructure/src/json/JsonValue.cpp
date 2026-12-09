#include "json/JsonValue.h"

#include <limits>

#include "io/FileIO.h"

namespace game::infra::json {

namespace {

// RFC 6901 escaping of one reference token.
std::string escapeToken(const std::string& token) {
    std::string escaped;
    for (const char c : token) {
        if (c == '~')
            escaped += "~0";
        else if (c == '/')
            escaped += "~1";
        else
            escaped += c;
    }
    return escaped;
}

}  // namespace

void JsonValue::fail(const std::string& message) const { throw DataLoadError(*file_, pointer_, message); }

JsonValue JsonValue::at(const std::string& key) const {
    std::optional<JsonValue> member = find(key);
    if (!member) fail("missing required field \"" + key + "\"");
    return *member;
}

std::optional<JsonValue> JsonValue::find(const std::string& key) const {
    if (!value_->is_object()) fail("expected an object");
    const auto it = value_->find(key);
    if (it == value_->end()) return std::nullopt;
    return JsonValue(*it, *file_, pointer_ + "/" + escapeToken(key));
}

std::vector<std::pair<std::string, JsonValue>> JsonValue::members() const {
    if (!value_->is_object()) fail("expected an object");
    std::vector<std::pair<std::string, JsonValue>> result;
    for (auto it = value_->begin(); it != value_->end(); ++it)
        result.emplace_back(it.key(), JsonValue(it.value(), *file_, pointer_ + "/" + escapeToken(it.key())));
    return result;
}

std::vector<JsonValue> JsonValue::items() const {
    if (!value_->is_array()) fail("expected an array");
    std::vector<JsonValue> result;
    result.reserve(value_->size());
    for (std::size_t i = 0; i < value_->size(); ++i)
        result.emplace_back((*value_)[i], *file_, pointer_ + "/" + std::to_string(i));
    return result;
}

std::string JsonValue::text() const {
    if (!value_->is_string()) fail("expected a string");
    return value_->get<std::string>();
}

int JsonValue::integer() const {
    if (!value_->is_number_integer()) fail("expected an integer");
    const auto wide = value_->get<std::int64_t>();
    if (value_->is_number_unsigned() && value_->get<std::uint64_t>() > static_cast<std::uint64_t>(std::numeric_limits<int>::max()))
        fail("integer out of range");
    if (wide < std::numeric_limits<int>::min() || wide > std::numeric_limits<int>::max()) fail("integer out of range");
    return static_cast<int>(wide);
}

std::uint32_t JsonValue::uint32() const {
    if (!value_->is_number_integer()) fail("expected an integer");
    if (!value_->is_number_unsigned() && value_->get<std::int64_t>() < 0) fail("expected a non-negative integer");
    const auto wide = value_->get<std::uint64_t>();
    if (wide > std::numeric_limits<std::uint32_t>::max()) fail("integer out of range");
    return static_cast<std::uint32_t>(wide);
}

double JsonValue::number() const {
    if (!value_->is_number()) fail("expected a number");
    return value_->get<double>();
}

bool JsonValue::boolean() const {
    if (!value_->is_boolean()) fail("expected true or false");
    return value_->get<bool>();
}

int JsonValue::integerOr(const std::string& key, int fallback) const {
    const std::optional<JsonValue> member = find(key);
    return member ? member->integer() : fallback;
}

bool JsonValue::booleanOr(const std::string& key, bool fallback) const {
    const std::optional<JsonValue> member = find(key);
    return member ? member->boolean() : fallback;
}

JsonDocument JsonDocument::load(const std::filesystem::path& path) {
    const std::string label = path.filename().string();
    const std::optional<std::string> text = io::readTextFile(path);
    if (!text) throw DataLoadError(label, "", "file not found or unreadable: " + path.string());
    return parse(*text, label);
}

JsonDocument JsonDocument::parse(const std::string& text, std::string fileLabel) {
    Json json;
    try {
        json = Json::parse(text);
    } catch (const Json::parse_error& e) {
        throw DataLoadError(fileLabel, "", std::string("invalid JSON: ") + e.what());
    }
    return JsonDocument(std::move(json), std::move(fileLabel));
}

}  // namespace game::infra::json
