# Bảng ánh xạ OOP → mã nguồn

Tài liệu này chỉ ra **chỗ trong mã nguồn** thể hiện từng yêu cầu OOP của đặc tả (MI4090): 4 tính chất, 5 nguyên lý SOLID, các Design Pattern, 6 loại quan hệ UML (§7.2), 16 thực thể (§5), 18 lớp (§7.1) và bảng UC → Scene/Controller/Core (§6.4).

Quy ước:
- `đường/dẫn.h:N` là dòng khai báo trong repo (đã đối chiếu với mã hiện tại).
- Tệp thuộc tầng raylib (`presentation/raylib/…`) chỉ ghi đường dẫn, không ghi số dòng, vì tầng giao diện còn được chỉnh sửa.
- Tiền tố thư mục được viết gọn:
  - `core/` = `core/include/game/core/`
  - `core/src/` = `core/src/`
  - `infra/` = `infrastructure/include/game/infra/`
  - `infra/src/` = `infrastructure/src/`
  - `app/` = `presentation/app/include/game/app/`
  - `app/src/` = `presentation/app/src/`

Sơ đồ lớp tương ứng nằm trong `docs/uml/`. `class-diagram` là sơ đồ tổng quan 18 lớp; `core-combat`, `core-engine`, `run-infra` và `presentation` là các sơ đồ chi tiết. Các sơ đồ được sinh từ header thật bằng `python tools/gen_uml.py --render`.

---

## 1. Bốn tính chất OOP

| Tính chất | Lớp | Vị trí | Giải thích |
|---|---|---|---|
| **Đóng gói** (Encapsulation) | `Combatant` | `core/Combatant.h:51-56` (private `currentHp_`, `block_`, `statuses_`), `core/Combatant.h:30` `takeDamage` | HP/Giáp chỉ đổi qua phương thức; luật "trừ Giáp trước Máu" nằm trong `core/src/Combatant.cpp:22`, không lớp con nào sửa được. |
| | `Player` | `core/Player.h:22` `trySpendEnergy`, `:28` `trySpendGold`, `:53-58` (private) | Không đủ năng lượng/vàng thì trả `false` và không đổi gì; bộ bài, relic, potion là dữ liệu private. |
| | `StageNode` | `core/run/StageNode.h:26-27` | `markCompleted()` là private, chỉ `friend RunSession` gọi được, nên bất biến "nút trước nút hiện tại đều đã xong" luôn đúng. |
| | `ShopOffer` / `Shop` | `core/run/Shop.h:42-44` | `grantTo`/`precheck` là private (NVI + friend): giao diện giữ `const ShopOffer&` không thể tự cấp vật phẩm mà bỏ qua `Shop::buy`. |
| | `IEventOption` | `core/run/TreasureEvent.h:25-27` | `apply` private, chỉ `TreasureEvent::choose` chạy được, đảm bảo luật "chỉ nhận 1 lựa chọn". |
| | `DeckManager` | `core/DeckManager.h:27`, `:33`, `core/Player.h:35` | Chỉ giữ `const Card*`: trận đấu di chuyển và đánh bài (`Card::play` là `const`) nhưng không thể sửa bộ bài gốc (MasterDeck) của `Player`. |
| | `CombatEngine` | `core/CombatEngine.h:30` | Thực thi `ICombatContext`/`IBattleStateHost` **private**: giao diện người dùng không gọi được các thao tác nội bộ của trận. |
| | RAII (raylib) | `presentation/raylib/FontResource.h`, `SoundResource.h`, `RaylibWindow.h`, `AudioDevice.h` | Handle raylib được giấu trong lớp move-only, tự giải phóng trong destructor. |
| **Kế thừa** (Inheritance) | `Player`, `Enemy` : `Combatant` | `core/Player.h:16`, `core/Enemy.h:16` | Dùng chung HP/Giáp/trạng thái của lớp cha. |
| | `StrengthStatus`, `WeakStatus`, `VulnerableStatus` : `StatusEffect` | `core/statuses/StrengthStatus.h:8`, `WeakStatus.h:8`, `VulnerableStatus.h:8` | Mỗi trạng thái ghi đè hệ số sát thương của riêng nó. |
| | `CardOffer`, `PotionOffer`, `RelicOffer` : `ShopOffer` | `core/run/ShopOffers.h:12`, `:28`, `:45` | Mỗi loại hàng biết cách tự cấp cho người chơi. |
| | `GoldOption`, `RelicOption` : `IEventOption` | `core/run/TreasureEvent.h:30`, `:43` | Hai lựa chọn của rương kho báu. |
| | 11 scene : `UiScene` : `Scene` | `presentation/raylib/scenes/UiScene.h`, `app/Scene.h:10` | Mỗi màn hình là một lớp con, kể cả `ErrorScene` (màn lỗi nạp dữ liệu); tất cả dùng chung `res()` và `clicked()` (có tiếng bấm) của `UiScene`. |
| | `Button`, `Slider`, `CardWidget`, `CardGrid`, `OfferTile` : `Widget` | `presentation/raylib/widgets/Widget.h` | Phân cấp widget giao diện. |
| **Đa hình** (Polymorphism) | `Card::play` | `core/src/Card.cpp:42-44` | Gọi `effect->execute()` lần lượt trên mọi hiệu ứng, không có `switch`. |
| | `Enemy` → `IEnemyAI` | `core/src/Enemy.cpp:19-21` | Quái gọi `decideNextMove`/`executeMove` mà không biết đang dùng AI nào. |
| | `CombatEngine::execute` | `core/src/CombatEngine.cpp:102-104` | `command.execute(*current_)` gửi lệnh tới trạng thái hiện tại (double dispatch). |
| | `Combatant` hooks | `core/Combatant.h:39-41`, `core/StatusEffect.h:20-22` | Hệ số sát thương được gộp từ các `StatusEffect` qua hàm ảo. |
| | `Shop::buy` | `core/src/run/Shop.cpp:48` | Gọi `precheck`/`grantTo` ảo của từng `ShopOffer`, không phân nhánh theo `ItemKind`. |
| | `SceneManager` | `app/src/SceneManager.cpp:19-28` | `update`/`draw` gọi hàm ảo của `Scene` trên ngăn xếp. |
| **Trừu tượng** (Abstraction) | Lớp trừu tượng | `core/Combatant.h:49` (`onStartTurn() = 0`), `core/StatusEffect.h:18`, `core/run/Shop.h:31-34`, `app/Scene.h:20-22`, `presentation/raylib/widgets/Widget.h` | Không tạo đối tượng trực tiếp được. |
| | Interface | `core/ICardEffect.h:10`, `core/IEnemyAI.h:12`, `core/IBattleState.h:11`, `core/IBattleCommand.h:13`, `core/ICombatObserver.h:14`, `core/ICombatContext.h:16`, `core/IBattleStateHost.h:18`, `core/IRandom.h:6`, `core/run/IContentCatalog.h:15`, `core/run/IItemFactories.h:14,20,26`, `app/SceneNavigator.h:8`, `app/ISceneFactory.h:12`, `infra/save/ISaveRepository.h:28` | Biên core ↔ các tầng ngoài đi qua interface của core (xem dòng **D**). Trong tầng app, việc lưu lượt chơi đi qua `ISaveRepository`; phần còn lại của app dùng trực tiếp dịch vụ cụ thể của infra qua facade `GameServices` (lý do ở dòng **D**). |

## 2. Năm nguyên lý SOLID

| Nguyên lý | Lớp | Vị trí | Giải thích |
|---|---|---|---|
| **S**: Đơn nhiệm | `StageFlow` | `app/StageFlow.h:14`, `app/src/StageFlow.cpp:35` | Nơi duy nhất chuyển màn, Auto-Save, xóa save khi kết thúc và xử lý `SaveError`. |
| | `SaveManager` / `ContentDatabase` | `infra/save/SaveManager.h:17`, `infra/data/ContentDatabase.h:21` | Lưu/đọc `save.json` tách khỏi việc nạp dữ liệu nội dung. |
| | `DeckManager` | `core/DeckManager.h:27` | Chỉ di chuyển bài giữa các chồng và xáo Fisher–Yates. |
| | Input / Observer / vẽ | `app/BattleInputController.h:19`, `app/BattleHUDView.h:18`, `presentation/raylib/scenes/BattleHUDRenderer.h` | Ba trách nhiệm của màn chiến đấu nằm ở ba lớp riêng. |
| **O**: Mở/đóng | `EffectRegistry::add` | `infra/factories/EffectRegistry.h:70-78` | Hiệu ứng mới = 1 lớp con `ICardEffect` + 1 lệnh `add()`; không sửa `switch` nào. |
| | `AiRegistry::add` | `infra/factories/AiRegistry.h:62-69` | AI mới = 1 lớp `IEnemyAI` + 1 creator. |
| | `ShopOffer` | `core/run/Shop.h:19-25` | `Shop::buy` không phải sửa. Loại hàng mới = 1 lớp con + 1 giá trị `ItemKind` (nhóm hiển thị) + 1 dòng trong `ShopGenerator` + 1 `case` trong `styleOf` của `ShopScene`; thiếu `case` thì `-Werror=switch` báo lỗi lúc build, không lỗi lúc chạy. |
| | `IBattleCommand` | `core/IBattleCommand.h:8-12` | Lệnh mới ghép từ các handler sẵn có chỉ là một lớp con mới. Giới hạn được ghi rõ trong comment: lệnh cần một loại thao tác trạng thái mới thì phải thêm handler vào `IBattleState`. |
| **L**: Thay thế Liskov | `Combatant&` | `core/ICombatContext.h:21-26` | Mọi hiệu ứng nhận `Combatant&` và chạy đúng dù đó là `Player` hay `Enemy`. |
| | `IEnemyAI` | `core/ai/PhasedAI.h:14` | `PhasedAI` chứa hai `IEnemyAI` bất kỳ và chính nó cũng là một `IEnemyAI`. |
| | `Scene` | `app/SceneManager.h:46` | Ngăn xếp chỉ thao tác với `Scene`, bất kể lớp con nào. |
| **I**: Tách interface | `ICombatContext` / `IBattleStateHost` / API công khai | `core/ICombatContext.h:14-16`, `core/IBattleStateHost.h:16-18`, `core/CombatEngine.h:30-57` | Hiệu ứng, trạng thái và giao diện mỗi bên chỉ thấy phần nó cần. |
| | `ICombatObserver` | `core/ICombatObserver.h:12` | Hàm rỗng mặc định: observer chỉ ghi đè sự kiện nó cần. |
| | `SceneNavigator` | `app/SceneNavigator.h:7-8` | Scene/controller chỉ được push/pop/replace, không thấy toàn bộ `SceneManager`. |
| **D**: Đảo phụ thuộc | Core định nghĩa interface, tầng ngoài cài đặt | `core/run/IContentCatalog.h:15` ← `infra/data/ContentDatabase.h:21`; `core/run/IItemFactories.h:14` ← `infra/factories/ItemFactories.h:14`; `core/ICombatObserver.h:14` ← `app/BattleHUDView.h:18`; `app/ISceneFactory.h:12` ← `presentation/raylib/SceneLoader.h` | Phụ thuộc luôn hướng vào core; core không include tầng nào khác. |
| | `ISaveRepository` ← `SaveManager` | `infra/save/ISaveRepository.h:28` ← `infra/save/SaveManager.h:17`; dùng ở `app/StageFlow.h:33`, `app/AppServices.h:15` | `StageFlow` và `MainMenuController` chỉ biết cổng lưu trữ trừu tượng (`probe`/`save`/`load`/`erase`); `GameApp` tiêm `SaveManager` (file `save.json`). Kiểm thử thay bằng `FakeSaveRepository` trong bộ nhớ (`tests/app/AppTestSupport.h`), kể cả ca ghi lỗi. |
| | Không thêm interface | `infra/GameServices.h`, `infra/save/SettingsStore.h` | `GameServices` là facade chỉ đọc gồm dữ liệu đã nạp và các factory/service thuần, không có I/O, test dùng bản thật được. `SettingsStore` chỉ có một nơi dùng (`SettingsController`) và một cài đặt; một interface ở đây không đem lại khả năng thay thế nào. |
| | `ActiveRun::stageRandom` | `app/ActiveRun.h:22-24` | Trả về `core::IRandom` (abstraction), không trả lớp cụ thể. |

## 3. Design Pattern

| Pattern | Thành phần | Vị trí | Ghi chú |
|---|---|---|---|
| **Strategy** (1): hiệu ứng thẻ bài | `ICardEffect` + 9 lớp cài đặt; context là `Card`/`CardVersion`, `Relic`, `Potion`, `EnemyMove` | `core/ICardEffect.h:10`, `core/effects/DamageEffect.h:9`, `core/effects/BlockEffect.h:9`, `core/CardVersion.h:25`, `core/src/Card.cpp:42` | Một bộ hiệu ứng dùng chung cho bài, relic, potion và đòn quái. |
| **Strategy** (2): AI quái | `IEnemyAI` ← `SequenceAI`, `WeightedRandomAI`, `PhasedAI`; context `Enemy` | `core/IEnemyAI.h:12`, `core/ai/SequenceAI.h:11`, `core/ai/WeightedRandomAI.h:14`, `core/ai/PhasedAI.h:14`, `core/Enemy.h:30` | AI là dữ liệu (`enemies.json` `"ai": {"type": …}`), không có lớp con riêng cho từng quái. |
| **Strategy chọn strategy con theo pha** (giống State) | `PhasedAI` | `core/ai/PhasedAI.h:11-14`, `:27-28` | Là một `IEnemyAI`, sở hữu 2 `IEnemyAI` con và mỗi lời gọi chỉ chuyển cho **một** con theo pha hiện tại; tự sang pha 2 khi HP ≤ ngưỡng (Boss). Không phải Decorator (không bọc thêm hành vi quanh cùng lời gọi) và không phải Composite (không gọi mọi con). |
| **State** (trận đấu) | `IBattleState` ← `PlayerTurnState`, `EnemyTurnState`, `VictoryState`, `DefeatState`; context `CombatEngine` | `core/IBattleState.h:11`, `core/states/PlayerTurnState.h:14`, `core/CombatEngine.h:124-128`, `core/src/CombatEngine.cpp:242-270` | Engine không có `switch` theo pha khi xử lý lệnh; chuyển trạng thái được xếp hàng (`requestTransition`). |
| **State** (ứng dụng) | `Scene` + `SceneManager` (pushdown automaton) | `app/Scene.h:10`, `app/SceneManager.h:14-18` | Pause/DeckView/Settings là overlay; màn bên dưới bị "đóng băng". |
| **Observer** | Subject `CombatEngine` (`attach`/`detach`, `EventFanout`), observer `ICombatObserver` ← `app::BattleHUDView` | `core/CombatEngine.h:37-38`, `:61`, `core/ICombatObserver.h:14`, `app/BattleHUDView.h:18`, `app/src/BattleHUDView.cpp:14-24` | HUD đăng ký trong constructor và hủy đăng ký trong destructor (RAII). Chia việc **push/pull**: sự kiện cần phản hồi trực quan (sát thương, hồi máu, Giáp, trạng thái, banner lượt, Boss chuyển pha, quái chết, kết thúc trận, **xáo lại chồng bài** `app/src/BattleHUDView.cpp:95`) được đẩy vào hàng hoạt cảnh; năng lượng, bài trên tay và ý định quái được `BattleHUDRenderer` đọc thẳng từ engine mỗi khung hình (pull), nên HUD không ghi đè `onEnergyChanged`/`onHandChanged`/`onIntentChanged`/`onCommandRejected`. |
| **Command** | `IBattleCommand` ← `PlayCardCommand`, `UsePotionCommand`, `EndTurnCommand` | `core/IBattleCommand.h:13`, `core/Commands.h:11,25,39`, `core/CombatEngine.h:43` | Giao diện tạo lệnh và gửi qua `engine.execute(cmd)` (`app/BattleInputController.h:43`). |
| **Factory Method** | `ICardFactory`/`CardFactory`, `IRelicFactory`/`RelicFactory`, `IPotionFactory`/`PotionFactory` | `core/run/IItemFactories.h:14-29`, `infra/factories/ItemFactories.h:14,26,37`, `infra/src/factories/Factories.cpp:16` | Dựng `Card` cùng các `ICardEffect` từ `cards.json`. |
| | `IEffectCreator`, `IAiCreator`, `EnemyFactory`, `StageFactory`, `RunFactory` | `infra/factories/EffectRegistry.h:17`, `infra/factories/AiRegistry.h:41`, `infra/factories/EnemyFactory.h:18`, `infra/run/RunFactory.h:33,43` | Mỗi creator ứng với một chuỗi `"type"` trong JSON. |
| | `ISceneFactory` / `SceneLoader` | `app/ISceneFactory.h:12`, `presentation/raylib/SceneLoader.h` | Tên `SceneLoader` lấy theo đặc tả §6.4. |
| **Template Method** | `Combatant::startTurn` → hook `onStartTurn()` | `core/Combatant.h:45-49`, `core/src/Combatant.cpp:98-101` | Bước chung là xóa Giáp; `Player` ghi đè để hồi năng lượng (`core/Player.h:50`), `Enemy` để trống (`core/Enemy.h:26`). |
| | NVI trong `Shop::buy` | `core/run/Shop.h:43-44`, `core/src/run/Shop.cpp:48` | Thứ tự kiểm tra cố định; từng loại hàng cài `precheck`/`grantTo`. |
| **Facade** | `GameServices` | `infra/GameServices.h:19-22` | Gói toàn bộ dữ liệu, factory và service phía dữ liệu trong một đối tượng. |

## 4. Sáu loại quan hệ UML của đặc tả §7.2

| # | Quan hệ trong đặc tả | Mã nguồn | Vị trí | Ghi chú |
|---|---|---|---|---|
| 1 | Kế thừa: `Player`, `Enemy` → `Combatant` | `class Player final : public Combatant`, `class Enemy final : public Combatant` | `core/Player.h:16`, `core/Enemy.h:16` | Khớp đặc tả. |
| 2 | Thực thi: `DamageEffect`, `BlockEffect` → `ICardEffect` | `: public ICardEffect` | `core/effects/DamageEffect.h:9`, `core/effects/BlockEffect.h:9` | Khớp; còn 7 hiệu ứng khác cùng kiểu. |
| | Thực thi: `PlayerTurnState`, `EnemyTurnState` → `IBattleState` | `: public IBattleState` | `core/states/PlayerTurnState.h:14`, `core/states/EnemyTurnState.h:10` | Khớp; có thêm `VictoryState`, `DefeatState`. |
| 3 | Hợp thành: `Card` ◆ 1..* `ICardEffect` | `Card` ◆ `CardVersion` (`current_`, `upgraded_`) ◆ `vector<unique_ptr<ICardEffect>>` | `core/Card.h:40-41`, `core/CardVersion.h:25` | Khớp. `CardVersion` là bản thường/bản "+" của cùng một lá bài. |
| | Hợp thành: `CombatEngine` ◆ 1 `DeckManager` | `DeckManager deck_;` | `core/CombatEngine.h:121` | Khớp; engine còn sở hữu 4 trạng thái (`:124-127`). |
| 4 | Tụ hợp: `CombatEngine` ◇ `Player`, 1..* `Enemy` | `Player& player_;`, `std::vector<Enemy*> enemies_;` | `core/CombatEngine.h:118-119` | Khớp: engine chỉ mượn; `Player` thuộc `RunSession`, quái thuộc `app::BattleSession`. |
| | Tụ hợp: `RunSession` ◇ 10 `StageNode` | `std::vector<StageNode*> stages_;` | `core/run/RunSession.h:74` | Khớp; các nút thuộc `infra::RunBundle` (`infra/run/RunFactory.h:28`). |
| | Tụ hợp: `RunSession` ◇ 0..* `Card` | **Khác đặc tả**, xem §8 | `core/run/RunSession.h:73`, `core/Player.h:56` | Trong mã là hợp thành gián tiếp qua `Player`. |
| 5 | Liên kết: `Enemy` → `IEnemyAI` | **Khác đặc tả**: `std::unique_ptr<IEnemyAI> ai_;` (hợp thành) | `core/Enemy.h:30` | Xem §8. |
| | Liên kết: `CombatEngine` → `IBattleState` | `IBattleState* current_;` | `core/CombatEngine.h:128` | Khớp. |
| | Liên kết: `BattleHUDView` → `CombatEngine` | `core::CombatEngine& engine_;` + `attach(*this)` | `app/BattleHUDView.h:62`, `app/src/BattleHUDView.cpp:21` | Khớp; chiều phụ thuộc từ giao diện xuống core. |
| 6 | Phụ thuộc: `CardFactory` ⇢ `Card`, `DamageEffect`, `BlockEffect` | **Khác đặc tả (có chủ đích)**: `createCard` trả `unique_ptr<Card>`, dựng hiệu ứng qua `EffectRegistry` | `infra/factories/ItemFactories.h:19`, `infra/src/factories/Factories.cpp:10-21` | `CardFactory` chỉ phụ thuộc `ICardEffect` + `EffectRegistry`; xem §8 mục 7. |
| | Phụ thuộc: `SaveManager` ⇢ `RunSession` | `void save(const core::RunSession&) const;` | `infra/save/SaveManager.h:15-16`, `:24` | `RunSession` chỉ là tham số, không được lưu lại. |

## 5. Mười sáu thực thể của đặc tả §5

| # | Thực thể | Lớp | Dữ liệu |
|---|---|---|---|
| 1 | Player (Hiệp Sĩ Thép) | `core/Player.h:16` | `data/config.json` `player` (MaxHP 80, Energy 3, Gold 99, bộ bài 5 Strike + 4 Defend + 1 Bash) |
| 2 | Slime Nhỏ | `core/Enemy.h:16` + `SequenceAI` | `data/enemies.json:3` `slime_small` (30 HP; 6 sát thương / 5 Giáp luân phiên) |
| 3 | Cultist | `Enemy` + `SequenceAI` (opening + loop) | `data/enemies.json:8` `cultist` (40 HP; buff +2 Str, sau đó 5 + Str và +2 Str mỗi lượt) |
| 4 | Goblin Trinh Sát | `Enemy` + `WeightedRandomAI` | `data/enemies.json:13` `goblin_scout` (22 HP; 2×3 sát thương hoặc Weak); `data/stages.json` màn 4 có 2 con |
| 5 | Pháp Sư Độc Dược | `Enemy` + `SequenceAI` | `data/enemies.json:18` `poison_mage` (65 HP; Weak 2 + Vulnerable 2, đòn 8) |
| 6 | Hiệp Sĩ Hắc Ám | `Enemy` + `SequenceAI` | `data/enemies.json:23` `dark_knight` (Elite 75 HP; 12 sát thương / 12 Giáp) |
| 7 | Chúa Tể Hắc Ám | `Enemy` + `PhasedAI` | `data/enemies.json:28` `dark_lord` (Boss 150 HP; pha 1 đánh 14 / 15 Giáp; HP ≤ 75: +4 Str, đòn 20) |
| 8 | Card | `core/Card.h:15`, `core/CardVersion.h:12` | `data/cards.json` (21 lá: Basic/Common/Uncommon/Rare, chi phí 0–2) |
| 9 | Relic | `core/Relic.h:16` | `data/relics.json` (8 relic, gồm *Máu Quỷ* hồi 6 HP sau trận thắng, *Bùa Sức Mạnh* +1 Str đầu trận) |
| 10 | Potion | `core/Potion.h:17` | `data/potions.json` (6 loại, gồm *Bình Máu* +20 HP, *Bình Năng Lượng* +2 Energy) |
| 11 | Combatant | `core/Combatant.h:15` | |
| 12 | StatusEffect | `core/StatusEffect.h:12` + 3 lớp con trong `core/statuses/` | hệ số Weak/Vulnerable trong `config.json` `combat` |
| 13 | CombatEngine | `core/CombatEngine.h:30` | `turn_` (TurnCount), `current_` (CurrentState) |
| 14 | DeckManager | `core/DeckManager.h:27` | 4 chồng bài + `master_`, giới hạn tay 10, Fisher–Yates `core/src/DeckManager.cpp:79` |
| 15 | StageNode | `core/run/StageNode.h:11` | `data/stages.json` (10 nút) |
| 16 | RunSession | `core/run/RunSession.h:22` | dạng lưu: `core/run/RunSnapshot.h:43` → `save.json` |

## 6. Mười tám lớp/interface của đặc tả §7.1

| Lớp trong đặc tả | Cài đặt | Tầng |
|---|---|---|
| Combatant | `core/Combatant.h:15` | core |
| Player | `core/Player.h:16` | core |
| Enemy | `core/Enemy.h:16` | core |
| Card | `core/Card.h:15` | core |
| ICardEffect | `core/ICardEffect.h:10` | core |
| DamageEffect | `core/effects/DamageEffect.h:9` | core |
| BlockEffect | `core/effects/BlockEffect.h:9` | core |
| IEnemyAI | `core/IEnemyAI.h:12` | core |
| CombatEngine | `core/CombatEngine.h:30` | core |
| DeckManager | `core/DeckManager.h:27` | core |
| IBattleState | `core/IBattleState.h:11` | core (đặc tả xếp vào TV2; xem §8) |
| PlayerTurnState | `core/states/PlayerTurnState.h:14` | core |
| EnemyTurnState | `core/states/EnemyTurnState.h:10` | core |
| CardFactory | `infra/factories/ItemFactories.h:14` | infrastructure |
| SaveManager | `infra/save/SaveManager.h:17` | infrastructure |
| StageNode | `core/run/StageNode.h:11` | core (logic) + `infra/run/RunFactory.h:33` (dựng từ JSON) |
| RunSession | `core/run/RunSession.h:22` | core (logic) + `SaveManager` (tuần tự hóa) |
| BattleHUDView | `app/BattleHUDView.h:18` (Observer) + `presentation/raylib/scenes/BattleHUDRenderer.h` (vẽ) | presentation |

## 7. Bảng UC → Scene / Controller / Core (§6.4, theo mã đã cài)

| UC | Scene (`presentation/raylib/scenes/`) | Controller (`app/`) | Core |
|---|---|---|---|
| UC01 Khởi tạo & nạp | `MainMenuScene` | `MainMenuController.h:13` (`refresh` gọi `ISaveRepository::probe`; `newRun`; `continueRun` gọi `ISaveRepository::load`), `StageFlow::startRun` | `RunSession`, `infra::RunFactory::newRun/restore` (`infra/run/RunFactory.h:50,53`) |
| UC02 Bản đồ | `MapScene` | `MapController.h:15` (`select`), `SceneLoader` + `sceneForNode` (`app/SceneRouting.h:9`) | `StageNode::stateFor` (`core/run/StageNode.h:21`), `RunSession::canEnter` (`core/run/RunSession.h:36`) |
| UC03 Đánh bài | `BattleScene` | `BattleController.h:23`, `BattleInputController.h:19` (kéo-thả → `PlayCardCommand`), `BattleHUDView.h:18` | `CombatEngine::execute`, `PlayerTurnState::handlePlayCard` (`core/src/states/PlayerTurnState.cpp:50`), `DeckManager::draw` (xáo lại, `core/src/DeckManager.cpp:26`; HUD báo "Xáo lại chồng bài bỏ"), `Card`, `ICardEffect` |
| UC04 Dùng potion | `BattleScene` | `BattleInputController` → `UsePotionCommand` | `PlayerTurnState::handleUsePotion` (`core/src/states/PlayerTurnState.cpp:79`), `Player::takePotion` (`core/Player.h:45`), `Potion::use` |
| UC05 Kết thúc lượt & AI | `BattleScene` | nút / phím E → `EndTurnCommand` | `PlayerTurnState::endTurn` (`core/src/states/PlayerTurnState.cpp:95`), `EnemyTurnState::enter` (`core/src/states/EnemyTurnState.cpp:11`), `Enemy`, `IEnemyAI`, `PhasedAI` (extend chuyển pha) |
| UC06 Thắng/thua & thưởng | `BattleScene` → `ResultScene` | `RewardController.h:20`, `StageFlow::finishBattle/completeStage` | `VictoryState` (relic sau trận, `core/src/states/VictoryState.cpp:9`), `DefeatState`, `RewardService` (`core/run/RewardService.h:36`), `ScoreCalculator` (`core/run/ScoreCalculator.h:36`) |
| UC07 Trạm nghỉ | `RestSiteScene` | `RestSiteController.h:19`, `StageFlow` | `RestSiteVisit` (`core/run/RestSiteVisit.h:14`), `RunSession::upgradeCard` (`core/run/RunSession.h:51`) |
| UC08 Cửa hàng & kho báu | `ShopScene` / `EventScene` | `ShopController.h:15` / `EventController.h:17`, `StageFlow` | `Shop`, `ShopOffer`, `ShopGenerator` (`core/run/ShopGenerator.h:14`); `TreasureEvent`, `IEventOption`, `TreasureGenerator` (`core/run/TreasureGenerator.h:13`) |
| F1.1.2 Tạm dừng / xem bộ bài | `PauseScene`, `DeckViewScene` | `PauseController.h:11` | |
| F1.1.3 Cài đặt | `SettingsScene` | `SettingsController.h:12` | `infra::SettingsStore` (`infra/save/SettingsStore.h:25`) |

Auto-Save (`<<include>>` của UC06/07/08) chỉ chạy trong `StageFlow::completeStage` (`app/src/StageFlow.cpp:35-45`), sau khi `RunSession::completeCurrentStage` đánh dấu nút đã xong.

## 8. Điểm khác đặc tả và lý do

1. **`Enemy` → `IEnemyAI` là hợp thành, không phải liên kết.**
   - Mã: `std::unique_ptr<IEnemyAI> ai_` (`core/Enemy.h:30`).
   - AI có trạng thái riêng của từng con quái: nước đi đã lên kế hoạch, vị trí trong chuỗi, pha của Boss (`core/ai/PhasedAI.h:31`).
   - Hai con Goblin không được dùng chung một AI, nên AI sống và chết cùng con quái.
   - Chiều quan hệ vẫn là một chiều `Enemy → IEnemyAI`, đúng như đặc tả.
2. **`RunSession` → `Card` là hợp thành gián tiếp, không phải tụ hợp.**
   - `RunSession` sở hữu `Player` (`core/run/RunSession.h:73`); `Player` sở hữu các `Card` của MasterDeck (`core/Player.h:56`).
   - Lý do: `Player` là nguồn sự thật duy nhất cho HP, vàng và bộ bài.
   - Ý "tụ hợp" của đặc tả (bộ bài gồm các tham chiếu tới dữ liệu gốc tồn tại độc lập) ứng với dạng lưu:
     - `RunSnapshot` giữ danh sách `DeckEntry` (`core/run/RunSnapshot.h:10`, `:64`, tức "MasterDeckIds" của đặc tả).
     - Mỗi `DeckEntry` tham chiếu một `CardDefinition` theo id. `CardDefinition` thuộc catalog (`infra/data/ContentDatabase.h:50`) và tồn tại suốt chương trình, độc lập với lượt chơi.
3. **`IBattleState`, 4 trạng thái, `StageNode`, `RunSession` đặt ở tầng core.**
   - Đặc tả §7.1 xếp các lớp này cho TV2 (Infrastructure & Presentation).
   - Chúng là logic thuần, được `CombatEngine` và luật bản đồ dùng trực tiếp. Phần đọc/ghi JSON của chúng vẫn ở infrastructure (`RunFactory`, `StageFactory`, `SaveManager`).
4. **Thêm `VictoryState`, `DefeatState`** (`core/states/`), vì đặc tả §5.2 #13 và UC06 nêu 4 trạng thái nhưng §7.1 chỉ liệt kê 2.
5. **`BattleHUDView` tách làm hai.**
   - `app::BattleHUDView` là Observer: đăng ký với `CombatEngine` và không phụ thuộc raylib, nên kiểm thử được.
   - `ui::BattleHUDRenderer` chỉ vẽ.
   - Đặc tả mô tả một `MonoBehaviour` của Unity; dự án dùng C++ và raylib.
6. **Thêm `EventController`.** Đặc tả §6.4 gán Kho báu cho `ShopController`; dự án tách riêng theo SRP.
7. **`CardFactory` không phụ thuộc `DamageEffect`/`BlockEffect`** (có chủ đích, theo OCP).
   - `CardFactory` chỉ biết `ICardEffect` và `EffectRegistry` (`infra/src/factories/Factories.cpp:10-21`).
   - Lớp hiệu ứng cụ thể chỉ xuất hiện ở `EffectRegistry::withDefaults` (`infra/src/factories/EffectRegistry.cpp:49`), nên thêm hiệu ứng mới không phải sửa `CardFactory`.
   - Sơ đồ `docs/uml/class-diagram` vẽ đúng quan hệ này: `CardFactory ..> ICardEffect`.
