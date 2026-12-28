# Tiêm lỗi (fault injection)

Tệp này do `python tools/fault_injection.py --all --report docs/FAULT-INJECTION.md` sinh ra từ một lần chạy thật.
Script cố ý phá một luật trong **bản sao** mã nguồn (`build/fault-injection/`), build lại rồi chạy toàn bộ test.

Mã gốc: **423/423 ca đạt**. Kết quả: **9/9 lỗi bị bắt** bởi đúng ca viết cho luật đó.

| Mã | Phần của | Lỗi cố ý | Tệp | Sửa thành | Ca phải bắt được | Bắt được? | Tổng số ca đỏ |
|---|---|---|---|---|---|---|---|
| F1 | TV1 | HP ≤ 0: đòn mạnh hơn máu còn lại làm HP xuống số âm | `core/src/Combatant.cpp` | `const int hpLost = std::min(currentHp_, damage - blocked);` → `const int hpLost = damage - blocked;` | `TakeDamage_HpFloorsAtZero_KilledFlag` | Có | 16 |
| F2 | TV1 | Biên chuyển pha của Boss: `<=` thành `<`, nên đúng 75 HP không chuyển | `core/src/ai/PhasedAI.cpp` | `self.currentHp() <= thresholdHp_` → `self.currentHp() < thresholdHp_` | `Phased_SwitchesAtThresholdInclusive` | Có | 6 |
| F3 | TV1 | Gỡ bản sửa lỗi 3 (làm tròn số thực), kiểm chứng test hồi quy | `core/src/DamageCalculator.cpp` | `std::floor(damage + kRoundingSlack)` → `std::floor(damage + 0 * kRoundingSlack)` | `Damage_DataMultipliersDoNotLoseAPointToBinaryRounding` | Có | 1 |
| F4 | TV1 | Giáp đỡ đòn nhưng không bị trừ | `core/src/Combatant.cpp` | `block_ -= blocked;` → `block_ -= 0;` | `TakeDamage_BlockFirst` | Có | 8 |
| F5 | TV2 | Biên năng lượng: `>` thành `>=`, nên lá có giá đúng bằng năng lượng bị từ chối | `core/src/states/PlayerTurnState.cpp` | `if (card.cost() > player.currentEnergy())` → `if (card.cost() >= player.currentEnergy())` | `ISO-TV2 PlayCard energy boundary: cost == energy is played, cost == energy + 1 is refused` | Có | không đếm được (bộ test treo hoặc sập) |
| F6 | TV2 | Luật đi: cho vào tầng còn khóa phía sau | `core/src/run/RunSession.cpp` | `return stageIndex == currentStage_ ? EnterResult::Ok` → `return stageIndex >= currentStage_ ? EnterResult::Ok` | `Map_EnterLockedOrCompletedRejected` | Có | 14 |
| F7 | TV2 | Thiếu trường Save: tệp lưu không có `gold` vẫn được nhận | `infrastructure/src/save/SaveManager.cpp` | `player.at("gold").integer()` → `99` | `Load_MissingField_Corrupt` | Có | 21 |
| F8 | TV2 | Biên va chạm: thả bài đúng mép phải vẫn tính là trúng quái | `presentation/app/include/game/app/Geometry.h` | `p.x < x + width` → `p.x <= x + width` | `BattleInputController hit-test boundary: the enemy's left and top edges count, its right and bottom edges do not` | Có | 1 |
| F9 | TV2 | Gỡ bản sửa lỗi 1 (qua tầng hai lần), kiểm chứng test hồi quy | `presentation/app/src/StageFlow.cpp` | `if (stageCompleted_) return;` → (xóa dòng) | `ShopController leave twice completes only the shop stage` | Có | 3 |
