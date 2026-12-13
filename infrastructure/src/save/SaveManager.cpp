#include "game/infra/save/SaveManager.h"

#include <set>
#include <stdexcept>
#include <system_error>
#include <utility>

#include "io/FileIO.h"
#include "json/JsonValue.h"

namespace game::infra {

using json::Json;
using json::JsonValue;

SaveManager::SaveManager(std::filesystem::path file, const core::IContentCatalog& catalog)
    : file_(std::move(file)), catalog_(&catalog) {}

namespace {

core::RunSnapshot parseSnapshot(const JsonValue& root, const core::IContentCatalog& catalog) {
    const JsonValue version = root.at("version");
    if (version.integer() != SaveManager::kFormatVersion) version.fail("phiên bản tệp lưu không được hỗ trợ");

    const JsonValue stageNode = root.at("currentStage");
    const int stage = stageNode.integer();
    if (stage < 1 || stage > catalog.stageCount()) stageNode.fail("currentStage nằm ngoài 1.." + std::to_string(catalog.stageCount()));

    std::vector<core::DeckEntry> deck;
    for (const JsonValue& entry : root.at("masterDeck").items()) {
        const JsonValue id = entry.at("id");
        if (!catalog.hasCard(id.text())) id.fail("không có thẻ bài với id \"" + id.text() + "\"");
        deck.emplace_back(id.text(), entry.at("upgraded").boolean());
    }
    std::vector<std::string> relics;
    std::set<std::string> seenRelics;
    for (const JsonValue& id : root.at("relics").items()) {
        if (!catalog.hasRelic(id.text())) id.fail("không có di vật với id \"" + id.text() + "\"");
        if (!seenRelics.insert(id.text()).second) id.fail("trùng di vật \"" + id.text() + "\"");
        relics.push_back(id.text());
    }
    std::vector<std::string> potions;
    const JsonValue potionList = root.at("potions");
    for (const JsonValue& id : potionList.items()) {
        if (id.isNull()) {  // an empty slot between potions
            potions.emplace_back();
            continue;
        }
        if (!catalog.hasPotion(id.text())) id.fail("không có bình thuốc với id \"" + id.text() + "\"");
        potions.push_back(id.text());
    }
    if (potions.size() > static_cast<std::size_t>(catalog.config().player().potionSlots()))
        potionList.fail("số bình thuốc nhiều hơn số ô");

    const JsonValue player = root.at("player");
    const JsonValue stats = root.at("stats");
    try {
        core::RunStats runStats(stats.at("enemiesKilled").integer(), stats.at("elitesKilled").integer(),
                                stats.at("bossDefeated").boolean());
        return core::RunSnapshot(root.at("seed").uint32(), stage, player.at("currentHp").integer(),
                                 player.at("maxHp").integer(), player.at("gold").integer(), std::move(deck),
                                 std::move(relics), std::move(potions), runStats);
    } catch (const std::invalid_argument& e) {  // RunStats / RunSnapshot invariants
        root.fail(std::string("giá trị không hợp lệ: ") + e.what());
    }
}

Json toJson(const core::RunSnapshot& snapshot) {
    Json deck = Json::array();
    for (const core::DeckEntry& entry : snapshot.deck()) deck.push_back({{"id", entry.cardId()}, {"upgraded", entry.upgraded()}});
    Json potions = Json::array();  // by slot; null = empty slot
    for (const std::string& id : snapshot.potionIds()) potions.push_back(id.empty() ? Json(nullptr) : Json(id));
    return Json{{"version", SaveManager::kFormatVersion},
                {"seed", snapshot.seed()},
                {"currentStage", snapshot.currentStage()},
                {"player", {{"currentHp", snapshot.currentHp()}, {"maxHp", snapshot.maxHp()}, {"gold", snapshot.gold()}}},
                {"masterDeck", std::move(deck)},
                {"relics", snapshot.relicIds()},
                {"potions", std::move(potions)},
                {"stats",
                 {{"enemiesKilled", snapshot.stats().enemiesKilled()},
                  {"elitesKilled", snapshot.stats().elitesKilled()},
                  {"bossDefeated", snapshot.stats().bossDefeated()}}}};
}

}  // namespace

std::optional<core::RunSnapshot> SaveManager::read(std::string& reason) const {
    const std::optional<std::string> text = io::readTextFile(file_);
    if (!text) {
        reason = "no save file at " + file_.string();
        return std::nullopt;
    }
    try {
        const json::JsonDocument doc = json::JsonDocument::parse(*text, file_.filename().string());
        return parseSnapshot(doc.root(), *catalog_);
    } catch (const DataLoadError& e) {  // invalid JSON or a broken rule; the file is left untouched
        reason = e.what();
        return std::nullopt;
    }
}

std::optional<core::RunSnapshot> SaveManager::readSnapshot() const {
    std::string ignored;
    return read(ignored);
}

SaveProbe SaveManager::probe() const {
    std::error_code ec;
    if (!std::filesystem::exists(file_, ec)) return {SaveStatus::Missing, "no save file at " + file_.string()};
    std::string reason;
    if (!read(reason)) return {SaveStatus::Corrupt, std::move(reason)};
    return {SaveStatus::Valid, std::string()};
}

void SaveManager::save(const core::RunSession& session) const {
    const std::string content = toJson(session.toSnapshot()).dump(2);
    if (file_.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(file_.parent_path(), ec);
    }
    io::writeFileAtomically(file_, content);
}

std::optional<RunBundle> SaveManager::load(const RunFactory& runs) const {
    std::optional<core::RunSnapshot> snapshot = readSnapshot();
    if (!snapshot) return std::nullopt;
    return runs.restore(*snapshot);
}

void SaveManager::erase() const {
    std::error_code ec;
    std::filesystem::remove(file_, ec);
    if (ec) throw SaveError("cannot delete " + file_.string() + ": " + ec.message());
}

}  // namespace game::infra
