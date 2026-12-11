#pragma once

#include <string>

#include "game/core/Types.h"
#include "game/core/run/NodeType.h"
#include "game/core/run/RestSiteVisit.h"
#include "game/core/run/RunSession.h"
#include "game/core/run/Shop.h"

// Shared Vietnamese UI strings (UTF-8, NFC): titles, button labels and messages used by the controllers and
// several scenes. Result enums map to messages exhaustively (-Werror=switch makes a new enum value a build error
// until it has a text). One-off captions of a single screen stay next to the code that draws them.
namespace game::app::text {

inline constexpr const char* kGameTitle = "Hiệp Sĩ Thép";
inline constexpr const char* kNewRun = "Chơi mới";
inline constexpr const char* kContinue = "Tiếp tục hành trình";
inline constexpr const char* kSettings = "Cài đặt";
inline constexpr const char* kQuit = "Thoát";
inline constexpr const char* kNoValidSave = "Không có dữ liệu lưu hợp lệ — hãy chọn Chơi mới";
inline constexpr const char* kMap = "Bản đồ";
inline constexpr const char* kDeck = "Bộ bài";
inline constexpr const char* kViewDeck = "Xem bộ bài";
inline constexpr const char* kPause = "Tạm dừng";
inline constexpr const char* kResume = "Tiếp tục";
inline constexpr const char* kBackToMenu = "Về Menu chính";
inline constexpr const char* kLoseProgressWarning = "Tiến trình từ lần tự động lưu gần nhất sẽ bị mất.";
inline constexpr const char* kEndTurn = "Kết thúc lượt";
inline constexpr const char* kEnergy = "Năng lượng";
inline constexpr const char* kHp = "Máu";
inline constexpr const char* kBlock = "Giáp";
inline constexpr const char* kDrawPile = "Chồng rút";
inline constexpr const char* kDiscardPile = "Chồng bỏ";
inline constexpr const char* kExhaustPile = "Chồng loại";
inline constexpr const char* kPotions = "Bình thuốc";
inline constexpr const char* kPlayerTurn = "Lượt của bạn";
inline constexpr const char* kEnemyTurn = "Lượt kẻ địch";
inline constexpr const char* kBossPhase = "Chúa Tể nổi giận!";
inline constexpr const char* kDeckReshuffled = "Xáo lại chồng bài bỏ";
inline constexpr const char* kBossPhase2 = "Pha 2: Cuồng nộ";
inline constexpr const char* kPotionUseHint = "Nhấp để dùng — không tốn Năng lượng";
inline constexpr const char* kPotionTargetHint = "Nhấp rồi chọn kẻ địch — không tốn Năng lượng";
inline constexpr const char* kVictory = "Chiến thắng!";
inline constexpr const char* kDefeat = "Thất bại";
inline constexpr const char* kRunWon = "Hoàn thành hành trình!";
inline constexpr const char* kReward = "Phần thưởng";
inline constexpr const char* kGold = "Vàng";
inline constexpr const char* kChooseCard = "Chọn 1 thẻ bài";
inline constexpr const char* kSkipCard = "Bỏ qua thẻ thưởng";
inline constexpr const char* kRelic = "Di vật";
inline constexpr const char* kNext = "Tiếp tục";
inline constexpr const char* kFloorsCleared = "Số tầng đã vượt";
inline constexpr const char* kEnemiesKilled = "Kẻ địch đã hạ";
inline constexpr const char* kElitesKilled = "Tinh anh đã hạ";
inline constexpr const char* kScore = "Điểm số";
inline constexpr const char* kRestSite = "Lửa trại";
inline constexpr const char* kRest = "Nghỉ ngơi";
inline constexpr const char* kSmith = "Rèn bài";
inline constexpr const char* kChooseUpgrade = "Chọn thẻ để nâng cấp";
inline constexpr const char* kCancel = "Hủy";
inline constexpr const char* kShop = "Cửa hàng";
inline constexpr const char* kRemoveCard = "Xóa bài";
inline constexpr const char* kLeaveShop = "Rời cửa hàng";
inline constexpr const char* kSold = "Đã bán";
inline constexpr const char* kUsed = "Đã dùng";
inline constexpr const char* kEvent = "Sự kiện";
inline constexpr const char* kVolume = "Âm lượng";
inline constexpr const char* kAnimationSpeed = "Tốc độ hoạt ảnh";
inline constexpr const char* kSave = "Lưu";
inline constexpr const char* kBack = "Quay lại";
inline constexpr const char* kSaveFailed = "Không lưu được tiến trình — trò chơi vẫn tiếp tục";
inline constexpr const char* kSettingsSaveFailed = "Không lưu được cài đặt";
inline constexpr const char* kDataLoadError = "Không đọc được dữ liệu trò chơi";
inline constexpr const char* kWaitEnemyTurn = "Chờ lượt kẻ địch...";
inline constexpr const char* kUpgradePreview = "Sau khi nâng cấp";

std::string of(core::CommandResult result);  // "" for Ok
std::string of(core::ShopResult result);     // "" for Ok; NotEnoughGold -> "Không đủ Vàng"
std::string of(core::RestResult result);     // "" for Ok
std::string of(core::EnterResult result);    // "" for Ok
std::string of(core::NodeType type);
std::string of(core::StatusType type);
std::string of(core::IntentType type);
std::string of(core::CardType type);
// Status tooltips state the multipliers from data/config.json (CombatEngine::rules()), never a copy.
std::string weakTip(double multiplier);        // "Yếu (Weak): gây ít hơn 25% sát thương" for 0.75
std::string vulnerableTip(double multiplier);  // "Dễ tổn thương (Vulnerable): nhận thêm 50% sát thương" for 1.5
std::string strengthTip(int stacks);           // "Sức mạnh (Strength): +2 sát thương mỗi đòn tấn công" for 2
std::string healed(int amount);                // "Đã hồi 12 HP"
std::string upgraded(const std::string& title);  // "Đã nâng cấp: Bash+"

}  // namespace game::app::text
