# Ma trận truy vết yêu cầu → ca kiểm thử

Tài liệu này nối từng yêu cầu trong đặc tả đồ án (`oop.docx`) với các ca kiểm thử chứng minh yêu cầu đó. Bộ kiểm thử nghiệm thu nằm trong `tests/acceptance/`, chạy trên **dữ liệu thật** trong `data/*.json` qua đúng các Factory, Controller và `CombatEngine` của game, nên một ca thất bại vừa chỉ ra yêu cầu bị vi phạm, vừa cho biết lỗi nằm ở mã nguồn hay ở dữ liệu phát hành.

## 1. Cách chạy

Chạy từ thư mục gốc của repo, sau khi đã cấu hình và build preset `debug` (xem README, mục 3).

```powershell
ctest --preset debug                                   # toàn bộ bộ test qua CTest
build\debug\bin\game_tests.exe                         # toàn bộ bộ test, in chi tiết ca lỗi
build\debug\bin\game_tests.exe -tc="UC03*"             # chỉ các ca của một yêu cầu
build\debug\bin\game_tests.exe -tc="S4.2-M10*"         # chỉ các ca của Màn 10 (Boss)
build\debug\bin\game_tests.exe -tc="LOGIC-*"           # chỉ nhóm săn lỗi logic
build\debug\bin\game_tests.exe -sf="*acceptance*"      # chỉ bộ nghiệm thu
build\debug\bin\game_tests.exe -sf="*acceptance*" -d   # kèm thời gian từng ca
build\debug\bin\game_tests.exe -ltc                    # liệt kê tên mọi ca
```

## 2. Quy ước đặt tên

Mỗi `TEST_CASE` bắt đầu bằng mã yêu cầu, nên khi một ca thất bại thì dòng đầu của thông báo lỗi đã chỉ đúng mục trong đặc tả.

| Tiền tố | Ý nghĩa |
|---|---|
| `S4.1`, `S4.2`, `S4.3` | Mục 4 của đặc tả (thiết kế màn chơi). `S4.2-M<n>` là Màn n trong bảng 10 màn. |
| `S5.1-<stt>`, `S5.2-<stt>`, `S5.3` | Mục 5 (16 thực thể). Số thứ tự trùng cột STT trong đặc tả. |
| `UC0n-<bước>` | Bước của luồng chính trong Use Case n (ví dụ `UC03-3..5` là bước 3 đến 5). |
| `UC0n-E<k>` | Luồng ngoại lệ thứ k của Use Case n. |
| `S6.3-include`, `S6.3-extend` | Quan hệ giữa các Use Case (mục 6.3). |
| `F1.x.y` | Chức năng trong cây phân rã (mục 6.1) không có Use Case riêng. |
| `S7.2` | Quan hệ giữa các lớp (mục 7.2). |
| `LOGIC-FUZZ`, `LOGIC-DET`, `LOGIC-SAVE`, `LOGIC-INTENT`, `LOGIC-BOUNDARY`, `LOGIC-ROBUST` | Nhóm săn lỗi logic (mục 9 dưới đây). |

Các tệp của bộ nghiệm thu:

| Tệp | Nội dung |
|---|---|
| `tests/acceptance/StageAndEntityTests.cpp` | Mục 4 và mục 5 của đặc tả, quan hệ lớp mục 7.2. |
| `tests/acceptance/UseCaseTests.cpp` | UC01–UC08, mục 6.3, các chức năng F1.1.2, F1.1.3, F1.3.2, F1.3.3. |
| `tests/acceptance/FuzzInvariantTests.cpp` | Chạy trọn nhiều lượt chơi bằng bot, kiểm tra bất biến sau mỗi lệnh; tính tất định; lưu và nạp. |
| `tests/acceptance/BoundaryTests.cpp` | Bảng giá trị biên và các thao tác lặp hoặc sai chỉ số. |
| `tests/acceptance/AcceptanceSupport.h` | Phần dùng chung: dựng trận trên dữ liệu thật, hàm kiểm tra bất biến trận đấu. |

Các tệp trong `tests/core`, `tests/run`, `tests/infra`, `tests/app` là kiểm thử đơn vị cho từng lớp; cột "Kiểm thử đơn vị bổ trợ" chỉ ra tệp liên quan.

## 3. Mục 4.1 — Sáu loại nút

| Yêu cầu | Ca kiểm thử | Tệp |
|---|---|---|
| Đủ 6 loại nút; mỗi loại mở đúng màn hình | `S4.1 sáu loại nút: bản đồ dùng đủ 6 NodeType và mỗi loại mở đúng Scene` | StageAndEntityTests.cpp |
| Quái thường 1–2 con; Elite thưởng lớn và chắc chắn rơi 1 Relic; Boss có 2 pha | `S4.1 quái thường 1-2 con - Elite chắc chắn rơi 1 Relic kèm thẻ hiếm - Boss có 2 pha` | StageAndEntityTests.cpp |
| Sự kiện / Kho báu | `S4.2-M3 …` (2 ca), `UC08-1 …` (2 ca) | StageAndEntityTests.cpp, UseCaseTests.cpp |
| Trạm nghỉ: Nghỉ ngơi 30% hoặc Rèn bài | `S4.2-M5 và M9 …`, `UC07-…` | StageAndEntityTests.cpp, UseCaseTests.cpp |
| Cửa hàng | `S4.2-M7 …` (2 ca), `UC08-2..3 …`, `UC08-2 dịch vụ Xóa bài …` | StageAndEntityTests.cpp, UseCaseTests.cpp |

## 4. Mục 4.2 — Mười màn chơi

| Màn | Yêu cầu | Ca kiểm thử | Tệp |
|---|---|---|---|
| 1–10 | Thứ tự loại nút, kẻ địch, HP | `S4.2 mười màn: đúng thứ tự loại nút - kẻ địch - HP theo bảng đặc tả`; `S4.2 mỗi màn chiến đấu dựng đúng số quái với HP đầy và chưa có Giáp` | StageAndEntityTests.cpp |
| 1 | Slime Nhỏ 30 HP, luân phiên 6 sát thương / 5 Giáp | `S4.2-M1 Slime Nhỏ luân phiên: đánh 6 sát thương rồi tạo 5 Giáp` | StageAndEntityTests.cpp |
| 2 | Cultist 40 HP, buff +2 Strength rồi đánh 7, 9, 11 | `S4.2-M2 Cultist: lượt đầu buff +2 Strength rồi đánh 7 - 9 - 11` | StageAndEntityTests.cpp |
| 3 | Rương: 1 Relic khởi đầu hoặc 50 Vàng | `S4.2-M3 Rương Kho Báu Cổ: 1 Relic nhóm khởi đầu (đã lộ diện) hoặc 50 Vàng`; `S4.2-M3 Relic của rương thay đổi theo seed và đủ cả 3 Relic khởi đầu` | StageAndEntityTests.cpp |
| 4 | 2 Goblin 22 HP, đánh 2×3 hoặc gây Weak | `S4.2-M4 hai Goblin Trinh Sát: mỗi lượt đánh 2x3 hoặc gây Weak - không lặp quá 2 lần` | StageAndEntityTests.cpp |
| 5, 9 | Lửa trại | `S4.2-M5 và M9 Lửa trại: hồi 30% HP hoặc nâng cấp 1 lá bài` | StageAndEntityTests.cpp |
| 6 | Hiệp Sĩ Hắc Ám 75 HP, 12 sát thương / 12 Giáp | `S4.2-M6 Hiệp Sĩ Hắc Ám luân phiên: đánh mạnh 12 rồi tạo 12 Giáp` | StageAndEntityTests.cpp |
| 7 | Thương nhân: 5 thẻ, 2 bình thuốc, 2 Relic, xóa bài | `S4.2-M7 Thương nhân: bán 5 thẻ bài + 2 bình thuốc + 2 Relic và dịch vụ xóa bài`; `S4.2-M7 giá cửa hàng lấy từ config.json theo độ hiếm - không có giá viết cứng` | StageAndEntityTests.cpp |
| 8 | Pháp Sư Độc Dược 65 HP, Weak + Vulnerable, 8 sát thương | `S4.2-M8 Pháp Sư Độc Dược: gây Weak 2 + Vulnerable 2 rồi bắn 8 (12 khi đang Vulnerable)` | StageAndEntityTests.cpp |
| 10 | Chúa Tể Hắc Ám 150 HP, pha 1 đánh 14 / 15 Giáp | `S4.2-M10 Chúa Tể Hắc Ám pha 1: đánh 14 rồi tạo 15 Giáp - còn trên 75 HP thì không đổi pha` | StageAndEntityTests.cpp |
| 10 | Pha 2 khi HP ≤ 75: +4 Strength, mỗi đòn 24 | `S4.2-M10 Chúa Tể Hắc Ám pha 2: HP <= 75 thì +4 Strength và mỗi đòn 24 (20 + 4)`; `LOGIC-BOUNDARY ngưỡng chuyển pha của Boss: 76 HP chưa đổi - 75 HP đổi - 74 HP đổi - chỉ một lần` | StageAndEntityTests.cpp, BoundaryTests.cpp |

Kiểm thử đơn vị bổ trợ: `tests/core/AiTests.cpp` (ba kiểu AI), `tests/infra/FactoryTests.cpp`, `tests/infra/ContentLoaderTests.cpp`.

## 5. Mục 4.3 — Qua màn và lưu tiến trình

| Yêu cầu | Ca kiểm thử | Tệp |
|---|---|---|
| Màn chiến đấu: hạ hết kẻ địch và nhận thưởng xong mới mở màn kế | `S4.3 màn chiến đấu: phải hạ toàn bộ kẻ địch VÀ nhận thưởng xong mới mở màn kế` | StageAndEntityTests.cpp |
| Màn phi chiến đấu: hoàn tất lựa chọn rồi bấm Tiếp tục | `S4.3 màn phi chiến đấu: hoàn tất lựa chọn rồi bấm Tiếp tục mới sang màn kế` | StageAndEntityTests.cpp |
| Auto-Save ghi CurrentStage, CurrentHP, Gold, MasterDeck vào `save.json` lúc chuyển màn | `S4.3 Auto-Save: save.json ghi CurrentStage - CurrentHP - Gold - MasterDeck đúng lúc chuyển màn` | StageAndEntityTests.cpp |
| Tệp lưu luôn khớp trạng thái ở mọi lần chuyển màn | `LOGIC-SAVE thoát và Tiếp tục ở MỌI lần chuyển màn …`; `LOGIC-SAVE cùng phép thử trên tệp save.json thật …` | FuzzInvariantTests.cpp |

Kiểm thử đơn vị bổ trợ: `tests/infra/SaveManagerTests.cpp`, `tests/app/FlowControllerTests.cpp` (StageFlow), `tests/app/FullRunTests.cpp`.

## 6. Mục 5 — Mười sáu thực thể

### 6.1. Thực thể cụ thể (mục 5.1)

| STT | Thực thể | Ca kiểm thử | Tệp |
|---|---|---|---|
| 1 | Player (Hiệp Sĩ Thép) | `S5.1-01 Player Hiệp Sĩ Thép: MaxHP 80 - MaxEnergy 3 - Gold 99 - Block 0 - Strength 0 - 5 Strike 4 Defend 1 Bash` | StageAndEntityTests.cpp |
| 2 | Slime Nhỏ | `S5.1-02 Slime Nhỏ: MaxHP 30 - BaseDamage 6 - Giáp 5` | StageAndEntityTests.cpp |
| 3 | Cultist | `S5.1-03 Cultist: MaxHP 40 - BaseDamage 5 - Strength 0 - buff +2` | StageAndEntityTests.cpp |
| 4 | Goblin Trinh Sát | `S5.1-04 Goblin Trinh Sát: MaxHP 22 - BaseDamage 3 x2 đòn - Weak giảm 25% sát thương` | StageAndEntityTests.cpp |
| 5 | Pháp Sư Độc Dược | `S5.1-05 Pháp Sư Độc Dược: MaxHP 65 - BaseDamage 8 - DebuffStacks 2 - Vulnerable +50%` | StageAndEntityTests.cpp |
| 6 | Hiệp Sĩ Hắc Ám | `S5.1-06 Hiệp Sĩ Hắc Ám: MaxHP 75 - BaseDamage 12 - BaseBlock 12 - Elite` | StageAndEntityTests.cpp |
| 7 | Chúa Tể Hắc Ám | `S5.1-07 Chúa Tể Hắc Ám: MaxHP 150 - pha 1 đánh 14 / 15 Giáp - ngưỡng 75 - pha 2 +4 Strength đánh 20` | StageAndEntityTests.cpp |
| 8 | Card | `S5.1-08 Card: Id - Title - Cost 0..2 - 3 loại - Rarity - IsUpgraded - Effects[] và các lá nêu trong đặc tả` | StageAndEntityTests.cpp |
| 9 | Relic | `S5.1-09 Relic: Id - Name - TriggerCondition - EffectValue (Máu Quỷ hồi 6 sau trận thắng - Bùa Sức Mạnh +1 đầu trận)`; `S5.1-09 Relic bị động theo đúng thời điểm kích hoạt: đầu trận - đầu mỗi lượt - sau trận thắng` | StageAndEntityTests.cpp |
| 10 | Potion | `S5.1-10 Potion: Id - Name - TargetType - EffectValue (Bình Máu hồi 20 - Bình Năng Lượng +2)` | StageAndEntityTests.cpp |

### 6.2. Thực thể trừu tượng và hệ thống (mục 5.2)

| STT | Thực thể | Trách nhiệm được kiểm | Ca kiểm thử | Tệp |
|---|---|---|---|---|
| 11 | Combatant | Lớp trừu tượng chung; trừ Giáp trước Máu | `S5.2-11 Combatant: lớp trừu tượng chung của Player và Enemy - trừ Giáp trước Máu` | StageAndEntityTests.cpp |
| 12 | StatusEffect | Hệ số sát thương; tự giảm lượt | `S5.2-12 StatusEffect: Strength / Weak / Vulnerable tính hệ số và tự giảm lượt khi hết lượt của chủ` | StageAndEntityTests.cpp |
| 13 | CombatEngine | TurnCount; 4 trạng thái; kiểm tra năng lượng; thắng / thua | `S5.2-13 CombatEngine: TurnCount và 4 trạng thái PlayerTurn - EnemyTurn - Victory - Defeat` | StageAndEntityTests.cpp |
| 14 | DeckManager | 5 chồng bài; tay tối đa 10; Fisher-Yates | `S5.2-14 DeckManager: MasterDeck - DrawPile - Hand (tối đa 10) - DiscardPile - ExhaustPile và xào Fisher-Yates`; `S5.2-14 xào bài đều tay: mỗi lá xuất hiện ở mỗi vị trí với tần suất gần 1/n` | StageAndEntityTests.cpp |
| 15 | StageNode | StageIndex, NodeType, EnemyIds, IsCompleted | `S5.2-15 StageNode: StageIndex 1..10 - NodeType - EnemyIds[] - IsCompleted chỉ tiến về phía trước` | StageAndEntityTests.cpp |
| 16 | RunSession | Trạng thái lượt chơi, đủ để tuần tự hóa | `S5.2-16 RunSession: CurrentStage - CurrentHP - MaxHP - Gold - MasterDeckIds[] - RelicIds[] đủ để tuần tự hóa` | StageAndEntityTests.cpp |

### 6.3. Không có luật ẩn (mục 5.3)

| Yêu cầu | Ca kiểm thử | Tệp |
|---|---|---|
| Mọi thông số nằm trong JSON và được nạp qua Factory | `S5.3 không có luật ẩn: mọi id trong stages.json và config.json đều dựng được thành đối tượng qua Factory`; `S4.2-M7 giá cửa hàng lấy từ config.json theo độ hiếm - không có giá viết cứng`; `F1.3.3 nạp cấu hình từ JSON: đủ nội dung - thiếu thư mục dữ liệu thì báo DataLoadError chứ không crash` | StageAndEntityTests.cpp, UseCaseTests.cpp |

| Chữ hiển thị cho người chơi khớp số liệu thật trong JSON | `S5.3 mô tả hiển thị khớp số liệu thật: mọi con số của hiệu ứng (thẻ bài - Relic - Potion) đều có trong câu mô tả` | StageAndEntityTests.cpp |
| Bản nâng cấp "+" không kém bản thường | `S5.1-08 phiên bản + không bao giờ kém bản thường: Cost không tăng - tổng hiệu ứng không giảm - phải tốt hơn ở ít nhất một điểm` | StageAndEntityTests.cpp |
| Ý định khai báo của từng chiêu khớp hiệu ứng thật; không có chiêu thừa | `S5.2 ý định khai báo trong enemies.json khớp hiệu ứng thật của chiêu: tấn công có sát thương - phòng thủ có Giáp - buff/debuff có trạng thái` | StageAndEntityTests.cpp |

Kiểm thử đơn vị bổ trợ: `tests/core/CombatantTests.cpp`, `tests/core/DamageAndStatusTests.cpp`, `tests/core/DeckTests.cpp`, `tests/core/CombatEngineTests.cpp`, `tests/run/RunSessionTests.cpp`.

## 7. Mục 6.2 — Tám Use Case

### UC01 — Khởi tạo và nạp hành trình chơi

| Bước / luồng | Ca kiểm thử | Tệp |
|---|---|---|
| 1. Kiểm tra `save.json` để bật / tắt nút Tiếp tục | `UC01-1 không có save.json: nút Tiếp tục bị tắt và có thông báo hướng dẫn Chơi mới`; `UC01-1 có save.json hợp lệ: nút Tiếp tục được bật và không có thông báo` | UseCaseTests.cpp |
| 2. Chơi mới | `UC01-2a Chơi mới: RunSession tại Tầng 1 - MaxHP 80 - Gold 99 - 10 lá - sinh 10 StageNode`; `UC01-2a Chơi mới khi đang có save cũ: ghi đè bằng hành trình mới` | UseCaseTests.cpp |
| 2. Tiếp tục | `UC01-2b Tiếp tục: SaveManager.Load khôi phục nguyên trạng máu - vàng - bộ bài - tầng - Relic - Potion` | UseCaseTests.cpp |
| 3. Chuyển sang bản đồ | Kiểm trong hai ca `UC01-2a …` và `UC01-2b …` (lệnh điều hướng sang Map) | UseCaseTests.cpp |
| Ngoại lệ: thiếu tệp hoặc lỗi cấu trúc JSON | `UC01-E1 save.json lỗi cấu trúc hoặc dữ liệu vô lý: Tiếp tục bị tắt - có thông báo - không crash`; `LOGIC-FUZZ save.json bị sửa ngẫu nhiên 250 kiểu …` | UseCaseTests.cpp, FuzzInvariantTests.cpp |

### UC02 — Điều hướng bản đồ và vào màn chơi

| Bước / luồng | Ca kiểm thử | Tệp |
|---|---|---|
| 1. Hiển thị 10 tầng: đã qua, hiện tại, còn khóa | `UC02-1 bản đồ 10 tầng: nút đã qua - nút hiện tại mở khóa - nút phía sau còn khóa` | UseCaseTests.cpp |
| 2–4. Chọn nút, đọc NodeType, mở đúng Scene | `UC02-2..4 chọn nút hiện tại: đọc NodeType và mở đúng Battle / RestSite / Shop / Event cho cả 10 tầng` | UseCaseTests.cpp |
| Ngoại lệ: nút chưa mở khóa hoặc đã hoàn thành | `UC02-E1 bấm nút chưa mở khóa hoặc đã hoàn thành: từ chối và giữ nguyên màn hình`; `UC02-E1 hành trình đã kết thúc: không vào được nút nào nữa` | UseCaseTests.cpp |

### UC03 — Đánh thẻ bài

| Bước / luồng | Ca kiểm thử | Tệp |
|---|---|---|
| 1–2. Kéo-thả, gửi PlayCardCommand | `UC03-1..2 kéo-thả lá bài từ Hand vào mục tiêu hợp lệ gửi PlayCardCommand tới CombatEngine` | UseCaseTests.cpp |
| 3–5. Kiểm tra năng lượng, trừ năng lượng, gỡ bài, chạy hiệu ứng, vào DiscardPile | `UC03-3..5 đủ năng lượng: trừ Energy - gỡ bài khỏi Hand - chạy hiệu ứng - bài vào DiscardPile` | UseCaseTests.cpp |
| 4. Hiệu ứng chạy tuần tự | `UC03-4 hiệu ứng chạy tuần tự theo danh sách: Bash gây 8 rồi mới gắn Vulnerable - Iron Wave Giáp rồi đánh` | UseCaseTests.cpp |
| 5. Bài Exhaust vào ExhaustPile | `UC03-5 lá bài có Exhaust (và mọi lá Power) vào ExhaustPile thay vì DiscardPile` | UseCaseTests.cpp |
| 6. Kiểm tra kết thúc trận («include» UC06) | `UC03-6 / S6.3-include: hạ quái cuối bằng thẻ bài thì kiểm tra kết thúc trận chuyển ngay sang Victory` | UseCaseTests.cpp |
| Ngoại lệ 1: thiếu năng lượng | `UC03-E1 thiếu năng lượng (CurrentEnergy < Cost): từ chối lệnh và trả bài về tay` | UseCaseTests.cpp |
| Ngoại lệ 1: đang lượt quái | `UC03-E1 đang lượt quái (EnemyTurnState): mọi PlayCardCommand bị từ chối` | UseCaseTests.cpp |
| Ngoại lệ 2: DrawPile cạn («extend» xào lại) | `UC03-E2 / S6.3-extend: rút thêm bài khi DrawPile cạn thì xào DiscardPile thành DrawPile mới rồi rút tiếp`; `UC03-E2 xào lại giữa chừng: rút hết DrawPile trước - phần còn thiếu lấy từ DiscardPile đã xào` | UseCaseTests.cpp |
| Mục tiêu hoặc vị trí bài sai | `UC03 mục tiêu hoặc vị trí bài không hợp lệ: từ chối và không đổi trạng thái` | UseCaseTests.cpp |

### UC04 — Sử dụng bình thuốc

| Bước / luồng | Ca kiểm thử | Tệp |
|---|---|---|
| 1. Chọn Potion và mục tiêu | `UC04-1 chọn Potion trên thanh hành trang bằng chuột: bình tự thân dùng ngay - bình cần mục tiêu chờ chọn quái` | UseCaseTests.cpp |
| 2–3. Tác dụng ngay, không tốn Energy, xóa bình | `UC04-1..3 Bình Máu: hồi 20 HP ngay - không tốn Energy - bình biến mất khỏi hành trang`; `UC04-2 Bình Năng Lượng +2 Energy ngay lập tức và Bình Lửa gây 20 sát thương - đều không tốn Energy`; `UC04-2 bình cần mục tiêu mà không có mục tiêu hợp lệ: từ chối và giữ nguyên bình` | UseCaseTests.cpp |
| 4. Kiểm tra kết thúc trận | `UC04-4 / S6.3-include: bình thuốc hạ gục kẻ địch cuối cùng thì trận kết thúc ngay` | UseCaseTests.cpp |
| Ngoại lệ: ô trống | `UC04-E1 ô hành trang trống: thao tác dùng thuốc bị vô hiệu` | UseCaseTests.cpp |
| Ngoại lệ: đang lượt quái | `UC04-E1 đang lượt quái (EnemyTurnState): không dùng được thuốc và bình không bị mất` | UseCaseTests.cpp |

### UC05 — Kết thúc lượt và AI quái vật

| Bước / luồng | Ca kiểm thử | Tệp |
|---|---|---|
| 1–2. Đẩy bài thừa vào DiscardPile, giảm 1 lượt StatusEffect | `UC05-1..2 Kết thúc lượt: toàn bộ bài thừa trên Hand vào DiscardPile và StatusEffect của Player giảm 1 lượt`; `UC05-2 trạng thái của quái giảm vào cuối lượt của chính quái (không phải cuối lượt người chơi)` | UseCaseTests.cpp |
| 3. Sang EnemyTurnState, khóa thao tác | `UC05-3 chuyển sang EnemyTurnState: khóa mọi thao tác (đánh bài - dùng thuốc - kết thúc lượt)` | UseCaseTests.cpp |
| 4. Từng quái còn sống: xóa giáp cũ, ra đòn theo NextIntent | `UC05-4 từng quái còn sống: xóa Giáp cũ rồi ra đòn đúng NextIntent đã báo trước`; `UC05-4 quái đã chết (CurrentHP = 0) không ra đòn - chỉ quái còn sống hành động` | UseCaseTests.cpp |
| 5. Về PlayerTurnState: xóa giáp Player, hồi Energy, intent mới, rút 5 lá | `UC05-5 về PlayerTurnState: xóa Giáp cũ của Player - hồi đầy MaxEnergy - quái tính intent mới - rút 5 lá` | UseCaseTests.cpp |
| Ngoại lệ 1: Player hết máu giữa lượt quái | `UC05-E1 / S6.3-include: Player hết máu giữa lượt quái thì ngắt vòng lặp quái còn lại và thua ngay` | UseCaseTests.cpp |
| Ngoại lệ 2: Boss ≤ 75 HP chuyển Phase 2 | `UC05-E2 / S6.3-extend: Boss còn <= 75 HP thì chuyển Phase 2 trong lượt của Boss - +4 Strength vĩnh viễn - đổi bộ chiêu` | UseCaseTests.cpp |

### UC06 — Thắng / thua và nhận thưởng

| Bước / luồng | Ca kiểm thử | Tệp |
|---|---|---|
| 1. Thắng trận: Relic sau trận, Gold, 3 lá chọn 1, hoàn thành nút, Auto-Save, về Map | `UC06-1 thắng trận: VictoryState - Relic sau trận - thưởng Gold + 3 lá chọn 1 - đánh dấu hoàn thành - Auto-Save - về Map` | UseCaseTests.cpp |
| 1. Thắng Elite: thêm 1 Relic | `UC06-1 thắng Elite: thưởng nhiều Vàng hơn - có thẻ hiếm - chắc chắn thêm 1 Relic` | UseCaseTests.cpp |
| 1. Thắng Boss | `UC06 thắng Boss: nhận thưởng xong thì hành trình hoàn thành - bảng tổng kết chiến thắng - save bị xóa` | UseCaseTests.cpp |
| 2. Thua trận: tổng kết, về MainMenu | `UC06-2 thua trận: DefeatState - bảng tổng kết (số tầng - quái đã hạ - bộ bài) - về MainMenu - save bị xóa` | UseCaseTests.cpp |
| Ngoại lệ: Bỏ qua thẻ thưởng | `UC06-E1 Bỏ qua thẻ thưởng (Skip Card): không thêm bài - chỉ nhận Gold - vẫn hoàn thành màn` | UseCaseTests.cpp |

### UC07 — Trạm nghỉ

| Bước / luồng | Ca kiểm thử | Tệp |
|---|---|---|
| 1. Hai lựa chọn Nghỉ ngơi / Rèn bài | `UC07-1 Lửa trại hiển thị 2 lựa chọn: Nghỉ ngơi và Rèn bài` | UseCaseTests.cpp |
| 2. Chỉ chọn 1 hành động | `UC07-2 chỉ được chọn 1 hành động: nghỉ rồi thì không rèn - không nghỉ lần hai` | UseCaseTests.cpp |
| 2a. Nghỉ ngơi hồi 30% MaxHP, không vượt MaxHP | `UC07-2a Nghỉ ngơi: hồi 30% MaxHP và không vượt quá MaxHP`; `LOGIC-BOUNDARY Nghỉ ngơi 30% với MaxHP lẻ: làm tròn xuống và không vượt MaxHP` | UseCaseTests.cpp, BoundaryTests.cpp |
| 2b. Rèn bài | `UC07-2b Rèn bài: danh sách chỉ gồm bài chưa nâng cấp - chọn 1 lá lên phiên bản +`; `UC07-2b hủy Rèn bài quay lại chọn: chưa mất lượt hành động` | UseCaseTests.cpp |
| 3. Hoàn thành màn, Auto-Save, về Map | `UC07-3 / S6.3-include: đánh dấu hoàn thành màn - Auto-Save - về MapScene` | UseCaseTests.cpp |
| Ngoại lệ: mọi lá đã nâng cấp | `UC07-E1 toàn bộ MasterDeck đã nâng cấp: Rèn bài bị vô hiệu hóa - chỉ cho Nghỉ ngơi` | UseCaseTests.cpp |

### UC08 — Cửa hàng và Kho báu

| Bước / luồng | Ca kiểm thử | Tệp |
|---|---|---|
| 1. Kho báu: 1 Relic ngẫu nhiên hoặc 50 Gold, bấm Tiếp tục | `UC08-1 Kho báu: chọn nhận 1 Relic ngẫu nhiên - chỉ được chọn 1 lần - bấm Tiếp tục`; `UC08-1 Kho báu: chọn nhận 50 Gold thì không nhận Relic` | UseCaseTests.cpp |
| 2. Cửa hàng bày bán kèm giá và dịch vụ Xóa bài | `S4.2-M7 Thương nhân: bán 5 thẻ bài + 2 bình thuốc + 2 Relic và dịch vụ xóa bài`; `UC08-2 dịch vụ Xóa bài: trả phí - bỏ đúng 1 lá khỏi MasterDeck - mỗi lần ghé chỉ một lần` | StageAndEntityTests.cpp, UseCaseTests.cpp |
| 3. Mua: trừ Gold, cập nhật MasterDeck / hành trang | `UC08-2..3 Cửa hàng: mua thẻ bài / bình thuốc / Relic trừ đúng Gold và cập nhật MasterDeck - hành trang` | UseCaseTests.cpp |
| 4. Rời cửa hàng: Auto-Save, về Map | `UC08-4 / S6.3-include: Rời cửa hàng gọi Auto-Save rồi quay lại MapScene` | UseCaseTests.cpp |
| Ngoại lệ: không đủ Vàng | `UC08-E1 Gold nhỏ hơn giá vật phẩm hoặc phí xóa bài: từ chối - giữ nguyên Gold - báo "Không đủ Vàng"`; `LOGIC-BOUNDARY Vàng vừa đủ: đúng bằng giá thì mua được và còn 0 - thiếu 1 thì bị từ chối` | UseCaseTests.cpp, BoundaryTests.cpp |

Kiểm thử đơn vị bổ trợ cho mục 7: `tests/app/FlowControllerTests.cpp`, `tests/app/BattleAppTests.cpp`, `tests/run/RewardTests.cpp`, `tests/run/RestSiteTests.cpp`, `tests/run/ShopTests.cpp`, `tests/run/TreasureTests.cpp`.

## 8. Mục 6.1, 6.3 và 7.2

### Quan hệ «include» và «extend» (mục 6.3)

| Quan hệ | Ca kiểm thử | Tệp |
|---|---|---|
| UC03 «include» kiểm tra kết thúc trận | `UC03-6 / S6.3-include: …`; `S6.3-include kiểm tra kết thúc trận: sau mỗi lá bài và sau mỗi đòn của quái - không bao giờ trễ một nhịp` | UseCaseTests.cpp |
| UC05 «include» kiểm tra kết thúc trận | `UC05-E1 / S6.3-include: …`; `S6.3-include kiểm tra kết thúc trận: …` | UseCaseTests.cpp |
| UC04 kết thúc trận khi bình thuốc hạ quái | `UC04-4 / S6.3-include: …` | UseCaseTests.cpp |
| UC06 «include» Auto-Save | `S6.3-include Auto-Save: UC06 nhận thưởng ghi save.json trước khi quay lại bản đồ` | UseCaseTests.cpp |
| UC07 «include» Auto-Save | `UC07-3 / S6.3-include: …` | UseCaseTests.cpp |
| UC08 «include» Auto-Save | `UC08-4 / S6.3-include: …`; `UC08-1 Kho báu: chọn nhận 50 Gold thì không nhận Relic` | UseCaseTests.cpp |
| UC03 «extend» xào lại DiscardPile | `UC03-E2 / S6.3-extend: …`; `UC03-E2 xào lại giữa chừng: …` | UseCaseTests.cpp |
| UC05 «extend» Boss chuyển pha | `UC05-E2 / S6.3-extend: …`; `S4.2-M10 Chúa Tể Hắc Ám pha 2: …` | UseCaseTests.cpp, StageAndEntityTests.cpp |

### Cây chức năng (mục 6.1)

| Chức năng | Ca kiểm thử | Tệp |
|---|---|---|
| F1.1.1 Menu chính, Chơi mới / Tiếp tục | Các ca `UC01-…` | UseCaseTests.cpp |
| F1.1.2 Tạm dừng / Tiếp tục, xem bộ bài | `F1.1.2 Tạm dừng / Tiếp tục: ESC trong trận mở Pause - trận đấu bên dưới đứng yên - Tiếp tục thì chơi lại`; `F1.1.2 menu Tạm dừng: Tiếp tục - Xem bộ bài (MasterDeck) - Cài đặt - Về menu chính (giữ save) - Thoát`; `F1.1.2 thoát giữa trận rồi Tiếp tục hành trình: quay về đầu tầng đang chơi với trạng thái đã lưu` | UseCaseTests.cpp |
| F1.1.3 Cài đặt âm thanh, tốc độ hiệu ứng, thoát | `F1.1.3 Cài đặt âm thanh và tốc độ hiệu ứng: lưu settings.json và còn nguyên sau khi mở lại game`; `F1.1.3 tốc độ hiệu ứng chỉ đổi thời gian hoạt cảnh - không đổi kết quả trận đấu`; `F1.1.3 thoát trò chơi: menu chính và menu tạm dừng đều yêu cầu quit` | UseCaseTests.cpp |
| F1.2.1 Bản đồ 10 tầng | Các ca `UC02-…` | UseCaseTests.cpp |
| F1.2.2 Chiến đấu theo lượt và AI quái | Các ca `UC03-…`, `UC04-…`, `UC05-…`, `S4.2-M…` | UseCaseTests.cpp, StageAndEntityTests.cpp |
| F1.2.3 Thắng / thua và phần thưởng | Các ca `UC06-…` | UseCaseTests.cpp |
| F1.3.1 Auto-Save và nạp tiến trình | `S4.3 Auto-Save: …`; `UC01-2b …`; các ca `LOGIC-SAVE …` | StageAndEntityTests.cpp, UseCaseTests.cpp, FuzzInvariantTests.cpp |
| F1.3.2 Điểm số và tổng kết | `F1.3.2 tổng kết cuối hành trình: điểm = 100/tầng + 20/quái + 50/Elite + 500 khi hạ Boss`; `UC06-2 thua trận: …`; `UC06 thắng Boss: …` | UseCaseTests.cpp |
| F1.3.3 Nạp cấu hình từ JSON | `F1.3.3 nạp cấu hình từ JSON: đủ nội dung - thiếu thư mục dữ liệu thì báo DataLoadError chứ không crash`; `S5.3 …` | UseCaseTests.cpp, StageAndEntityTests.cpp |
| F1.4.1 Quái thường, Elite, Boss 2 pha | Các ca `S4.2-M1`, `M2`, `M4`, `M6`, `M8`, `M10` | StageAndEntityTests.cpp |
| F1.4.2 Cửa hàng và Trạm nghỉ | Các ca `UC07-…`, `UC08-2…`, `UC08-4…`, `UC08-E1…` | UseCaseTests.cpp |
| F1.4.3 Kho báu / Sự kiện | Các ca `UC08-1 …`, `S4.2-M3 …` | UseCaseTests.cpp, StageAndEntityTests.cpp |

### Quan hệ lớp (mục 7.2)

| Yêu cầu | Ca kiểm thử | Tệp |
|---|---|---|
| Kế thừa, thực thi giao diện, hủy đa hình an toàn, không sao chép chủ sở hữu | `S7.2 quan hệ lớp: kế thừa Combatant - thực thi ICardEffect / IBattleState / ICombatObserver / ISaveRepository`; `S5.2-11 Combatant: …` | StageAndEntityTests.cpp |

## 9. Săn lỗi logic

Nhóm này không gắn với một dòng cụ thể của đặc tả; nó kiểm các tính chất phải đúng với **mọi** lượt chơi.

### 9.1. Bất biến sau mỗi lệnh (kiểm thử ngẫu nhiên có seed)

Mỗi lượt chơi là hàm thuần của (seed của game, seed lựa chọn của bot); thông báo lỗi in cả hai seed nên tái hiện được.

| Bất biến | Nơi kiểm |
|---|---|
| 0 ≤ HP ≤ MaxHP, Giáp ≥ 0 (người chơi và mọi quái) | `battleViolations` trong AcceptanceSupport.h |
| Energy ≥ 0, Gold ≥ 0, Gold không đổi trong trận | `battleViolations`; `playBattle` trong FuzzInvariantTests.cpp |
| Tay bài ≤ 10 | `battleViolations` |
| Bảo toàn lá bài: Draw + Hand + Discard + Exhaust đúng bằng MasterDeck, từng lá một | `battleViolations` |
| Trận đấu không làm đổi MasterDeck | `playBattle`; `AuditingGreedyBot` |
| Không trạng thái nào có số tầng ≤ 0 | `battleViolations` |
| Quái đã chết không hành động, không lên kế hoạch, không nhận Giáp, không chết hai lần | `Watchdog` trong FuzzInvariantTests.cpp |
| Không lệnh nào được nhận ngoài lượt người chơi (trước trận, trong lượt quái, sau trận) | `Watchdog::probeLockedCommands`; `playBattle` |
| Lệnh bị từ chối không làm đổi trạng thái | `playBattle` (so chữ ký trạng thái trước và sau) |
| Số lượt tăng đúng 1; trận chỉ kết thúc một lần; Boss chỉ đổi pha một lần | `Watchdog` |
| Giai đoạn trận khớp sự thật: Victory thì hết quái, Defeat thì người chơi hết máu | `battleViolations` |
| Chỉ số tầng chỉ tăng đúng 1; nút vừa qua được đánh dấu hoàn thành; nút kế chưa mở trước lúc đó | `playRun`; `AuditingGreedyBot` |
| Tệp lưu khớp lượt chơi ở mọi lần chuyển màn; lượt chơi kết thúc thì không còn tệp lưu | `playRun`; ca GreedyBot |

| Ca kiểm thử | Bot | Tệp |
|---|---|---|
| `LOGIC-FUZZ 200 lượt chơi với bot đánh ngẫu nhiên hợp lệ: bất biến trận đấu và hành trình giữ sau MỌI lệnh` | Chỉ ra lệnh hợp lệ, chọn ngẫu nhiên | FuzzInvariantTests.cpp |
| `LOGIC-FUZZ 200 lượt chơi với bot phá rối (chỉ số sai - mục tiêu sai - ô trống): không crash - lệnh bị từ chối không đổi trạng thái` | Một nửa số lệnh là rác | FuzzInvariantTests.cpp |
| `LOGIC-FUZZ 100 lượt chơi trọn vẹn với GreedyBot qua đúng luồng nhập liệu của giao diện: bất biến giữ ở mọi khung hình` | GreedyBot, đi qua SceneManager và các Controller như người chơi thật | FuzzInvariantTests.cpp |
| `LOGIC-FUZZ 120 lượt chơi từ tầng 8 với bộ bài mạnh: trận Boss 2 pha dưới bot ngẫu nhiên và bot phá rối` | Ngẫu nhiên và phá rối, bắt đầu từ tầng 8 | FuzzInvariantTests.cpp |
| `LOGIC-FUZZ save.json bị sửa ngẫu nhiên 250 kiểu: hoặc bị coi là hỏng (Tiếp tục tắt) hoặc nạp ra một hành trình hợp lệ - không bao giờ crash` | Sửa ngẫu nhiên nội dung tệp lưu | FuzzInvariantTests.cpp |

### 9.2. Tính tất định, lưu và nạp

| Tính chất | Ca kiểm thử | Tệp |
|---|---|---|
| Cùng seed và cùng hành động thì nhật ký sự kiện giống hệt | `LOGIC-DET cùng seed + cùng chuỗi hành động => nhật ký sự kiện giống hệt nhau` | FuzzInvariantTests.cpp |
| Nhật ký thật sự phụ thuộc seed | `LOGIC-DET seed khác nhau => trận đấu và phần thưởng khác nhau (nhật ký thật sự phụ thuộc seed)` | FuzzInvariantTests.cpp |
| Cùng seed và cùng tầng thì cùng quái, thưởng, cửa hàng, rương; mở lại màn thưởng không đổi kết quả | `LOGIC-DET cùng seed và cùng tầng => cùng quái - cùng thưởng - cùng cửa hàng - cùng rương dù mở lại bao nhiêu lần` | FuzzInvariantTests.cpp |
| Thoát và Tiếp tục ở mọi lần chuyển màn cho đúng trạng thái và đúng tương lai | `LOGIC-SAVE thoát và Tiếp tục ở MỌI lần chuyển màn cho ra đúng trạng thái và đúng tương lai của lượt chơi liền mạch`; `LOGIC-SAVE cùng phép thử trên tệp save.json thật: ghi - đọc - tiếp tục ở mỗi lần chuyển màn` | FuzzInvariantTests.cpp |
| Bình thuốc qua lưu / nạp | `LOGIC-SAVE bình thuốc qua lưu / nạp: không mất - không nhân đôi - ở lại đúng ô dù có ô trống ở giữa` | FuzzInvariantTests.cpp |

### 9.3. Ý định của quái khớp sát thương thật

Con số hiện trên ý định của quái (`CombatEngine::previewIntentDamage`) là thứ người chơi dựa vào để quyết định thủ hay công, nên nó phải bằng đúng lượng sát thương sẽ nhận.

| Tính chất | Ca kiểm thử | Tệp |
|---|---|---|
| Ý định đã báo bằng sát thương thực nhận, kể cả ở lượt Vulnerable của người chơi sắp hết | `LOGIC-INTENT ý định hiển thị trước lượt quái bằng đúng sát thương thực nhận - kể cả lượt Vulnerable của người chơi sắp hết` | FuzzInvariantTests.cpp |
| Cùng tính chất trên mọi màn chiến đấu, 25 seed mỗi màn, bot ngẫu nhiên | `LOGIC-INTENT mọi màn chiến đấu x 25 seed x bot ngẫu nhiên: tổng ý định tấn công đã báo = máu thực mất sau Giáp` | FuzzInvariantTests.cpp |

### 9.4. Giá trị biên

| Biên | Ca kiểm thử | Tệp |
|---|---|---|
| Công thức sát thương: Strength × Weak × Vulnerable × Giáp (3300 tổ hợp) | `LOGIC-BOUNDARY công thức sát thương: (gốc + Strength) x Weak 0.75 x Vulnerable 1.5 - làm tròn xuống MỘT lần - Giáp trừ trước Máu`; `LOGIC-BOUNDARY công thức sát thương trong trận thật: Weak của người chơi - Strength từ bình thuốc - Vulnerable trên quái` | BoundaryTests.cpp |
| Giáp nhỏ hơn, bằng, lớn hơn đòn đánh | `LOGIC-BOUNDARY Giáp của quái hấp thụ trước: đòn nhỏ hơn - bằng - lớn hơn lượng Giáp` | BoundaryTests.cpp |
| Sát thương bằng đúng HP | `LOGIC-BOUNDARY đòn chí mạng vừa đủ: sát thương bằng đúng HP thì chết - kém 1 thì còn 1 HP`; `LOGIC-BOUNDARY tự mất máu đến 0 bằng chính lá bài của mình (Offering) là thua ngay` | BoundaryTests.cpp |
| Hồi máu chạm trần MaxHP | `LOGIC-BOUNDARY hồi máu không bao giờ vượt MaxHP: Bình Máu - Máu Quỷ - Lọ Máu - Hút Máu` | BoundaryTests.cpp |
| Nghỉ ngơi 30% với MaxHP lẻ | `LOGIC-BOUNDARY Nghỉ ngơi 30% với MaxHP lẻ: làm tròn xuống và không vượt MaxHP` | BoundaryTests.cpp |
| Vàng vừa đủ; Vàng thưởng ở hai đầu khoảng | `LOGIC-BOUNDARY Vàng vừa đủ: đúng bằng giá thì mua được và còn 0 - thiếu 1 thì bị từ chối`; `LOGIC-BOUNDARY Vàng thưởng luôn nằm trong khoảng cấu hình và chạm cả hai đầu mút` | BoundaryTests.cpp |
| Boss ở 76 / 75 / 74 HP | `LOGIC-BOUNDARY ngưỡng chuyển pha của Boss: 76 HP chưa đổi - 75 HP đổi - 74 HP đổi - chỉ một lần`; `LOGIC-BOUNDARY Boss tụt sâu dưới ngưỡng trong một lượt: chuyển pha đúng một lần ở lượt của Boss - không phải lúc trúng đòn` | BoundaryTests.cpp |
| Tay bài đúng 10 lá | `LOGIC-BOUNDARY tay bài đúng 10 lá: rút dừng ở giới hạn - lá chưa rút ở lại DrawPile - không lá nào biến mất` | BoundaryTests.cpp |
| Bộ bài ít hơn 5 lá; mọi lá bị Exhaust | `LOGIC-BOUNDARY bộ bài ít hơn 5 lá: rút được bao nhiêu hay bấy nhiêu - mỗi lượt xào lại - không treo`; `LOGIC-BOUNDARY toàn bộ bài bị Exhaust: tay rỗng - vẫn kết thúc lượt được - không chia cho 0 - không treo` | BoundaryTests.cpp |
| Năng lượng vừa đủ | `LOGIC-BOUNDARY năng lượng vừa đủ: Cost bằng Energy thì đánh được và còn 0 - lá 0 Energy vẫn đánh được` | BoundaryTests.cpp |
| Hết Relic để phát; túi thuốc đầy; bộ bài ở mức tối thiểu | `LOGIC-BOUNDARY hết hàng để phát: đã có mọi Relic thì Elite - cửa hàng - rương vẫn chạy và không phát trùng`; `LOGIC-BOUNDARY túi thuốc đầy 3/3: mua thêm bị từ chối - không mất Vàng - món hàng vẫn còn`; `LOGIC-BOUNDARY xóa bài ở giới hạn bộ bài tối thiểu: 5 lá thì từ chối - 6 lá thì còn 5` | BoundaryTests.cpp |

### 9.5. Thao tác lặp và chỉ số sai

| Tình huống | Ca kiểm thử | Tệp |
|---|---|---|
| Nhận thưởng hai lần | `LOGIC-ROBUST nhận thưởng hai lần (bấm Tiếp tục 2 lần trong cùng khung hình): chỉ phát thưởng và qua màn một lần` | BoundaryTests.cpp |
| Bấm Tiếp tục / Rời cửa hàng hai lần | `LOGIC-ROBUST bấm Tiếp tục / Rời cửa hàng hai lần: màn chỉ tiến đúng 1 bậc và không có ngoại lệ` | BoundaryTests.cpp |
| Nghỉ hai lần; mua món đã bán; dùng ô thuốc trống | `UC07-2 chỉ được chọn 1 hành động: …`; `UC08-2..3 Cửa hàng: …`; `UC04-E1 ô hành trang trống: …` | UseCaseTests.cpp |
| Thao tác sau khi trận đã kết thúc | `LOGIC-ROBUST trận đã kết thúc: màn trận đấu chỉ báo kết quả một lần - bỏ qua mọi thao tác đến sau`; các ca `LOGIC-FUZZ …` | BoundaryTests.cpp, FuzzInvariantTests.cpp |
| Bắt đầu trận hai lần; ghi nhận thắng hai lần | `LOGIC-ROBUST bắt đầu trận hai lần - ghi nhận thắng hai lần - hoàn thành màn khi chưa thắng: bị chặn và không làm hỏng trạng thái` | BoundaryTests.cpp |
| Chỉ số ngoài phạm vi ở mọi màn hình | `LOGIC-ROBUST chỉ số ngoài phạm vi ở mọi màn hình: bị từ chối êm - không ngoại lệ - không đổi trạng thái`; `UC03 mục tiêu hoặc vị trí bài không hợp lệ: …` | BoundaryTests.cpp, UseCaseTests.cpp |

## 10. Các quyết định đã chốt và ca kiểm chứng

Đặc tả có vài điểm mâu thuẫn hoặc bỏ ngỏ; cách xử lý đã được duyệt (README, mục 9) và được các ca sau giữ cố định.

| Quyết định | Ca kiểm thử |
|---|---|
| Boss sang pha 2 khi HP ≤ 75, +4 Strength, đòn gốc 20 nên mỗi đòn 24 | `S4.2-M10 Chúa Tể Hắc Ám pha 2: …`; `LOGIC-BOUNDARY ngưỡng chuyển pha của Boss: …` |
| Cultist buff rồi đánh 7, 9, 11 | `S4.2-M2 Cultist: …` |
| Cửa hàng: 5 thẻ + 2 bình thuốc + 2 Relic + xóa bài | `S4.2-M7 Thương nhân: …` |
| Kho báu: 1 Relic khởi đầu ngẫu nhiên (đã lộ diện) hoặc 50 Vàng | `S4.2-M3 Rương Kho Báu Cổ: …` |
| Lượt chơi bắt đầu với 1 Bình Máu, 3 ô thuốc | `S5.1-01 Player Hiệp Sĩ Thép: …` |
| Xóa tệp lưu khi thắng Boss và khi thua | `UC06 thắng Boss: …`; `UC06-2 thua trận: …`; các ca `LOGIC-FUZZ …` |
| Weak ×0,75 chiều gây ra, Vulnerable ×1,5 chiều nhận vào, làm tròn xuống một lần | `LOGIC-BOUNDARY công thức sát thương: …` |
| Trạng thái giảm lượt vào cuối lượt của chính chủ thể | `UC05-1..2 …`; `UC05-2 …`; `S4.2-M8 …` |

## 11. Ma trận kỹ thuật kiểm thử theo thành viên

Mỗi dòng là một luật, mỗi luật được kiểm bằng kỹ thuật ghi ở cột 2. TV1 là phần logic lõi và AI, TV2 là phần dữ liệu, màn chơi và giao diện (phân công ở `docs/BAO-CAO.md` mục 14).

- **EP** (phân lớp tương đương): chia đầu vào thành các nhóm xử lý giống nhau, mỗi nhóm thử một đại diện.
- **BVA** (giá trị biên): thử ngay tại biên và sát hai bên.
- **State** (chuyển trạng thái, kể cả trạng thái cấm).
- **Ngoại lệ**: đầu vào sai, tệp hỏng, thao tác lặp.

### 11.1. Phần của TV1

| Luật | Kỹ thuật | Các lớp / giá trị thử | Ca kiểm thử |
|---|---|---|---|
| Giáp chặn trước HP | EP, BVA | Đòn nhỏ hơn, bằng, lớn hơn Giáp | `TakeDamage_BlockFirst`; `TakeDamage_BlockFullyAbsorbs`; `LOGIC-BOUNDARY Giáp của quái hấp thụ trước` |
| HP không xuống dưới 0 | BVA | Sát thương = HP − 1, = HP, > HP | `TakeDamage_HpFloorsAtZero_KilledFlag`; `LOGIC-BOUNDARY đòn chí mạng vừa đủ` |
| Công thức sát thương | EP | Có / không Sức mạnh, Yếu, Dễ tổn thương; số âm | `Damage_StrengthAdds`; `Damage_WeakFloors`; `Damage_VulnerableMultiplies`; `Damage_NegativeClampedToZero` |
| Boss chuyển pha | BVA, State | 76 / 75 / 74 HP; Boss đã chết | `Phased_NoSwitchAt76`; `Phased_SwitchesAtThresholdInclusive`; `Phased_DeadBossNoSwitch` |
| Tay bài tối đa 10 | BVA | 8 + 3 lá; đúng 10 lá | `Draw_StopsAtHandLimit10_CardStaysInDraw`; `LOGIC-BOUNDARY tay bài đúng 10 lá` |
| Rút khi chồng rút cạn | EP | Còn bài bỏ; cả hai chồng đều rỗng | `Draw_ReshufflesDiscardWhenEmpty_FlagSet`; `Draw_BothEmpty_ReturnsFewer` |
| Lệnh ngoài lượt người chơi | State (cấm) | Lượt quái, trận đã xong | `PlayCard_DuringEnemyOrOver_Rejected` |
| Bắt đầu trận hai lần; trận không có quái | Ngoại lệ | Ném ngoại lệ | `StartBattleTwice_Throws`; `Engine_RejectsNoEnemies` |
| Lệnh chuyển đúng yêu cầu cho state | EP, có stub | Đánh bài, dùng thuốc, kết thúc lượt | `ISO-TV1 PlayCardCommand hands`; `ISO-TV1 UsePotionCommand and EndTurnCommand` |
| Engine báo HUD đúng và đủ | BVA, Ngoại lệ, có mock | HP về đúng 0; chỉ số bài 5 khi tay có 0..4 | `ISO-TV1 a HUD that only listens`; `ISO-TV1 a rejected command` |

### 11.2. Phần của TV2

| Luật | Kỹ thuật | Các lớp / giá trị thử | Ca kiểm thử |
|---|---|---|---|
| Đủ năng lượng mới đánh được | BVA, có mock | Giá = năng lượng; giá = năng lượng + 1 | `ISO-TV2 PlayCard energy boundary` |
| Chọn mục tiêu | EP, Ngoại lệ, có mock | Quái sống, đã chết, chỉ số sai, chưa chọn | `ISO-TV2 PlayCard on a dead, missing or unchosen enemy` |
| Yêu cầu khi không phải lượt mình | State (cấm), có mock | EnemyTurn, Victory, Defeat × 3 loại yêu cầu | `ISO-TV2 forbidden states` |
| Lượt quái dừng khi trận kết thúc | State, có mock | Quái 1 kết thúc trận thì quái 2 không đánh | `ISO-TV2 EnemyTurnState: once the battle ends` |
| Chỉ vào được tầng hiện tại | EP, State (cấm) | Tầng khóa, đã qua, hiện tại | `Map_EnterLockedOrCompletedRejected`; `Map_OnlyCurrentStageAvailable` |
| Mua hàng | BVA | Vàng = giá; Vàng = giá − 1 | `Shop_ExactGoldIsEnough`; `LOGIC-BOUNDARY Vàng vừa đủ` |
| Nghỉ ngơi 30% | BVA | Đầy máu; gần đầy máu; MaxHP lẻ | `Rest_AtFullHpAllowedAndHealsZero`; `Rest_CappedAtMaxHp`; `LOGIC-BOUNDARY Nghỉ ngơi 30% với MaxHP lẻ` |
| Thả bài trúng quái | BVA | Đúng bốn mép của khung quái | `BattleInputController hit-test boundary` |
| Tệp lưu hỏng | EP, Ngoại lệ | Không phải JSON, thiếu trường, sai phiên bản, HP > MaxHP, Vàng âm, tầng ngoài 1..10 | `Load_InvalidJson_Corrupt`; `Load_MissingField_Corrupt`; `Load_WrongVersion_Corrupt`; `Load_HpAboveMax_Corrupt`; `Load_NegativeGold_Corrupt`; `Load_StageOutOfRange_Corrupt` |
| Bấm hai lần trong một khung hình | Ngoại lệ, State | Chỉ qua một tầng | `ShopController leave twice completes only the shop stage`; `RewardController confirm twice` |

### 11.3. Test độc lập với phần của người kia

| Nhóm | Bản giả | Thay cho phần của | Lệnh chạy |
|---|---|---|---|
| `ISO-TV1` (4 ca) | `StubBattleState` | TV2: `PlayerTurnState`, `EnemyTurnState` | `game_tests.exe -tc="ISO-TV1*"` |
| | `MockHud` | TV2: `BattleHUDView` | |
| `ISO-TV2` (9 ca) | `FakeBattleStateHost` + `FakeCombatContext` | TV1: `CombatEngine` | `game_tests.exe -tc="ISO-TV2*"` |
| | `StubEnemyAI` | TV1: các lớp AI | |
| | `SpyEffect` | TV1: các hiệu ứng bài | |

Tệp: `tests/core/CommandAndHudIsolationTests.cpp`, `tests/run/BattleStateIsolationTests.cpp`. Bố cục mỗi ca theo Arrange – Act – Assert, không cần Scene.

Hai giới hạn cần biết khi trả lời câu hỏi:

- `CombatEngine` sở hữu bốn state theo quan hệ hợp thành, nên hai ca dùng `MockHud` vẫn chạy qua state thật; chỉ HUD là giả. Hai ca dùng `StubBattleState` thì không chạm tới state thật.
- Các ca `ISO-TV2` vẫn dùng `Player`, `Enemy`, `Card`, `DeckManager` thật, vì đó là đối tượng dữ liệu cụ thể, không có interface để thay.

### 11.4. Test tích hợp TV1 ↔ TV2

| Tương tác | Ca kiểm thử |
|---|---|
| Chuột (TV2) → engine (TV1) → HP quái | `BattleInputController drop on enemy plays card` |
| Engine (TV1) → sự kiện → HUD (TV2) | `BattleHUDView queues animations for engine events and detaches` |
| Dữ liệu JSON (TV2) → Boss đổi pha (TV1) | `Engine_BossPhaseTwo_RealData_StrengthOnceIntentReplacedEventsRaised` |
| Thắng trận (TV1) → ghi nhận, mở màn kết quả (TV2) | `BattleController victory waits for animations, then records it and opens Result` |
| Chơi, thoát giữa chừng, nạp lại, chơi tiếp | `FullRun_ContinueMidRunRestoresExactState`; `Save_RoundTripRestoresEverything` |

### 11.5. Bug log và test hồi quy

Mô tả đầy đủ ở `docs/BAO-CAO.md` mục 12.1. Cột "Phần của" xếp theo mô-đun chứa lỗi.

| Lỗi | Phần của | Test hồi quy |
|---|---|---|
| 1. Qua tầng hai lần trong một khung hình | TV2 | `ShopController leave twice completes only the shop stage` |
| 2. Hiệu ứng vào pha 2 không có mục tiêu | TV1 | `Phased_OnEnterEffectAimedAtEnemyHitsThePlayer` |
| 3. Làm tròn số thực mất 1 sát thương | TV1 | `Damage_DataMultipliersDoNotLoseAPointToBinaryRounding` |
| 4. Di vật khởi đầu trùng nhau vẫn nạp được | TV2 | `Loader_RejectsDuplicateStartingRelic` |
| 5. Rương chỉ có lựa chọn Di vật | TV2 | `Loader_RejectsEventWithOnlyRelicOptions` |
| 6. Lưu / nạp làm dồn ô bình thuốc | TV2 | `Save_RoundTripKeepsPotionSlots` |
| 7. Ý định của quái báo sai sát thương | TV1 | `PreviewIntentDamage_IgnoresPlayerVulnerableOnItsLastStack` |

### 11.6. Tiêm lỗi và call stack xuyên phân hệ

- **Tiêm lỗi:** `python tools/fault_injection.py F5` phá một luật trong bản sao mã nguồn, build lại và cho thấy test nào đỏ. `--list` liệt kê 9 lỗi (4 của TV1, 5 của TV2). Kết quả lần chạy đủ: [FAULT-INJECTION.md](FAULT-INJECTION.md). Lần đầu build mất vài phút, nên hãy chạy trước buổi bảo vệ.
- **Call stack:** `gdb -batch -x tools/callstack.gdb --args build/debug/bin/game_tests.exe "-tc=BattleInputController drop on enemy plays card"`. Kết quả thật, rút gọn đường dẫn:

```
#0  Combatant::takeDamage               core/src/Combatant.cpp:23                          TV1
#1  CombatEngine::applyDamage           core/src/CombatEngine.cpp:224                      TV1
#2  CombatEngine::dealAttackDamage      core/src/CombatEngine.cpp:149                      TV1
#3  DamageEffect::execute               core/src/effects/DamageEffect.cpp:16               TV1
#4  Card::play                          core/src/Card.cpp:43                               TV1
#5  PlayerTurnState::handlePlayCard     core/src/states/PlayerTurnState.cpp:67             TV2
#6  PlayCardCommand::execute            core/include/game/core/Commands.h:17               TV1
#7  CombatEngine::execute               core/src/CombatEngine.cpp:103                      TV1
#8  BattleInputController::run          presentation/app/src/BattleInputController.cpp:131 TV2
#9  BattleInputController::playCard     presentation/app/src/BattleInputController.cpp:123 TV2
#10 BattleInputController::handleDrag   presentation/app/src/BattleInputController.cpp:79  TV2
#11 BattleInputController::handle       presentation/app/src/BattleInputController.cpp:24  TV2
```

- **Playtest chéo:** phiếu 16 ca ở [PLAYTEST-CHEO.md](PLAYTEST-CHEO.md), do hai thành viên tự chơi và điền.
