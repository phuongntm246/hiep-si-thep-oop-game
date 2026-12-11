#include "game/app/UiText.h"

#include <cmath>

namespace game::app::text {

std::string of(core::CommandResult result) {
    switch (result) {
        case core::CommandResult::Ok: return {};
        case core::CommandResult::NotPlayerTurn: return "Chưa tới lượt của bạn";
        case core::CommandResult::BattleOver: return "Trận đấu đã kết thúc";
        case core::CommandResult::InvalidCard: return "Thẻ bài không hợp lệ";
        case core::CommandResult::NotEnoughEnergy: return "Không đủ năng lượng";
        case core::CommandResult::InvalidTarget: return "Mục tiêu không hợp lệ";
        case core::CommandResult::NoPotion: return "Ô này không có bình thuốc";
    }
    return {};
}

std::string of(core::ShopResult result) {
    switch (result) {
        case core::ShopResult::Ok: return {};
        case core::ShopResult::InvalidIndex: return "Món hàng không hợp lệ";
        case core::ShopResult::SoldOut: return "Đã bán hết";
        case core::ShopResult::NotEnoughGold: return "Không đủ Vàng";
        case core::ShopResult::PotionSlotsFull: return "Túi bình thuốc đã đầy";
        case core::ShopResult::RemovalUnavailable: return "Cửa hàng không nhận xóa bài";
        case core::ShopResult::RemovalUsed: return "Đã xóa bài ở cửa hàng này";
        case core::ShopResult::DeckTooSmall: return "Bộ bài quá ít để xóa thêm";
    }
    return {};
}

std::string of(core::RestResult result) {
    switch (result) {
        case core::RestResult::Ok: return {};
        case core::RestResult::AlreadyActed: return "Bạn đã nghỉ ngơi hoặc rèn bài rồi";
        case core::RestResult::NothingToUpgrade: return "Không còn thẻ nào để nâng cấp";
        case core::RestResult::InvalidIndex: return "Thẻ bài không hợp lệ";
    }
    return {};
}

std::string of(core::EnterResult result) {
    switch (result) {
        case core::EnterResult::Ok: return {};
        case core::EnterResult::Locked: return "Chặng này chưa mở khóa";
        case core::EnterResult::AlreadyCompleted: return "Chặng này đã hoàn thành";
        case core::EnterResult::RunOver: return "Hành trình đã kết thúc";
    }
    return {};
}

std::string of(core::NodeType type) {
    switch (type) {
        case core::NodeType::NormalCombat: return "Chiến đấu";
        case core::NodeType::EventTreasure: return "Kho báu";
        case core::NodeType::RestSite: return "Lửa trại";
        case core::NodeType::Shop: return "Cửa hàng";
        case core::NodeType::EliteCombat: return "Tinh anh";
        case core::NodeType::Boss: return "Trùm";
    }
    return {};
}

std::string of(core::StatusType type) {
    switch (type) {
        case core::StatusType::Strength: return "Sức mạnh";
        case core::StatusType::Weak: return "Yếu";
        case core::StatusType::Vulnerable: return "Dễ tổn thương";
    }
    return {};
}

std::string of(core::IntentType type) {
    switch (type) {
        case core::IntentType::Attack: return "Tấn công";
        case core::IntentType::Defend: return "Phòng thủ";
        case core::IntentType::Buff: return "Cường hóa";
        case core::IntentType::Debuff: return "Suy yếu";
        case core::IntentType::AttackBuff: return "Tấn công + Cường hóa";
        case core::IntentType::AttackDebuff: return "Tấn công + Suy yếu";
        case core::IntentType::AttackDefend: return "Tấn công + Phòng thủ";
        case core::IntentType::Unknown: return "Không rõ";
    }
    return {};
}

std::string of(core::CardType type) {
    switch (type) {
        case core::CardType::Attack: return "Tấn công";
        case core::CardType::Skill: return "Kỹ năng";
        case core::CardType::Power: return "Năng lực";
    }
    return {};
}

}  // namespace game::app::text

namespace game::app::text {

namespace {
std::string percent(double fraction) { return std::to_string(static_cast<long>(std::lround(fraction * 100.0))) + "%"; }
}  // namespace

std::string weakTip(double multiplier) {
    return "Yếu (Weak): gây ít hơn " + percent(1.0 - multiplier) + " sát thương";
}

std::string vulnerableTip(double multiplier) {
    return "Dễ tổn thương (Vulnerable): nhận thêm " + percent(multiplier - 1.0) + " sát thương";
}

std::string strengthTip(int stacks) {
    return "Sức mạnh (Strength): " + std::string(stacks < 0 ? "" : "+") + std::to_string(stacks) +
           " sát thương mỗi đòn tấn công";
}

std::string healed(int amount) { return "Đã hồi " + std::to_string(amount) + " HP"; }

std::string upgraded(const std::string& title) { return "Đã nâng cấp: " + title; }

}  // namespace game::app::text
