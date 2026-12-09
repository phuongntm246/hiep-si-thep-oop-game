#include <stdexcept>
#include <utility>

#include "game/infra/data/DataLoadError.h"
#include "game/infra/data/EnemyDefinition.h"

namespace game::infra {

namespace {

std::string describe(const std::string& file, const std::string& pointer, const std::string& message) {
    return pointer.empty() ? file + ": " + message : file + " " + pointer + ": " + message;
}

void requireText(const std::string& text, const char* what) {
    if (text.empty()) throw std::invalid_argument(std::string(what) + " must not be empty");
}

}  // namespace

DataLoadError::DataLoadError(std::string file, std::string pointer, const std::string& message)
    : std::runtime_error(describe(file, pointer, message)), file_(std::move(file)), pointer_(std::move(pointer)) {}

MoveDefinition::MoveDefinition(std::string id, std::string name, core::IntentType intent,
                               std::vector<core::EffectSpec> effects)
    : id_(std::move(id)), name_(std::move(name)), intent_(intent), effects_(std::move(effects)) {
    requireText(id_, "Move id");
    requireText(name_, "Move name");
    if (effects_.empty()) throw std::invalid_argument("Move effects must not be empty");
}

WeightedMove::WeightedMove(std::string moveId, int weight) : moveId_(std::move(moveId)), weight_(weight) {
    requireText(moveId_, "Weighted move id");
    if (weight_ < 1) throw std::invalid_argument("Move weight must be >= 1");
}

AiSpec::AiSpec(std::string type, std::vector<std::string> opening, std::vector<std::string> loop,
               std::vector<WeightedMove> weightedMoves, std::optional<int> maxConsecutive,
               std::optional<int> thresholdHp, std::vector<core::EffectSpec> onEnter, std::vector<AiSpec> phases)
    : type_(std::move(type)),
      opening_(std::move(opening)),
      loop_(std::move(loop)),
      weightedMoves_(std::move(weightedMoves)),
      maxConsecutive_(maxConsecutive),
      thresholdHp_(thresholdHp),
      onEnter_(std::move(onEnter)),
      phases_(std::move(phases)) {
    requireText(type_, "AI type");
}

std::vector<std::string> AiSpec::referencedMoves() const {
    std::vector<std::string> ids(opening_);
    ids.insert(ids.end(), loop_.begin(), loop_.end());
    for (const WeightedMove& move : weightedMoves_) ids.push_back(move.moveId());
    for (const AiSpec& phase : phases_) {
        const std::vector<std::string> nested = phase.referencedMoves();
        ids.insert(ids.end(), nested.begin(), nested.end());
    }
    return ids;
}

EnemyDefinition::EnemyDefinition(std::string id, std::string name, EnemyTier tier, int maxHp,
                                 std::vector<MoveDefinition> moves, AiSpec ai)
    : id_(std::move(id)), name_(std::move(name)), tier_(tier), maxHp_(maxHp), moves_(std::move(moves)), ai_(std::move(ai)) {
    requireText(id_, "Enemy id");
    requireText(name_, "Enemy name");
    if (maxHp_ < 1) throw std::invalid_argument("Enemy maxHp must be >= 1");
    if (moves_.empty()) throw std::invalid_argument("Enemy moves must not be empty");
    for (const std::string& moveId : ai_.referencedMoves()) move(moveId);  // throws for a dangling reference
}

const MoveDefinition& EnemyDefinition::move(const std::string& moveId) const {
    for (const MoveDefinition& candidate : moves_)
        if (candidate.id() == moveId) return candidate;
    throw std::out_of_range("enemy '" + id_ + "' has no move '" + moveId + "'");
}

}  // namespace game::infra
