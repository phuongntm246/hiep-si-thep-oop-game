# Báo cáo đồ án Lập trình Hướng đối tượng (MI4090)

**Đề tài:** *Hiệp Sĩ Thép* — game thẻ bài vượt ải 10 tầng theo lượt (kiểu *Slay the Spire*), viết bằng C++17, giao diện raylib.

Cách đọc báo cáo này:

- Mỗi nhận định về thiết kế đều kèm vị trí trong mã nguồn dạng `đường/dẫn/tệp:dòng`. Bảng tra đầy đủ nằm ở [OOP-MAPPING.md](OOP-MAPPING.md).
- Các đoạn mã có dòng chữ nghiêng *Trích `tệp:dòng`* phía trên là sao chép nguyên văn từ tệp đó (chú thích trong mã là tiếng Anh, giữ nguyên).
- "Đặc tả" là tài liệu yêu cầu của môn học; ký hiệu §4.2, UC03… là số mục và mã Use Case trong đặc tả.
- Hướng dẫn chơi và bảng số liệu của mọi lá bài, quái, Di vật, bình thuốc nằm ở [HUONG-DAN-SU-DUNG.md](HUONG-DAN-SU-DUNG.md).

---

## Tóm tắt một trang

**Sản phẩm.** Một game thẻ bài chơi một người trên Windows. Người chơi leo 10 tầng: 6 trận đấu (trong đó 1 quái Tinh anh và 1 Trùm hai pha), 1 rương kho báu, 2 lửa trại, 1 cửa hàng. Game tự lưu sau mỗi tầng.

**Đáp ứng đặc tả.** Đủ 10 màn, 16 thực thể, 18 lớp/interface, 8 Use Case kể cả mọi luồng ngoại lệ. Từng yêu cầu được nối với các ca kiểm thử chứng minh nó trong [TEST-MATRIX.md](TEST-MATRIX.md).

**Cách tổ chức mã.** Mã chia làm các tầng, tầng ngoài gọi tầng trong, không có chiều ngược lại:

- *core*: luật chơi. Không đọc tệp, không vẽ.
- *infrastructure*: đọc dữ liệu JSON, tạo đối tượng, lưu và nạp tiến trình.
- *presentation*: màn hình. Nửa `app` quyết định "bấm thì xảy ra gì"; nửa `raylib` chỉ vẽ và đọc chuột, phím.

Nhờ cách chia này, luật chơi được kiểm thử tự động mà không cần mở cửa sổ game.

**Hướng đối tượng.**

- *Đóng gói:* máu, Giáp, Vàng chỉ đổi được qua phương thức, nên không thể âm hay bỏ qua luật.
- *Kế thừa:* người chơi và quái cùng kế thừa `Combatant`, dùng chung một công thức nhận sát thương.
- *Đa hình:* lá bài chạy danh sách hiệu ứng mà không cần biết từng hiệu ứng là gì.
- *Trừu tượng:* các tầng nói chuyện với nhau qua interface, nên thay được bản thật bằng bản giả khi kiểm thử.
- Dùng các mẫu thiết kế Strategy, State, Observer, Command, Factory Method, Template Method ở đúng chỗ cần (mục 7).

**Không có "luật ẩn".** Mọi con số (máu quái, sát thương lá bài, giá cửa hàng…) nằm trong 7 tệp JSON ở thư mục `data/`. Thêm lá bài hay con quái mới chỉ cần sửa JSON, không cần biên dịch lại.

**Chất lượng.** 409 ca kiểm thử với 192.321 phép kiểm, tất cả đạt, build không có cảnh báo. Trong đó có 141 ca nghiệm thu bám từng mục của đặc tả, và các bài "chơi ngẫu nhiên" với hàng chục nghìn lệnh để tìm lỗi mà người viết không nghĩ tới. Đợt rà soát cuối tìm và sửa 7 lỗi (mục 12.1).

**Chỗ đặc tả tự mâu thuẫn.** Có 13 điểm; mỗi điểm được ghi lại cùng quyết định và lý do ở mục 13. Ví dụ: Trùm pha 2 đánh 24 mỗi đòn (đòn gốc 20 + 4 Sức mạnh).

**Giới hạn chính.** Bản đồ là một đường thẳng, không rẽ nhánh; chỉ lưu giữa hai tầng; chỉ chạy trên Windows (mục 15).

## Thuật ngữ dùng trong báo cáo

| Thuật ngữ | Nghĩa trong báo cáo này |
|---|---|
| Lớp (class) | Bản thiết kế của một loại đối tượng: gồm dữ liệu và các việc nó làm được. |
| Interface | Một bản "hợp đồng": chỉ liệt kê các việc phải làm được, không nói làm thế nào. Trong C++ là lớp chỉ có hàm thuần ảo. |
| Lớp trừu tượng | Lớp có sẵn một phần hành vi nhưng còn chỗ để trống cho lớp con điền; không tạo đối tượng trực tiếp được. |
| Hàm ảo (`virtual`) | Hàm mà lớp con được viết lại; khi gọi, chương trình tự chọn bản của đúng lớp con. |
| `private` / `public` | Chỉ bên trong lớp dùng được / bên ngoài cũng dùng được. |
| Tầng (layer) | Một nhóm mã có cùng nhiệm vụ. Dự án có core, infrastructure, presentation. |
| Phụ thuộc | A phụ thuộc B nghĩa là mã của A có dùng tới B; sửa B có thể làm hỏng A. |
| Mẫu thiết kế (Design Pattern) | Một cách sắp xếp lớp đã có tên, dùng cho một loại vấn đề hay gặp. |
| Màn hình (Scene) | Một trạng thái của ứng dụng: menu, bản đồ, trận đấu… |
| Controller | Lớp quyết định điều gì xảy ra khi người chơi thao tác; không vẽ gì. |
| Ca kiểm thử (test case) | Một đoạn mã tự chạy một tình huống và so kết quả với đáp án. |
| Phép kiểm (assertion) | Một lần so sánh "kết quả phải bằng X" bên trong ca kiểm thử. |
| Bất biến (invariant) | Điều luôn phải đúng dù chơi kiểu gì, ví dụ máu không bao giờ âm. |
| Seed | Con số khởi đầu của bộ sinh ngẫu nhiên. Cùng seed thì cùng kết quả, nên lỗi tái hiện được. |
| JSON | Định dạng tệp văn bản để ghi dữ liệu, người đọc và sửa được. |
| Sức mạnh / Yếu / Dễ tổn thương | Ba trạng thái trong game (Strength / Weak / Vulnerable). |

---

## 1. Giới thiệu và mục tiêu

Người chơi điều khiển **Hiệp Sĩ Thép** leo 10 tầng. Mỗi tầng là một "nút": đánh quái bằng bộ bài, mở rương, nghỉ ở lửa trại, mua đồ ở cửa hàng, cuối cùng đấu Trùm *Chúa Tể Hắc Ám* có hai pha. Sau mỗi tầng game tự lưu để lần sau chơi tiếp.

Mục tiêu của đồ án theo đặc tả §3:

1. Vận dụng đúng 4 tính chất OOP: đóng gói, kế thừa, đa hình, trừu tượng.
2. Thiết kế mô hình lớp đầy đủ cho nghiệp vụ (16 thực thể, 18 lớp/interface, 8 Use Case).
3. Áp dụng SOLID và các mẫu thiết kế (Design Pattern) ở những chỗ thật sự cần.
4. Có giao diện người dùng và cơ chế lưu trữ an toàn.

Nhóm đặt thêm một mục tiêu kỹ thuật: **phần luật chơi phải chạy và kiểm thử được mà không cần mở cửa sổ game**. Mục tiêu này quyết định cách chia tầng ở mục 3.

Công cụ: C++17 (GCC), CMake + Ninja, raylib 6.2 (vẽ, âm thanh, nhập liệu), nlohmann/json 3.12.0 (đọc JSON), doctest 2.5.3 (kiểm thử).

## 2. Yêu cầu của đặc tả và cách đáp ứng

### 2.1. Mười màn chơi (§4)

Mười tầng và nội dung từng tầng nằm trong `data/stages.json`, không viết cứng trong C++. Sáu loại nút của §4.1 là sáu giá trị của `NodeType` (`core/include/game/core/run/NodeType.h`).

| Tầng | Loại nút | Nội dung | Màn hình |
|---|---|---|---|
| 1 | Quái thường | 1 Slime Nhỏ | `BattleScene` |
| 2 | Quái thường | 1 Cultist | `BattleScene` |
| 3 | Sự kiện / Kho báu | Rương Kho Báu Cổ | `EventScene` |
| 4 | Quái thường | 2 Goblin Trinh Sát | `BattleScene` |
| 5 | Trạm nghỉ | Lửa trại giữa chặng | `RestSiteScene` |
| 6 | Quái Tinh anh | Hiệp Sĩ Hắc Ám | `BattleScene` |
| 7 | Cửa hàng | Thương nhân | `ShopScene` |
| 8 | Quái thường (khó) | Pháp Sư Độc Dược | `BattleScene` |
| 9 | Trạm nghỉ | Lửa trại trước cổng Boss | `RestSiteScene` |
| 10 | Trùm cuối | Chúa Tể Hắc Ám (2 pha) | `BattleScene` |

Quy tắc chuyển màn và tự lưu (§4.3) được gom về một lớp duy nhất là `StageFlow` (mục 10).

### 2.2. Mười sáu thực thể (§5)

| # | Thực thể | Thể hiện trong mã | Dữ liệu |
|---|---|---|---|
| 1 | Player | `core/include/game/core/Player.h` | `data/config.json`, khóa `player` |
| 2–7 | 6 loại quái | một lớp `Enemy` (`core/include/game/core/Enemy.h`) + một chiến thuật `IEnemyAI` | `data/enemies.json` |
| 8 | Card | `Card`, `CardVersion` | `data/cards.json` |
| 9 | Relic | `core/include/game/core/Relic.h` | `data/relics.json` |
| 10 | Potion | `core/include/game/core/Potion.h` | `data/potions.json` |
| 11 | Combatant | `core/include/game/core/Combatant.h` (lớp trừu tượng) | |
| 12 | StatusEffect | `core/include/game/core/StatusEffect.h` + 3 lớp con trong `statuses/` | hệ số trong `config.json`, khóa `combat` |
| 13 | CombatEngine | `core/include/game/core/CombatEngine.h` | |
| 14 | DeckManager | `core/include/game/core/DeckManager.h` | |
| 15 | StageNode | `core/include/game/core/run/StageNode.h` | `data/stages.json` |
| 16 | RunSession | `core/include/game/core/run/RunSession.h` | dạng lưu `RunSnapshot` → `save.json` |

Điểm đáng chú ý: sáu loại quái **không** phải sáu lớp con. Chúng là sáu bản ghi dữ liệu, cùng dùng lớp `Enemy`, khác nhau ở chỉ số và chiến thuật AI gắn vào. Lý do ở mục 7 (Strategy).

### 2.3. Tám Use Case (§6)

| UC | Nội dung | Màn hình (tầng raylib) | Lớp điều phối (tầng app) | Lớp luật chơi (tầng core) |
|---|---|---|---|---|
| UC01 | Chơi mới / Tiếp tục | `MainMenuScene` | `MainMenuController`, `StageFlow::startRun` | `RunSession`; `infra::RunFactory`, `ISaveRepository` |
| UC02 | Bản đồ, vào màn | `MapScene` | `MapController`, `SceneLoader` | `StageNode::stateFor`, `RunSession::canEnter` |
| UC03 | Đánh bài (kéo-thả) | `BattleScene` | `BattleInputController` → `PlayCardCommand` | `CombatEngine`, `PlayerTurnState`, `DeckManager`, `Card`, `ICardEffect` |
| UC04 | Dùng bình thuốc | `BattleScene` | `BattleInputController` → `UsePotionCommand` | `PlayerTurnState::handleUsePotion`, `Potion` |
| UC05 | Kết thúc lượt, AI quái | `BattleScene` | `EndTurnCommand` | `EnemyTurnState`, `Enemy`, `IEnemyAI`, `PhasedAI` |
| UC06 | Thắng/thua, thưởng | `ResultScene` | `RewardController`, `StageFlow` | `VictoryState`, `DefeatState`, `RewardService`, `ScoreCalculator` |
| UC07 | Trạm nghỉ | `RestSiteScene` | `RestSiteController` | `RestSiteVisit`, `RunSession::upgradeCard` |
| UC08 | Cửa hàng, kho báu | `ShopScene`, `EventScene` | `ShopController`, `EventController` | `Shop`, `ShopOffer`, `TreasureEvent`, `IEventOption` |

Các luồng ngoại lệ của đặc tả đều do tầng core quyết định và trả về một mã kết quả, giao diện chỉ hiển thị:

- UC02, bấm nút bị khóa hoặc đã xong: `RunSession::canEnter` trả `Locked` / `AlreadyCompleted`.
- UC03, thiếu năng lượng hoặc sai lượt: `CommandResult::NotEnoughEnergy` / `NotPlayerTurn`, bài vẫn ở trên tay.
- UC03 «extend», chồng rút cạn: `DeckManager::draw` tự xáo chồng bỏ thành chồng rút mới (`core/src/DeckManager.cpp`).
- UC04, ô thuốc trống: `CommandResult::NoPotion`.
- UC05, người chơi chết giữa lượt quái: vòng lặp quái dừng ngay (`core/src/states/EnemyTurnState.cpp`).
- UC07, mọi lá đã nâng cấp: `RestSiteVisit::canSmith()` trả `false`, nút *Rèn bài* bị làm mờ.
- UC08, thiếu tiền: `ShopResult::NotEnoughGold`, hiện *"Không đủ Vàng"*, Vàng và bộ bài không đổi.

## 3. Kiến trúc ba tầng

```
presentation/raylib  (game::ui)    cửa sổ, vẽ, đọc chuột/phím  -> oop_game.exe
        │ phụ thuộc vào
        ▼
presentation/app     (game::app)   ngăn xếp màn hình, controller, hàng đợi hoạt cảnh (không dùng raylib)
        │
        ▼
infrastructure       (game::infra) đọc JSON, Factory, lưu/đọc save.json, settings.json
        │
        ▼
core                 (game::core)  luật chơi thuần C++: không JSON, không raylib, không đọc tệp
```

Đặc tả yêu cầu ba tầng Core / Infrastructure / Presentation. Tầng Presentation được chia làm hai nửa: nửa `app` chứa logic giao diện (đang ở màn nào, kéo-thả đang ở bước nào, hoạt cảnh nào đang chạy) và **không** gọi raylib; nửa `raylib` chỉ vẽ và đọc phím/chuột.

**Vì sao mũi tên chỉ đi một chiều (từ ngoài vào core)?**

- *Kiểm thử được.* Core không cần cửa sổ, không cần tệp, nên bộ test dựng một trận đấu trong bộ nhớ và kiểm tra từng con số. Nếu core gọi ngược ra hàm vẽ, mỗi test sẽ phải mở cửa sổ.
- *Thay giao diện mà không đụng luật.* Muốn đổi raylib sang thư viện khác chỉ phải viết lại `presentation/raylib`.
- *Lỗi không lan.* Sửa cách vẽ thanh máu không thể làm sai công thức sát thương, vì core không biết gì về tầng vẽ.

**Chiều phụ thuộc được ép bằng công cụ build, không chỉ bằng lời hứa:**

- `core/CMakeLists.txt`: thư viện `game_core` không link JSON hay raylib. Một dòng `#include <raylib.h>` trong core sẽ làm build lỗi.
- `infrastructure/CMakeLists.txt`: `nlohmann_json` được link `PRIVATE` vào `game_infra`, nên chỉ mã trong tầng này dùng được thư viện JSON.
- `presentation/CMakeLists.txt`: `game_app` link `game_infra`; chỉ `oop_game` (trong `presentation/raylib/CMakeLists.txt`) link raylib.
- `tests/CMakeLists.txt`: `game_tests` link `game_app`, không link raylib. Vì vậy mọi thứ từ tầng app trở xuống đều có test.

**Core cần dữ liệu từ JSON, vậy làm sao không phụ thuộc tầng đọc JSON?** Core tự khai báo các interface nó cần (`IContentCatalog`, `ICardFactory`, `IRelicFactory`, `IPotionFactory`, `ICombatObserver`, `IRandom`); tầng ngoài cài đặt chúng. Đây là nguyên lý đảo phụ thuộc (mục 6).

## 4. Thiết kế lớp (UML)

Các sơ đồ dưới đây được sinh tự động từ các tệp header thật bằng `python tools/gen_uml.py --render`, nên không lệch so với mã. Nguồn PlantUML (`.puml`) và bản `.svg` nằm cùng thư mục `docs/uml/`.

**Sơ đồ tổng quan — 18 lớp/interface của đặc tả §7.1:**

![Sơ đồ lớp tổng quan](uml/class-diagram.png)

**Chiến đấu: Combatant, Card, hiệu ứng, trạng thái, AI:**

![Sơ đồ core-combat](uml/core-combat.png)

**Bộ máy trận đấu: CombatEngine, 4 trạng thái, lệnh, observer:**

![Sơ đồ core-engine](uml/core-engine.png)

**Lượt chơi và hạ tầng: RunSession, StageNode, Shop, Factory, SaveManager:**

![Sơ đồ run-infra](uml/run-infra.png)

**Tầng trình bày: Scene, SceneManager, controller, BattleHUDView:**

![Sơ đồ presentation](uml/presentation.png)

Cách đọc nhanh sơ đồ tổng quan:

- `Combatant` là lớp cha trừu tượng; `Player` và `Enemy` kế thừa nó.
- `Card` chứa các `ICardEffect`; `Enemy` chứa một `IEnemyAI`.
- `CombatEngine` giữ một `DeckManager`, bốn trạng thái `IBattleState`, mượn `Player` và các `Enemy`.
- `BattleHUDView` (giao diện) đăng ký lắng nghe `CombatEngine` qua `ICombatObserver`.
- `CardFactory`, `SaveManager` ở tầng infrastructure, chỉ hướng mũi tên vào core.

## 5. Bốn tính chất hướng đối tượng

### 5.1. Đóng gói (Encapsulation)

*Nghĩa đơn giản:* dữ liệu của một đối tượng được giấu đi (`private`); bên ngoài chỉ đổi được nó qua các phương thức, và chính các phương thức đó giữ cho dữ liệu luôn hợp lệ.

**Ví dụ 1 — máu và giáp của `Combatant`.** Các trường đều là `private`:

*Trích `core/include/game/core/Combatant.h:52-57`*

```cpp
private:
    std::string name_;
    int maxHp_;
    int currentHp_;
    int block_ = 0;
    std::vector<std::unique_ptr<StatusEffect>> statuses_;  // composition
```

Cách duy nhất để gây sát thương là gọi `takeDamage`, nơi luật "trừ Giáp trước, rồi mới trừ Máu" được viết đúng một lần:

*Trích `core/src/Combatant.cpp:22-30`*

```cpp
DamageResult Combatant::takeDamage(int amount) {
    if (!isAlive()) return {0, 0, false};
    const int damage = std::max(0, amount);
    const int blocked = std::min(block_, damage);
    block_ -= blocked;
    const int hpLost = std::min(currentHp_, damage - blocked);
    currentHp_ -= hpLost;
    return {blocked, hpLost, currentHp_ == 0};
}
```

*Nếu không đóng gói:* để `currentHp_` là `public` thì bất kỳ hiệu ứng bài nào cũng viết được `target.currentHp_ -= 6`, bỏ qua Giáp, hoặc làm máu thành số âm. Lỗi sẽ nằm rải rác ở hàng chục chỗ thay vì một chỗ.

**Ví dụ 2 — tiêu Vàng trong `Player`.**

*Trích `core/include/game/core/Player.h:26-28`*

```cpp
int gold() const noexcept { return gold_; }
void addGold(int n);
bool trySpendGold(int n);  // false (and no change) if not enough
```

Không có hàm `setGold`. Muốn trừ tiền phải qua `trySpendGold`; thiếu tiền thì hàm trả `false` và không đổi gì. Nhờ vậy Vàng không bao giờ âm, và luồng "Không đủ Vàng" của UC08 không thể bị bỏ sót.

**Ví dụ 3 — chỉ `RunSession` được đánh dấu một nút là đã xong.**

*Trích `core/include/game/core/run/StageNode.h:23-27`*

```cpp
private:
    // Only RunSession may complete a node, so "every node before the current one is completed, none after" holds
    // even though the nodes are held non-const elsewhere.
    friend class RunSession;
    void markCompleted() noexcept { completed_ = true; }  // idempotent
```

*Nếu không đóng gói:* màn hình bản đồ có thể gọi `markCompleted()` cho tầng 10 và người chơi nhảy thẳng tới Trùm. Vì hàm này `private` và chỉ `RunSession` là `friend`, quy tắc "đi tuần tự từng tầng" của UC02 luôn đúng.

Các chỗ đóng gói khác: `CombatEngine` kế thừa `private` hai interface nội bộ nên giao diện không gọi được thao tác bên trong trận (`core/include/game/core/CombatEngine.h:30`); `DeckManager` chỉ giữ con trỏ `const Card*` nên một trận đấu không thể sửa bộ bài gốc của người chơi.

### 5.2. Kế thừa (Inheritance)

*Nghĩa đơn giản:* lớp con dùng lại dữ liệu và hành vi của lớp cha, chỉ viết thêm phần khác biệt.

**Ví dụ 1 — `Player` và `Enemy` kế thừa `Combatant`.**

*Trích `core/include/game/core/Player.h:16-18`*

```cpp
class Player final : public Combatant {
public:
    Player(std::string name, int maxHp, int currentHp, int maxEnergy, int gold, int potionSlots);
```

Cả hai dùng chung máu, giáp, danh sách trạng thái và công thức nhận sát thương của `Combatant`. `Player` thêm năng lượng, Vàng, bộ bài, Di vật, bình thuốc; `Enemy` thêm chiến thuật AI. Phần khác nhau khi bắt đầu lượt chỉ là một dòng:

*Trích `core/include/game/core/Player.h:50-51`*

```cpp
protected:
    void onStartTurn() override { refillEnergy(); }
```

*Trích `core/include/game/core/Enemy.h:25-26`*

```cpp
protected:
    void onStartTurn() override {}  // enemies only clear Block (done by the template method)
```

*Nếu không kế thừa:* công thức "Giáp trước Máu" phải chép hai lần cho người chơi và quái. Sửa một bên mà quên bên kia thì hai phe chịu sát thương theo hai luật khác nhau.

**Ví dụ 2 — ba trạng thái hiệu ứng kế thừa `StatusEffect`.**

*Trích `core/include/game/core/statuses/WeakStatus.h:8-13`*

```cpp
class WeakStatus final : public StatusEffect {
public:
    WeakStatus(int stacks, double multiplier);
    StatusType type() const override { return StatusType::Weak; }
    bool decaysAtEndOfTurn() const override { return true; }
    double outgoingMultiplier() const override { return multiplier_; }
```

Lớp cha lo việc đếm số tầng (stack) và giảm dần cuối lượt; mỗi lớp con chỉ ghi đè đúng hệ số của mình: *Yếu* đổi hệ số sát thương gây ra, *Dễ tổn thương* đổi hệ số sát thương nhận vào, *Sức mạnh* cộng thẳng vào sát thương.

Các cây kế thừa khác: `CardOffer` / `PotionOffer` / `RelicOffer` kế thừa `ShopOffer`; `GoldOption` / `RelicOption` cài đặt `IEventOption`; mọi màn hình kế thừa `UiScene`, lớp này kế thừa `app::Scene`; các nút, thanh trượt, ô lựa chọn kế thừa `Widget`; `HeroView` / `EnemyView` kế thừa `CombatantView` (mục 11.1).

### 5.3. Đa hình (Polymorphism)

*Nghĩa đơn giản:* cùng một lời gọi hàm, nhưng đối tượng thuộc lớp nào thì chạy phần cài đặt của lớp đó. Nhờ vậy mã gọi không cần `if`/`switch` theo kiểu.

**Ví dụ 1 — một lá bài chạy các hiệu ứng của nó.**

*Trích `core/src/Card.cpp:42-44`*

```cpp
void Card::play(Combatant& source, Combatant* target, ICombatContext& ctx) const {
    for (const auto& effect : current_.effects()) effect->execute(source, target, ctx);
}
```

`Card` không biết hiệu ứng là gây sát thương, cộng giáp hay rút bài. Nó chỉ gọi `execute`. Bash = sát thương + Dễ tổn thương; Iron Wave = giáp + sát thương; cả hai đi qua đúng ba dòng trên.

*Nếu không đa hình:* `Card::play` sẽ là một `switch (loại hiệu ứng)` dài. Mỗi hiệu ứng mới phải sửa `switch` đó, và cả các `switch` tương tự trong Di vật, bình thuốc, đòn của quái.

**Ví dụ 2 — cửa hàng bán ba loại hàng mà không hỏi "đây là loại gì".**

*Trích `core/src/run/Shop.cpp:53-58`*

```cpp
if (const ShopResult check = offer.precheck(player); check != ShopResult::Ok) return check;
if (player.gold() < offer.price()) return ShopResult::NotEnoughGold;

offer.grantTo(player);  // may throw before anything changed; paying afterwards cannot fail
player.trySpendGold(offer.price());
offer.sold_ = true;
```

`precheck` và `grantTo` là hàm ảo. Với thẻ bài, `grantTo` thêm bài vào bộ; với bình thuốc, `precheck` kiểm tra còn ô trống không; với Di vật, `grantTo` thêm Di vật. `Shop::buy` giữ nguyên dù có thêm loại hàng mới.

**Ví dụ 3 — bộ máy trận đấu chuyển lệnh cho trạng thái hiện tại.**

*Trích `core/src/CombatEngine.cpp:102-104`*

```cpp
CommandResult CombatEngine::execute(const IBattleCommand& command) {
    return finishCommand(current_ ? command.execute(*current_) : CommandResult::NotPlayerTurn);
}
```

Có hai lần đa hình ở đây: `command` có thể là đánh bài, dùng thuốc hay kết thúc lượt; `current_` có thể là lượt người chơi, lượt quái, thắng hay thua. Cùng một lệnh "đánh bài", gửi tới `PlayerTurnState` thì được thực hiện, gửi tới `EnemyTurnState` thì bị từ chối với `NotPlayerTurn`.

### 5.4. Trừu tượng (Abstraction)

*Nghĩa đơn giản:* chỉ nêu "làm được gì" (interface, lớp trừu tượng), giấu "làm thế nào". Bên dùng chỉ phụ thuộc vào bản mô tả đó.

**Ví dụ 1 — hợp đồng của mọi hiệu ứng.**

*Trích `core/include/game/core/ICardEffect.h:10-15`*

```cpp
class ICardEffect {
public:
    virtual ~ICardEffect() = default;
    virtual void execute(Combatant& source, Combatant* target, ICombatContext& ctx) const = 0;
    virtual void contributeToIntent(Intent& /*intent*/) const {}  // default: nothing to show
};
```

Chín lớp hiệu ứng cài đặt interface này (`core/include/game/core/effects/`). Hiệu ứng lại chỉ thấy trận đấu qua một interface hẹp khác là `ICombatContext` (gây sát thương, cộng giáp, rút bài…), không thấy toàn bộ `CombatEngine`.

**Ví dụ 2 — `Combatant` là lớp trừu tượng.**

*Trích `core/include/game/core/Combatant.h:48-50`*

```cpp
protected:
    Combatant(std::string name, int maxHp, int currentHp);  // 0 < currentHp <= maxHp
    virtual void onStartTurn() = 0;                          // hook that makes the class abstract
```

Constructor là `protected` và có một hàm thuần ảo, nên không thể tạo một "Combatant chung chung"; chỉ tạo được `Player` hoặc `Enemy`.

**Ví dụ 3 — cổng lưu trữ.**

*Trích `infrastructure/include/game/infra/save/ISaveRepository.h:28-36`*

```cpp
class ISaveRepository {
public:
    virtual ~ISaveRepository() = default;

    virtual SaveProbe probe() const = 0;                          // full validation; never throws for bad content
    virtual void save(const core::RunSession& session) const = 0;  // throws SaveError
    virtual std::optional<RunBundle> load(const RunFactory& runs) const = 0;  // nullopt unless probe() is Valid
    virtual void erase() const = 0;                               // throws SaveError; no-op if nothing is saved
};
```

Phần điều phối chuyển màn (`StageFlow`) chỉ biết bốn thao tác này. Khi chạy thật, phía sau là `SaveManager` ghi `save.json`. Khi kiểm thử, phía sau là một bản giả lưu trong bộ nhớ (`tests/app/AppTestSupport.h`), kể cả bản giả cố tình báo lỗi ghi.

*Nếu không trừu tượng:* test "ổ đĩa đầy thì game vẫn chạy tiếp" sẽ cần một ổ đĩa đầy thật.

## 6. Năm nguyên lý SOLID

| Nguyên lý | Nghĩa ngắn gọn | Thể hiện trong dự án |
|---|---|---|
| **S** — Đơn nhiệm | Mỗi lớp chỉ có một lý do để phải sửa. | `DeckManager` chỉ di chuyển bài giữa các chồng và xáo bài. `DamageCalculator` chỉ chứa công thức sát thương. `StageFlow` là nơi duy nhất chuyển màn và tự lưu. Màn chiến đấu tách ba việc cho ba lớp: `BattleInputController` (nhập liệu), `BattleHUDView` (nghe sự kiện), `BattleHUDRenderer` (vẽ). `SaveManager` (lưu lượt chơi) tách khỏi `ContentDatabase` (nạp nội dung). |
| **O** — Mở/đóng | Thêm tính năng bằng cách thêm mã mới, không sửa mã cũ. | Hiệu ứng mới = một lớp con `ICardEffect` + một dòng `registry.add(...)` trong `infrastructure/src/factories/EffectRegistry.cpp`. Kiểu AI mới tương tự với `AiRegistry`. Loại hàng mới = một lớp con `ShopOffer`; `Shop::buy` không đổi. Quái, bài, Di vật, bình thuốc mới chỉ cần sửa JSON. |
| **L** — Thay thế Liskov | Chỗ nào dùng lớp cha thì đặt lớp con vào vẫn đúng. | Mọi hiệu ứng nhận `Combatant&` và chạy đúng dù đó là `Player` hay `Enemy`: cùng lớp `DamageEffect` phục vụ cả bài của người chơi lẫn đòn của quái. `PhasedAI` nhận hai `IEnemyAI` bất kỳ. `SceneManager` chỉ làm việc với `Scene`. |
| **I** — Tách interface | Không ép bên dùng phụ thuộc vào hàm nó không cần. | `CombatEngine` có ba "mặt": `ICombatContext` cho hiệu ứng và AI, `IBattleStateHost` cho các trạng thái, và API công khai cho giao diện. `ICombatObserver` có sẵn thân hàm rỗng nên observer chỉ ghi đè sự kiện nó cần. `SceneNavigator` chỉ cho màn hình bốn thao tác điều hướng, không lộ cả `SceneManager`. |
| **D** — Đảo phụ thuộc | Phần luật chơi (cấp cao) không phụ thuộc chi tiết (tệp, JSON, màn hình); cả hai phụ thuộc interface. | Core khai báo `IContentCatalog`, `ICardFactory`, `ICombatObserver`, `IRandom`; infrastructure và presentation cài đặt. `StageFlow` nhận `ISaveRepository`, không nhận `SaveManager`. `SceneManager` nhận `ISceneFactory`; tầng raylib cài đặt bằng `SceneLoader`. `GameApp` nhận `IInputSource` (chuột/phím thật hoặc kịch bản). |

Nhóm cũng ghi rõ chỗ **không** thêm interface: `SettingsStore` chỉ có một nơi dùng và một cách cài đặt, nên tạo interface cho nó không mang lại khả năng thay thế nào (xem dòng "Không thêm interface" trong [OOP-MAPPING.md](OOP-MAPPING.md) §2).

## 7. Các mẫu thiết kế (Design Pattern)

### 7.1. Strategy — hiệu ứng thẻ bài và AI của quái

*Ý tưởng:* gói một "cách làm" vào một đối tượng, để đối tượng chủ có thể đổi cách làm mà không đổi mã của nó.

- **Hiệu ứng:** `ICardEffect` (`core/include/game/core/ICardEffect.h`) với 9 lớp cài đặt: sát thương, sát thương thuần, giáp, gán trạng thái, hồi máu, hút máu, mất máu, rút bài, nhận năng lượng. Đối tượng chủ là `Card`, và cùng bộ hiệu ứng này còn được `Relic`, `Potion` và đòn của quái (`EnemyMove`) dùng lại.
- **AI:** `IEnemyAI` (`core/include/game/core/IEnemyAI.h`) với ba lớp: `SequenceAI` (đánh theo chuỗi lặp, có thể có đòn mở đầu), `WeightedRandomAI` (chọn ngẫu nhiên có trọng số), `PhasedAI` (Trùm hai pha).

*Vì sao không viết sáu lớp con cho sáu loại quái?* Vì khi đó chỉ số và thứ tự đòn sẽ nằm trong C++, trái với yêu cầu "không có luật ẩn" (§5.3). Với Strategy, mỗi quái là một bản ghi JSON chọn một kiểu AI qua khóa `"ai": {"type": ...}`.

`PhasedAI` là một chiến thuật chứa hai chiến thuật con và mỗi lần chỉ giao việc cho đúng một trong hai:

*Trích `core/include/game/core/ai/PhasedAI.h:24-28`*

```cpp
IEnemyAI& current() noexcept { return phase_ == 1 ? *phase1_ : *phase2_; }
const IEnemyAI& current() const noexcept { return phase_ == 1 ? *phase1_ : *phase2_; }

std::unique_ptr<IEnemyAI> phase1_;  // composition
std::unique_ptr<IEnemyAI> phase2_;  // composition
```

### 7.2. State — các pha của trận đấu

*Ý tưởng:* mỗi trạng thái là một lớp; đối tượng chủ giữ "trạng thái hiện tại" và chuyển mọi yêu cầu cho nó.

*Trích `core/include/game/core/IBattleState.h:11-19`*

```cpp
class IBattleState {
public:
    virtual ~IBattleState() = default;
    virtual BattlePhase phase() const = 0;
    virtual void enter() = 0;
    virtual CommandResult handlePlayCard(const PlayCardCommand& cmd) = 0;
    virtual CommandResult handleUsePotion(const UsePotionCommand& cmd) = 0;
    virtual CommandResult endTurn() = 0;
};
```

Bốn trạng thái: `PlayerTurnState`, `EnemyTurnState`, `VictoryState`, `DefeatState` (`core/include/game/core/states/`). `CombatEngine` sở hữu cả bốn và giữ con trỏ `current_`. Luồng ngoại lệ "đang lượt quái thì không đánh bài được" của UC03 không cần `if` nào trong engine: `EnemyTurnState::handlePlayCard` đơn giản trả `NotPlayerTurn`.

Chuyển trạng thái được xếp hàng rồi mới thực hiện (`requestTransition` → `runTransitions`, `core/src/CombatEngine.cpp`), để một trạng thái không bị thay thế khi hàm của chính nó đang chạy dở.

State còn xuất hiện ở cấp ứng dụng: mỗi màn hình là một `Scene`, `SceneManager` giữ ngăn xếp các màn (mục 11).

### 7.3. Observer — giao diện nghe sự kiện của trận đấu

*Ý tưởng:* đối tượng phát sự kiện không biết ai đang nghe; ai quan tâm thì tự đăng ký.

*Trích `core/include/game/core/ICombatObserver.h:17-19`*

```cpp
virtual void onHpChanged(const Combatant& /*who*/, int /*oldHp*/, int /*newHp*/) {}
virtual void onBlockChanged(const Combatant& /*who*/, int /*newBlock*/) {}
virtual void onStatusesChanged(const Combatant& /*who*/) {}
```

`CombatEngine` là bên phát (`attach` / `detach`). `app::BattleHUDView` là bên nghe; nó đăng ký trong constructor và hủy đăng ký trong destructor (`presentation/app/src/BattleHUDView.cpp`), nên không thể quên hủy.

*Vì sao cần:* core không được gọi hàm vẽ (mục 3). Nhờ Observer, core chỉ "thông báo" máu vừa đổi; việc hiện số sát thương bay lên là chuyện của giao diện. Bộ test cũng dùng cơ chế này: một observer ghi lại thứ tự sự kiện để kiểm tra (`tests/support/RecordingObserver.h`).

### 7.4. Command — thao tác của người chơi là một đối tượng

*Trích `core/include/game/core/IBattleCommand.h:13-17`*

```cpp
class IBattleCommand {
public:
    virtual ~IBattleCommand() = default;
    virtual CommandResult execute(IBattleState& state) const = 0;
};
```

Ba lệnh: `PlayCardCommand`, `UsePotionCommand`, `EndTurnCommand` (`core/include/game/core/Commands.h`). Giao diện chỉ có **một** cửa vào trận đấu là `CombatEngine::execute(command)`. Người chơi thật (chuột, phím), bot tự chơi trong test và công cụ cân bằng đều đi qua đúng cửa này, nên không có đường tắt nào bỏ qua luật.

### 7.5. Factory Method — dựng đối tượng từ dữ liệu

- `CardFactory`, `RelicFactory`, `PotionFactory` (`infrastructure/include/game/infra/factories/ItemFactories.h`) cài đặt các interface `ICardFactory`, `IRelicFactory`, `IPotionFactory` do core khai báo. `EnemyFactory` dựng quái kèm AI.
- `EffectRegistry` ánh xạ chuỗi `"type"` trong JSON sang một "creator" biết tạo lớp hiệu ứng tương ứng:

*Trích `infrastructure/src/factories/EffectRegistry.cpp:52-54`*

```cpp
registry.add("damage", std::make_unique<MultiHitEffectCreator<DamageEffect>>());
registry.add("pureDamage", std::make_unique<MultiHitEffectCreator<PureDamageEffect>>());
registry.add("block", std::make_unique<TargetedEffectCreator<BlockEffect>>());
```

- `ISceneFactory` / `SceneLoader`: tạo màn hình theo `SceneId`.

*Vì sao cần:* nơi cần một lá bài (thưởng sau trận, cửa hàng, nạp save) chỉ nói "cho tôi lá có id `bash`", không cần biết lá đó gồm những hiệu ứng nào và đọc từ đâu.

### 7.6. Template Method — khung cố định, lớp con điền một bước

*Trích `core/src/Combatant.cpp:105-108`*

```cpp
void Combatant::startTurn() {
    clearBlock();
    onStartTurn();
}
```

`startTurn` không phải hàm ảo: bước "xóa Giáp cũ đầu lượt" là chung và lớp con không đổi được. Lớp con chỉ điền bước `onStartTurn()` (người chơi hồi năng lượng, quái không làm gì). `Shop::buy` dùng cùng ý tưởng: thứ tự kiểm tra cố định, từng loại hàng điền `precheck` / `grantTo`.

### 7.7. Các mẫu phụ

- **Facade:** `infra::GameServices` gom dữ liệu đã nạp cùng các factory và dịch vụ vào một đối tượng để tầng app nhận một tham số thay vì mười.
- **Registry:** `EffectRegistry`, `AiRegistry` (phục vụ nguyên lý mở/đóng).
- **RAII:** font, âm thanh, ảnh, cửa sổ raylib được bọc trong lớp tự giải phóng ở destructor (`presentation/raylib/FontResource.h`, `SoundResource.h`, `TextureResource.h`, `RaylibWindow.h`, `AudioDevice.h`). Nghĩa đơn giản: tài nguyên được trả lại đúng lúc đối tượng giữ nó bị hủy, không cần nhớ gọi hàm "đóng".
- **Strategy cho nguồn nhập liệu:** `IInputSource` với `RaylibInput` và `ScriptedInput` (mục 11.1).

## 8. Sáu loại quan hệ UML của đặc tả §7.2

| # | Loại quan hệ | Quan hệ trong đặc tả | Trong mã | Ai sở hữu, ai mượn |
|---|---|---|---|---|
| 1 | Kế thừa | `Player`, `Enemy` → `Combatant` | `class Player final : public Combatant` | — |
| 2 | Thực thi interface | `DamageEffect`, `BlockEffect` → `ICardEffect`; `PlayerTurnState`, `EnemyTurnState` → `IBattleState` | `: public ICardEffect`, `: public IBattleState` | — |
| 3 | Hợp thành (sống chết cùng nhau) | `Card` ◆ 1..* `ICardEffect` | `Card` chứa `CardVersion`, trong đó có `std::vector<std::unique_ptr<ICardEffect>> effects_` | Lá bài bị hủy thì hiệu ứng của nó bị hủy theo. |
| | | `CombatEngine` ◆ 1 `DeckManager` | thành viên `DeckManager deck_;` | Hết trận, các chồng bài của trận biến mất. |
| 4 | Tụ hợp (chỉ mượn) | `CombatEngine` ◇ `Player`, 1..* `Enemy` | `Player& player_;`, `std::vector<Enemy*> enemies_;` | `Player` thuộc `RunSession` và sống qua 10 tầng; quái thuộc `app::BattleSession`. |
| | | `RunSession` ◇ 10 `StageNode` | `std::vector<StageNode*> stages_;` | Các nút thuộc `infra::RunBundle`. |
| 5 | Liên kết | `CombatEngine` → `IBattleState` | `IBattleState* current_` | Con trỏ tới một trong bốn trạng thái. |
| | | `BattleHUDView` → `CombatEngine` | `core::CombatEngine& engine_;` + `attach(*this)` | Chiều từ giao diện xuống core. |
| 6 | Phụ thuộc (dùng tạm) | `SaveManager` ⇢ `RunSession` | `void save(const core::RunSession& session) const` | `RunSession` chỉ là tham số, không được giữ lại. |
| | | `CardFactory` ⇢ `Card` | `createCard` trả `std::unique_ptr<Card>` | Factory tạo ra rồi trao quyền sở hữu cho nơi gọi. |

Ba chỗ mã **cố ý khác** lời văn của đặc tả, kèm lý do:

1. **`Enemy` → `IEnemyAI` là hợp thành, không chỉ là liên kết.** Trong mã: `std::unique_ptr<IEnemyAI> ai_` (`core/include/game/core/Enemy.h:30`). AI có trạng thái riêng của từng con quái (đang ở bước nào của chuỗi đòn, Trùm đang ở pha mấy). Hai con Goblin ở tầng 4 không được dùng chung một AI, nên AI phải sinh ra và mất đi cùng con quái. Chiều quan hệ vẫn đúng như đặc tả: `Enemy` biết `IEnemyAI`, không có chiều ngược lại.
2. **`RunSession` → `Card` là hợp thành gián tiếp.** `RunSession` sở hữu `Player`, `Player` sở hữu các lá của bộ bài chính (`std::vector<std::unique_ptr<Card>> deck_`). Lý do: `Player` là nguồn sự thật duy nhất về máu, Vàng, bộ bài. Ý "tụ hợp" của đặc tả (bộ bài tham chiếu tới dữ liệu gốc tồn tại độc lập) vẫn có ở dạng lưu: `RunSnapshot` chỉ giữ danh sách id lá bài, còn định nghĩa lá bài nằm trong catalog và tồn tại suốt chương trình.
3. **`CardFactory` không phụ thuộc trực tiếp `DamageEffect` / `BlockEffect`.** Nó chỉ biết `ICardEffect` và `EffectRegistry`. Tên lớp hiệu ứng cụ thể chỉ xuất hiện ở một chỗ là `EffectRegistry::withDefaults`. Nhờ đó thêm hiệu ứng mới không phải sửa `CardFactory` (nguyên lý mở/đóng).

## 9. Thiết kế hướng dữ liệu (data-driven)

Mọi con số của luật chơi nằm trong thư mục `data/`. Mã C++ không chứa chỉ số của lá bài hay con quái nào.

| Tệp | Chứa gì |
|---|---|
| `data/config.json` | Chỉ số người chơi, bộ bài khởi đầu, số bài rút mỗi lượt, giới hạn tay bài, hệ số Yếu / Dễ tổn thương, bảng thưởng, giá cửa hàng, % hồi máu ở trạm nghỉ, công thức điểm. |
| `data/cards.json` | Các lá bài: loại, độ hiếm, kiểu mục tiêu, và hai phiên bản (thường, "+"), mỗi bản có chi phí, mô tả, danh sách hiệu ứng. |
| `data/enemies.json` | Các loại quái: máu, các đòn (mỗi đòn gồm hiệu ứng và ý định hiển thị), và cấu hình AI. |
| `data/relics.json` | Di vật: nhóm, thời điểm kích hoạt, hiệu ứng. |
| `data/potions.json` | Bình thuốc: độ hiếm, kiểu mục tiêu, hiệu ứng. |
| `data/stages.json` | Mười tầng: loại nút, quái, lựa chọn của rương, số hàng ở cửa hàng. |
| `data/settings.default.json` | Âm lượng, tốc độ hoạt ảnh mặc định và các tốc độ được phép. |

Trong `config.json`, khóa `_comment` ghi giá trị nào lấy từ đặc tả; mảng `_proposals` liệt kê các giá trị **nhóm tự đề xuất** vì đặc tả không nêu (số ô thuốc, bình thuốc khởi đầu, số bài rút, giới hạn tay, thưởng, giá, điểm).

**Thêm một lá bài mà không đụng tới C++.** Thêm một phần tử vào mảng `cards` của `data/cards.json`, ví dụ một lá 1 năng lượng gây 4 sát thương và cho 4 Giáp:

```json
{"id": "shield_bash", "title": "Shield Bash", "type": "Attack", "rarity": "common", "targeting": "singleEnemy",
 "base": {"cost": 1, "desc": "Nhận 4 Giáp. Gây 4 sát thương.",
          "effects": [{"type": "block", "value": 4, "target": "self"}, {"type": "damage", "value": 4}]},
 "upgraded": {"cost": 1, "desc": "Nhận 6 Giáp. Gây 6 sát thương.",
              "effects": [{"type": "block", "value": 6, "target": "self"}, {"type": "damage", "value": 6}]}}
```

Chạy lại game là lá này có thể xuất hiện ở phần thưởng và cửa hàng: nhóm bài để chọn thưởng được lập theo độ hiếm từ mọi lá không thuộc nhóm `basic` (`core/src/run/ContentPicker.cpp`).

**Thêm một con quái:** thêm một phần tử vào `data/enemies.json` (id, tên, `maxHp`, các đòn, `ai`), rồi ghi id đó vào mảng `enemies` của một tầng trong `data/stages.json`.

**Khi nào mới phải viết C++?** Chỉ khi cần một *loại* hiệu ứng hoặc *kiểu* AI chưa có: viết một lớp con và thêm một dòng đăng ký (mục 7.5).

**Dữ liệu sai thì sao?** Toàn bộ dữ liệu được kiểm tra lúc khởi động (`infrastructure/src/data/JsonContentParser.cpp`): thiếu trường bắt buộc, sai kiểu, id trùng, tham chiếu tới id không tồn tại, loại hiệu ứng / AI không có, chi phí ngoài khoảng cho phép, số thứ tự tầng không liên tục… Lỗi được báo bằng tiếng Việt kèm tên tệp và vị trí; game hiện màn hình báo lỗi thay vì sập (`presentation/raylib/GameApp.cpp`, `ErrorScene`).

**Công thức sát thương** là chỗ duy nhất ghép các con số lại, và chỉ làm tròn xuống một lần ở cuối:

*Trích `core/src/DamageCalculator.cpp:20-25`*

```cpp
int DamageCalculator::compute(int base, const Combatant* attacker, double incomingMultiplier) {
    double damage = std::max(0, base + (attacker ? attacker->flatDamageBonus() : 0));
    if (attacker) damage *= attacker->outgoingMultiplier();
    damage *= incomingMultiplier;
    return static_cast<int>(std::floor(damage + kRoundingSlack));
}
```

Đọc là: (sát thương gốc + Sức mạnh của bên đánh) × hệ số Yếu của bên đánh × hệ số Dễ tổn thương của bên nhận, rồi làm tròn xuống. Hàm có hai dạng dùng chung công thức này: dạng nhận bên chịu đòn (lấy hệ số hiện tại của họ, dùng khi đòn đánh thật sự xảy ra) và dạng nhận sẵn hệ số (dùng để *xem trước* một đòn sẽ xảy ra sau, như con số trên ý định của quái). Hằng số `kRoundingSlack` (một phần tỉ) chỉ để bù sai số của số thực nhị phân: ví dụ 24 × 0,7 × 1,25 trên máy ra 20,999999999999996 chứ không phải 21, nếu không bù thì người chơi mất oan 1 sát thương.

## 10. Lưu và nạp an toàn

**Lưu khi nào.** Đúng một lớp quyết định: `StageFlow`.

*Trích `presentation/app/src/StageFlow.cpp:35-47`*

```cpp
void StageFlow::completeStage() {
    if (stageCompleted_) return;
    core::RunSession& session = run_.session();
    session.completeCurrentStage();
    stageCompleted_ = true;
    if (session.isFinished()) {
        persist([this] { saves_.erase(); });  // the run is won: nothing left to continue
        nav_.replace(SceneId::Result);
    } else {
        persist([this, &session] { saves_.save(session); });
        nav_.replace(SceneId::Map);
    }
}
```

Cờ `stageCompleted_` bảo đảm một tầng chỉ được hoàn thành một lần, kể cả khi người chơi bấm *Tiếp tục* hai lần liên tiếp.

- Bắt đầu lượt chơi mới: lưu ngay (`StageFlow::startRun`).
- Hoàn thành một tầng: đánh dấu nút, lưu, về bản đồ. Đây là «include» Auto-Save của UC06, UC07, UC08.
- Thua trận hoặc thắng Trùm: **xóa** `save.json`, vì không còn gì để tiếp tục.

**Lưu cái gì.** `RunSession::toSnapshot()` tạo một `RunSnapshot`: seed, tầng hiện tại, máu / máu tối đa, Vàng, bộ bài (id + đã nâng cấp hay chưa), Di vật, bình thuốc, thống kê. `SaveManager` đổi nó thành JSON có số phiên bản định dạng.

**Ghi an toàn.** Nội dung được ghi ra tệp tạm `save.json.tmp`, ghi xong mới đổi tên đè lên `save.json`:

*Trích `infrastructure/src/io/FileIO.cpp:34-35`*

```cpp
std::error_code ec;
std::filesystem::rename(temp, path, ec);
```

Nếu máy tắt giữa lúc ghi, thứ bị hỏng là tệp tạm; `save.json` cũ vẫn nguyên.

**Đọc an toàn.** `SaveManager::probe()` kiểm tra toàn bộ tệp trước khi menu chính quyết định bật nút *Tiếp tục* (UC01 bước 1): đúng cú pháp JSON, đúng phiên bản, tầng trong khoảng hợp lệ, mọi id bài / Di vật / bình thuốc đều có trong dữ liệu, số bình không vượt số ô, máu và Vàng hợp lệ. Tệp thiếu hoặc hỏng thì nút *Tiếp tục* bị tắt kèm thông báo; tệp hỏng không bị ghi đè hay xóa trong bước kiểm tra này.

**Ghi thất bại thì sao.** `StageFlow::persist` bắt `SaveError`: lượt chơi vẫn tiếp tục trong bộ nhớ, màn hình kế tiếp hiện *"Không lưu được tiến trình — trò chơi vẫn tiếp tục"*.

**Tính lặp lại.** Mỗi lượt chơi có một seed; mỗi tầng lấy một dòng số ngẫu nhiên riêng từ `RunSession::stageSeed(tầng)`. Nhờ vậy *Tiếp tục* từ save cho ra đúng tầng đó với cùng dãy ngẫu nhiên, và test có thể chạy lại một lượt chơi y hệt.

## 11. Thiết kế tầng trình bày

**Ngăn xếp màn hình.** `SceneManager` (`presentation/app/include/game/app/SceneManager.h`) giữ một ngăn xếp các `Scene`. Bốn thao tác: `push` (mở chồng lên trên), `pop` (đóng màn trên cùng), `replace` (thay màn trên cùng), `resetTo` (xóa hết rồi mở một màn). Chỉ màn trên cùng nhận input và được cập nhật:

*Trích `presentation/app/src/SceneManager.cpp:19-21`*

```cpp
void SceneManager::update(float dtSeconds) {
    if (!stack_.empty()) stack_.back()->update(dtSeconds);
}
```

Nhờ vậy *Tạm dừng* chỉ là một màn "phủ" (overlay) đặt lên trên: trận đấu bên dưới vẫn được vẽ nhưng đứng yên, đúng yêu cầu F1.1.2. Yêu cầu chuyển màn được xếp hàng và thực hiện ở cuối khung hình (`applyPending`), nên một màn hình không bị hủy khi hàm của chính nó đang chạy.

**Controller tách khỏi View.**

- *Controller* (tầng app, không raylib): quyết định điều gì xảy ra. Ví dụ `ShopController` gọi `Shop::buy` và đổi mã kết quả thành câu thông báo; `MapController` hỏi `RunSession::canEnter` rồi mới chuyển màn.
- *Scene / Renderer* (tầng raylib): vẽ trạng thái hiện có và chuyển cú bấm chuột thành lời gọi controller. Không có luật chơi nào ở đây.

Vì controller không dùng raylib, bộ test có thể "bấm nút" bằng cách gọi thẳng controller, kể cả chạy trọn một lượt chơi 10 tầng không cần cửa sổ (mục 12).

**Kéo-thả là một máy trạng thái nhỏ.** `BattleInputController` có bốn chế độ: `Idle`, `DraggingCard`, `CardSelected` (chọn bằng phím số), `TargetingPotion`. Nó chỉ biến thao tác thành `PlayCardCommand` / `UsePotionCommand` / `EndTurnCommand`; đủ năng lượng hay không, mục tiêu hợp lệ hay không là do engine trả lời.

**Hàng đợi hoạt cảnh.** Engine xử lý xong một lá bài ngay lập tức, nhưng người chơi cần *thấy* từng bước. `BattleHUDView` nhận sự kiện từ engine và xếp chúng vào `VisualEventQueue`; hàng đợi phát lần lượt theo thời gian, nhân với tốc độ trong *Cài đặt*. Trong lúc hàng đợi còn hoạt cảnh, thao tác bị khóa. Hai cách lấy dữ liệu được dùng song song:

- *Đẩy (push):* sự kiện cần phản hồi trực quan (sát thương, hồi máu, giáp, trạng thái, banner lượt, Trùm đổi pha, quái chết, xáo lại bài, kết thúc trận) đi qua Observer vào hàng đợi.
- *Kéo (pull):* giá trị không cần hoạt cảnh (năng lượng, bài trên tay, ý định quái) được phần vẽ đọc thẳng từ engine mỗi khung hình.

`BattleHUDView` của đặc tả là một `MonoBehaviour` của Unity. Dự án dùng C++ nên tách làm hai: `app::BattleHUDView` (Observer, không raylib, có test) và `ui::BattleHUDRenderer` (chỉ vẽ).

### 11.1. Giao diện hoàn thiện

Giao diện được làm lại theo phong cách game thẻ bài thương mại, nhưng vẫn giữ nguyên tắc "tầng raylib chỉ vẽ":

- **Tay bài xòe hình quạt** (`BattleHandView`). Lá bài bay từ chồng rút vào tay, bay ra chồng bỏ khi đánh, tan dần khi bị Tiêu hao. Lớp này chỉ quyết định *vẽ lá bài ở đâu*; lá nào đánh được vẫn do engine trả lời.
- **Mũi tên nhắm mục tiêu** khi kéo lá bài hoặc chọn bình thuốc cần mục tiêu; kẻ địch đang được nhắm có khung đánh dấu.
- **Hình nhân vật** (`CombatantView` và hai lớp con `HeroView`, `EnemyView`). Lớp cha lo phần chung: thanh máu có vệt "vừa mất", thở nhẹ, rung và lóe trắng khi trúng đòn, lao tới khi đánh. Lớp con chỉ khai báo tranh, màu, hướng nhìn; Trùm đổi sang tranh pha 2 đúng lúc sự kiện đổi pha diễn ra. Đây lại là kế thừa và Template Method, lần này ở tầng vẽ.
- **Hiệu ứng** trong `presentation/raylib/fx/`: chuyển động kiểu lò xo (`Spring`), bộ đếm hoạt ảnh (`Tween`), hạt bụi và tia lửa (`ParticleEmitter`), số sát thương bay lên (`FloatingTextLayer`), mờ dần khi chuyển màn (`ScreenFade`). Hệ hạt có nguồn ngẫu nhiên riêng, không dùng chung với luật chơi, nên hiệu ứng không thể làm lệch kết quả trận đấu.
- **Tranh vẽ tay** cho nhân vật, sáu loại quái (Trùm có hai tranh theo pha), menu chính, bảng tổng kết, mặt sau lá bài và rương kho báu (thư mục `assets/art/`, do AI tạo riêng cho dự án; `tools/prepare_art.py` tách nền và cắt cỡ từ tranh gốc). Tranh được tra theo id nội dung, ví dụ `enemy_goblin_scout`.
- **Biểu tượng** cho lá bài, quái, Di vật, bình thuốc, ý định (thư mục `assets/icons/`). Thiếu một tranh thì game dùng biểu tượng; thiếu cả biểu tượng thì vẽ hình thay thế, không sập.
- **Cửa sổ đổi cỡ được và toàn màn hình (`F11`).** Mọi màn hình vẽ trên một "màn hình ảo" 1280×720; lớp `Viewport` phóng to, thu nhỏ và canh giữa vào cửa sổ thật, đồng thời đổi ngược tọa độ chuột. Vì vậy không màn hình nào phải tự tính lại bố cục.

**Nguồn nhập liệu là một interface.** Vòng lặp chính không đọc chuột, phím trực tiếp mà hỏi một `IInputSource`:

*Trích `presentation/raylib/IInputSource.h:13-20`*

```cpp
class IInputSource {
public:
    virtual ~IInputSource() = default;

    virtual app::InputSnapshot poll() = 0;      // once per frame, in virtual 1280x720 coordinates
    virtual float frameSeconds() const = 0;     // time step of this frame
    virtual bool quitRequested() const = 0;     // the source wants the game to close
    virtual bool takeFullscreenToggle() = 0;    // F11, true once
```

Có hai lớp cài đặt. `RaylibInput` đọc chuột và phím thật. `ScriptedInput` đọc một tệp kịch bản gồm các lệnh như `click 640 351`, `drag …`, `key E`, `shot ảnh.png`. Chạy `oop_game.exe --script <tệp> [--seed N]` thì game tự "chơi" theo kịch bản, mỗi khung hình dài đúng 1/60 giây, nên cùng kịch bản và cùng seed luôn cho cùng hình ảnh. Toàn bộ ảnh chụp trận đấu trong tài liệu được tạo bằng cách này (`tools/shots/`, hướng dẫn ở `tools/README-script.md`).

*Bài học thiết kế:* thêm chế độ kịch bản chỉ cần thêm một lớp mới; `GameApp` và 11 màn hình không sửa dòng nào. Đây là nguyên lý mở/đóng và đảo phụ thuộc áp dụng cho chính tầng giao diện.

## 12. Chiến lược kiểm thử

Bộ test dùng doctest, build thành `game_tests.exe`, và không bao giờ include raylib (nhờ đó chạy được trên máy không có màn hình). Các lớp kiểm thử, từ nhỏ đến lớn:

| Lớp test | Thư mục | Kiểm tra gì |
|---|---|---|
| Đơn vị — luật chiến đấu | `tests/core/` | Công thức sát thương và làm tròn, trạng thái và cách giảm dần, từng hiệu ứng bài, các chồng bài và xáo lại, từng kiểu AI, bộ máy trận đấu và thứ tự sự kiện. |
| Đơn vị — tiến trình | `tests/run/` | Quy tắc bản đồ, cửa hàng (kể cả mọi lý do từ chối), trạm nghỉ, phần thưởng, kho báu. |
| Hạ tầng | `tests/infra/` | Nạp JSON thật, các tệp save / settings cố tình làm hỏng trong `tests/fixtures/`, factory, lưu rồi đọc lại. |
| Tầng app | `tests/app/` | Ngăn xếp màn hình, các controller, kéo-thả, hàng đợi hoạt cảnh, `StageFlow` (kể cả khi ghi save lỗi). |
| Chạy trọn lượt không cửa sổ | `tests/app/FullRunTests.cpp` | Một bot đi hết 10 tầng qua đúng các controller và ngăn xếp màn hình của game; tiếp tục giữa chừng khôi phục đúng trạng thái; thua thì save bị xóa. |
| Chơi ngẫu nhiên, kiểm tra bất biến | `tests/app/RandomPlayInvariantTests.cpp` | Một "người chơi" chọn lệnh ngẫu nhiên, kể cả lệnh sai, với dữ liệu thật; sau **mỗi** lệnh kiểm tra những điều luôn phải đúng (xem bên dưới). |
| Nghiệm thu theo đặc tả | `tests/acceptance/` | Bám từng mục của đặc tả: 6 loại nút, 10 màn, quy tắc chuyển màn, 16 thực thể, từng bước và từng luồng ngoại lệ của UC01–UC08, quan hệ «include»/«extend», giá trị biên. Tên mỗi ca bắt đầu bằng mã yêu cầu (ví dụ `UC03-E1`, `S4.2-M10`), nên ca nào đỏ là biết ngay mục nào của đặc tả bị vi phạm. Bảng yêu cầu ↔ ca kiểm thử: [TEST-MATRIX.md](TEST-MATRIX.md). |
| Săn lỗi bằng chơi ngẫu nhiên | `tests/acceptance/FuzzInvariantTests.cpp` | Bot tự chơi hàng trăm lượt, kể cả bot cố tình ra lệnh sai; sau mỗi lệnh kiểm tra các bất biến. Còn có bài sửa bừa tệp lưu rồi nạp lại. |

Kỹ thuật giúp test ổn định:

- **Ngẫu nhiên có kiểm soát.** Mọi chỗ cần số ngẫu nhiên đều nhận `IRandom`. Test truyền vào nguồn giả trả về dãy số định trước (`tests/support/FakeRandom.h`), nên kết quả xáo bài và lựa chọn của AI lặp lại được.
- **Bản giả thay cho tệp.** `FakeSaveRepository` thay cho `save.json`; `FakeCombatContext` thay cho cả trận đấu khi test một hiệu ứng riêng lẻ.
- **Dùng dữ liệu thật.** Test hạ tầng và test chạy trọn lượt nạp chính các tệp `data/*.json` của game, nên sửa sai dữ liệu cũng làm test đỏ.
- **Kiểm tra tính lặp lại.** Test `FullRun_ContinueMidRunRestoresExactState` cho bot chơi một lượt liền mạch, rồi chơi lại cùng seed nhưng thoát giữa chừng và *Tiếp tục* từ `save.json`; hai lần phải cho cùng kết quả tổng kết. Test này bắt được mọi trường hợp lưu thiếu dữ liệu.
- **Kiểm tra bất biến bằng cách chơi ngẫu nhiên.** Các test có đáp số cụ thể chỉ bắt được tình huống người viết đã nghĩ tới. `RandomPlay_EveryCommandKeepsTheBattleInvariants_AndStagesRoundTrip` chạy 60 hành trình với seed cố định (nên lỗi tái hiện được), bộ bài gồm mọi lá trong dữ liệu, và người chơi bấm bừa: chỉ số lá bài ngoài phạm vi, nhắm kẻ địch đã chết, đánh khi thiếu năng lượng. Sau mỗi lệnh, test kiểm tra: tổng số lá ở bốn chồng bằng số lá của bộ bài; tay không quá giới hạn; máu nằm trong 0..MaxHP; Giáp và năng lượng không âm; lệnh bị từ chối thì không đổi bất cứ thứ gì; quyền điều khiển luôn quay về lượt người chơi hoặc trận kết thúc. Sau trận thắng: hết Giáp, hết trạng thái, đầy năng lượng. Giữa hai tầng: lưu rồi nạp lại phải ra đúng trạng thái cũ. `RandomPlay_SameSeedSameClimb` kiểm tra cùng seed thì cùng kết cục.
- **Kiểm tra hình ảnh bằng kịch bản.** Tầng vẽ không có test tự động, nhưng chế độ `--script` (mục 11.1) cho phép phát lại một chuỗi thao tác và chụp ảnh, để so bằng mắt mà không phải điều khiển chuột thật.
- **Công cụ cân bằng.** `tools/balance_sim` dùng chung bot và bộ chạy không cửa sổ với test (`tests/support/HeadlessGame.h`) để tự chơi hàng trăm lượt với dữ liệu thật và in tỉ lệ thắng; dùng sau mỗi lần chỉnh số trong JSON.

Trình biên dịch cũng là một lớp kiểm tra: build bật `-Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor -Woverloaded-virtual`, và ba cảnh báo được nâng thành lỗi (`CMakeLists.txt`): thiếu `case` trong `switch` theo enum, hàm thiếu `return`, lớp đa hình thiếu destructor ảo.

**Cách chạy.** `build\debug\bin\game_tests.exe` chạy toàn bộ. Thêm `-tc="UC03*"` để chỉ chạy các ca của một yêu cầu, hoặc `-sf="*acceptance*"` để chỉ chạy bộ nghiệm thu.

**Kết quả lần chạy cuối (bản Debug): 409 ca kiểm thử, 192.321 phép kiểm, tất cả đạt; build không có cảnh báo nào.**

| Nhóm | Số ca |
|---|---|
| `tests/core/` — luật chiến đấu | 91 |
| `tests/run/` — tiến trình lượt chơi | 53 |
| `tests/infra/` — dữ liệu, factory, lưu/nạp | 56 |
| `tests/app/` — màn hình, controller, chạy trọn lượt | 68 |
| `tests/acceptance/` — nghiệm thu theo đặc tả và săn lỗi | 141 |
| **Tổng** | **409** |

Độ sâu của các bài chơi ngẫu nhiên trong bộ nghiệm thu:

| Bài | Quy mô | Kết quả |
|---|---|---|
| Bot chỉ ra lệnh hợp lệ, chọn ngẫu nhiên | 200 lượt chơi, 20.753 lệnh | Không vi phạm bất biến nào |
| Bot phá rối (chỉ số sai, mục tiêu sai, ô trống) | 200 lượt chơi, 42.350 lệnh, trong đó 18.183 lệnh bị từ chối | Không sập; lệnh bị từ chối không đổi trạng thái |
| Bot "tham lam" chơi qua đúng ngăn xếp màn hình và controller của game | 100 lượt chơi | 90 lượt thắng; bất biến giữ ở mọi khung hình |
| Bắt đầu từ tầng 8 với bộ bài mạnh, để tới được Trùm | 120 lượt chơi | 119 lần Trùm đổi pha, mỗi trận chỉ đổi một lần |
| Sửa ngẫu nhiên nội dung `save.json` | 250 tệp | Hoặc bị nhận là hỏng (nút *Tiếp tục* tắt), hoặc nạp ra một lượt chơi hợp lệ; không sập |

Hai lỗi thật (số 6 và 7 ở mục 12.1) được chính các bài này tìm ra, không phải do đọc mã.

### 12.1. Đợt rà soát mã cuối cùng

Trước khi nộp, toàn bộ ba tầng `core`, `infrastructure`, `presentation/app` và thư mục `data` được đọc lại và đối chiếu từng mục với đặc tả (10 màn, 10 thực thể cụ thể, quy tắc chuyển màn, 8 Use Case kể cả luồng ngoại lệ, 6 loại quan hệ). Kết quả: không yêu cầu nào không đạt; hai quan hệ UML chặt hơn lời văn đặc tả đã được giải thích ở mục 8. Đợt rà soát tìm ra bảy lỗi (lỗi 6 và 7 do bộ test nghiệm thu phát hiện). Năm lỗi đầu không lộ ra với dữ liệu đang phát hành, nhưng sẽ xuất hiện khi ai đó chỉnh dữ liệu hoặc bấm rất nhanh; lỗi 6 và 7 thì người chơi gặp được trong một lượt chơi bình thường. Cả bảy đã được sửa và có test giữ lại:

| # | Lỗi | Hậu quả nếu không sửa | Cách sửa | Test giữ lại |
|---|---|---|---|---|
| 1 | Yêu cầu "hoàn thành tầng" có thể đến hai lần trong một khung hình (`Enter` và chuột cùng lúc), vì màn hình chỉ được thay ở cuối khung hình. | Bỏ qua luôn tầng kế tiếp, hoặc game sập. | `StageFlow::completeStage` chỉ nhận yêu cầu đầu tiên; `RewardController::confirm` bỏ qua khi thưởng đã nhận (`presentation/app/src/StageFlow.cpp`, `presentation/app/src/RewardController.cpp`). | `tests/app/FlowControllerTests.cpp` |
| 2 | Hiệu ứng "vào pha 2" của Trùm chạy mà không có mục tiêu. | Một dòng dữ liệu hợp lệ kiểu "vào pha 2 thì gây Yếu lên người chơi" sẽ âm thầm không làm gì: một luật ẩn, trái §5.3. | `PhasedAI::executeMove` truyền người chơi làm mục tiêu, giống mọi đòn của quái (`core/src/ai/PhasedAI.cpp`). | `Phased_OnEnterEffectAimedAtEnemyHitsThePlayer` |
| 3 | Làm tròn xuống trên số thực nhị phân. | Với hệ số như 0,7 × 1,25, tích đúng là 21 nhưng máy tính ra 20,99…, người chơi mất 1 sát thương. | Cộng một lượng bù rất nhỏ trước khi làm tròn (`core/src/DamageCalculator.cpp`, mục 9). | `Damage_DataMultipliersDoNotLoseAPointToBinaryRounding` |
| 4 | `config.json` khai báo hai Di vật khởi đầu trùng nhau vẫn nạp được. | Game sập khi bấm *Chơi mới* thay vì báo lỗi dữ liệu lúc khởi động. | Bộ nạp từ chối ngay, chỉ đúng phần tử trùng (`infrastructure/src/data/JsonContentParser.cpp`). | `Loader_RejectsDuplicateStartingRelic` |
| 5 | Một rương chỉ có lựa chọn Di vật vẫn nạp được. | Khi người chơi đã có hết Di vật nhóm đó, rương không còn lựa chọn nào và hành trình kẹt. | Tầng Kho báu bắt buộc có ít nhất một lựa chọn Vàng (`core/src/run/ContentDefinitions.cpp`). | `Loader_RejectsEventWithOnlyRelicOptions` |
| 6 | Khi lưu, danh sách bình thuốc bị dồn lại, không giữ vị trí ô. | Dùng bình ở ô giữa rồi *Tiếp tục* từ save thì bình ở ô sau nhảy lên ô trước: trạng thái nạp lại không "nguyên trạng" như UC01 yêu cầu. | `save.json` ghi bình thuốc theo từng ô, ô trống ở giữa ghi là `null`; khi nạp, `Player::addPotionAt` đặt bình về đúng ô. Tệp lưu cũ vẫn đọc được (`infrastructure/src/save/SaveManager.cpp`, `core/include/game/core/Player.h`). | `Save_RoundTripKeepsPotionSlots`, `Potion_AddAtFillsOnlyThatEmptySlot` |
| 7 | Con số trên ý định của quái không bằng sát thương thật khi Dễ tổn thương của người chơi chỉ còn 1 tầng: số hiển thị đã nhân hệ số, nhưng trạng thái này hết ở cuối lượt người chơi, trước khi quái ra đòn. | Màn hình báo 12 mà thực nhận 8; người chơi tính Giáp sai. | Trong lượt người chơi, `CombatEngine::previewIntentDamage` dùng hệ số *sau* lần giảm cuối lượt (`Combatant::incomingMultiplierAfterOwnTurn`). Luật chơi không đổi, chỉ con số xem trước được tính đúng (`core/src/CombatEngine.cpp`, `core/src/Combatant.cpp`). | `PreviewIntentDamage_IgnoresPlayerVulnerableOnItsLastStack` |

Bài học rút ra cho phần bảo vệ: lỗi 2, 4, 5 đều thuộc loại "dữ liệu hợp lệ về cú pháp nhưng mã xử lý sai hoặc sập muộn". Khi luật chơi nằm trong dữ liệu, bộ nạp phải là nơi chặn mọi tổ hợp mà mã không xử lý được. Lỗi 7 cho thấy một hệ quả của quyết định "trạng thái giảm ở cuối lượt của chính người mang" (mục 13): mọi con số *xem trước* phải tính theo thời điểm đòn đánh thật sự xảy ra, không phải thời điểm hiển thị.

Một giới hạn đã biết và chưa sửa: bộ nạp bỏ qua khóa lạ ở các trường *tùy chọn*, nên gõ sai tên một trường tùy chọn (ví dụ `"exhuast"`) không bị báo lỗi mà dùng giá trị mặc định. Trường bắt buộc, kiểu dữ liệu, khoảng giá trị, id tham chiếu và loại hiệu ứng / AI thì đều được kiểm tra.

## 13. Các điểm đặc tả mâu thuẫn hoặc bỏ ngỏ và quyết định của nhóm

| Chỗ trong đặc tả | Vấn đề | Quyết định | Lý do |
|---|---|---|---|
| Trùm pha 2: "+4 Strength và đánh 20 dmg" (§5.1 #7), "BaseDamage 14 → 20" | 20 đã gồm Sức mạnh hay chưa? | Đòn gốc 20, cộng 4 Sức mạnh thành **24 mỗi đòn** (trước Yếu / Dễ tổn thương). Sang pha 2 một lần duy nhất, xét ở đầu lượt của Trùm khi máu ≤ 75. | Bảng thực thể ghi rõ BaseDamage là 20, và `DamageEffect` theo §7.1 luôn cộng Sức mạnh. Giữ cả hai câu đều đúng thì ra 24; nếu ép về 20 thì hoặc BaseDamage phải là 16, hoặc Sức mạnh của Trùm vô tác dụng. |
| Cửa hàng: §4.2 "5 thẻ bài, 2 Relic, xóa bài"; UC08 "5 thẻ bài, 2 Potion, xóa bài" | Bán Di vật hay bình thuốc? | Bán **5 thẻ bài + 2 bình thuốc + 2 Di vật + xóa bài**. | Thỏa cả hai mục. Số lượng nằm trong `data/stages.json`, đổi không cần sửa mã. |
| Kho báu: §4.2 "1 Relic khởi đầu"; UC08 "1 Relic ngẫu nhiên" | Người chơi được chọn Di vật hay nhận ngẫu nhiên? | Rương cho thấy trước **1 Di vật ngẫu nhiên trong nhóm khởi đầu**; người chơi chọn nó hoặc **50 Vàng**, chỉ một lần. | Ghép được cả "khởi đầu" lẫn "ngẫu nhiên". Cho thấy trước tên Di vật để lựa chọn có ý nghĩa. |
| Cultist: §4.2 "tự buff +2 Strength mỗi lượt"; §5.1 "lượt đầu buff, các lượt sau đánh 5 + Strength" | Lượt sau có tăng Sức mạnh nữa không? | Lượt 1: buff +2. Từ lượt 2: mỗi lượt đánh 5 + Sức mạnh rồi tự +2, nên sát thương là **7, 9, 11…** | Giữ được cả "mỗi lượt +2" lẫn "lượt đầu chỉ buff", và đúng mục đích thiết kế của màn 2 (dạy người chơi kết thúc nhanh). |
| §7.1 xếp `IBattleState`, hai trạng thái lượt, `StageNode`, `RunSession` vào phân hệ TV2 (Infrastructure & Presentation) | Đặt các lớp này ở tầng nào? | Đặt ở **tầng core**. | Chúng là luật chơi thuần và được `CombatEngine` dùng trực tiếp. Nếu nằm ở tầng ngoài thì core phải phụ thuộc ngược ra ngoài, phá chiều phụ thuộc của mục 3. Việc phân công người viết không đổi (mục 14). |
| §5.2 #13 và UC06 nêu 4 trạng thái (thêm Victory, Defeat); §7.1 chỉ liệt kê 2 | Có lớp cho Victory / Defeat không? | Có `VictoryState`, `DefeatState`. | UC06 yêu cầu "chuyển sang VictoryState, kích hoạt Relic sau trận". Sau khi trận kết thúc, mọi lệnh bị từ chối với `BattleOver`. |
| §5.2 #14 liệt kê 5 danh sách (có `ExhaustPile`); §7.1 ghi "4 chồng bài" | 4 hay 5? | `DeckManager` có bộ bài gốc và **4 chồng trong trận: rút, tay, bỏ, loại** (tổng 5 danh sách). | UC03 bước 5 cần chồng loại cho bài có *Tiêu hao*. Cách đếm "4 chồng" của §7.1 tính cả bộ bài gốc và bỏ sót chồng loại. |
| UC04 đòi hành trang có ≥ 1 bình thuốc, nhưng không nêu bình khởi đầu | Lấy bình ở đâu trước tầng 7? | Bắt đầu với **1 Bình Máu**, có 3 ô thuốc. | Để UC04 dùng được ngay từ tầng 1. Giá trị nằm trong `config.json`, có ghi trong `_proposals`. |
| Không nói số phận `save.json` khi lượt chơi kết thúc | Giữ hay xóa? | **Xóa** khi thua hoặc khi thắng Trùm. | Không còn gì để tiếp tục; nút *Tiếp tục* phải tắt. |
| UC06: thắng thì "về MapScene" | Thắng Trùm ở tầng 10 thì về đâu? | Hiện bảng tổng kết chiến thắng rồi về menu chính. | Không có tầng 11. |
| §6.4 giao Kho báu cho `ShopController` | Một controller cho hai màn khác nhau? | Thêm `EventController` riêng. | Nguyên lý đơn nhiệm. |
| "Điểm số" (F1.3.2) không có công thức | Tính thế nào? | Theo tầng, số quái, số Tinh anh và thưởng hạ Trùm; hệ số trong `config.json`, khóa `score`. | Đề xuất của nhóm, ghi trong `_proposals`. |
| Trạng thái giảm "khi kết thúc lượt" (§5.2 #12) | Kết thúc lượt của ai? | Mỗi bên giảm trạng thái của mình ở **cuối lượt của chính bên đó**. | Nếu Yếu do quái gây ra bị trừ ngay cuối lượt quái thì 1 tầng Yếu sẽ hết trước khi người chơi kịp đánh, tức vô tác dụng. |

## 14. Phân công công việc

Theo đặc tả §5.3 và §7.1, nhóm hai thành viên chia theo hai phân hệ:

| | TV1 — Logic lõi & AI | TV2 — Dữ liệu, màn chơi & giao diện |
|---|---|---|
| Lớp theo §7.1 | `Combatant`, `Player`, `Enemy`, `Card`, `ICardEffect`, `DamageEffect`, `BlockEffect`, `IEnemyAI`, `CombatEngine`, `DeckManager` | `IBattleState`, `PlayerTurnState`, `EnemyTurnState`, `CardFactory`, `SaveManager`, `StageNode`, `RunSession`, `BattleHUDView` |
| Thực thể theo §5.3 | Hành vi và trạng thái của các thực thể tham chiến: `Combatant`, `Card`, `StatusEffect`, `CombatEngine`, `DeckManager` | Dữ liệu thực thể (các tệp JSON), tiến trình bản đồ (`StageNode`, `RunSession`), hiển thị giao diện |
| Thư mục chính | `core/` (trừ `core/**/run/` và `core/**/states/`), `tests/core/` | `core/**/states/`, `core/**/run/`, `infrastructure/`, `presentation/`, `data/`, `tests/run/`, `tests/infra/`, `tests/app/` |
| Use Case chính | UC03, UC04, UC05 (phần luật trong engine) | UC01, UC02, UC06, UC07, UC08, và phần giao diện của UC03–UC05 |

Hai phân hệ gặp nhau ở các interface do core khai báo: `ICombatObserver` (TV2 nghe sự kiện từ engine của TV1), `IBattleStateHost` (các trạng thái lượt của TV2 dùng dịch vụ của engine), `ICardFactory` / `IContentCatalog` (TV2 nạp dữ liệu thành đối tượng của TV1). Nhờ các điểm nối này, mỗi người viết và kiểm thử được phần của mình với bản giả của phần kia.

## 15. Hạn chế và hướng phát triển

Hạn chế hiện tại:

- Bản đồ là một đường thẳng 10 tầng, không rẽ nhánh. Thứ tự và nội dung tầng đổi được trong `stages.json`, nhưng mỗi tầng chỉ có một nút.
- Chỉ có một nhân vật và một loại sự kiện (rương kho báu).
- Chỉ lưu ở ranh giới giữa hai tầng (đúng §4.3). Thoát giữa một trận thì lần sau bắt đầu lại trận đó.
- Có ba loại trạng thái (Sức mạnh, Yếu, Dễ tổn thương). Hàm `makeStatus` là chỗ duy nhất trong core còn `switch` theo loại trạng thái; thêm trạng thái mới phải thêm một `case` ở đó.
- `IBattleCommand` mở cho lệnh ghép từ các thao tác sẵn có; một lệnh cần thao tác trạng thái hoàn toàn mới thì phải thêm hàm vào `IBattleState` và bốn trạng thái (đã ghi trong chú thích của `core/include/game/core/IBattleCommand.h`).
- Chỉ build và kiểm thử trên Windows 10/11 x64 với MinGW-w64.
- Tầng vẽ (raylib) không có kiểm thử tự động; hình ảnh được kiểm bằng mắt qua chế độ kịch bản. Mọi quyết định có luật đều nằm ở tầng app trở xuống, là phần có test.
- Bộ nạp dữ liệu chưa báo lỗi khi gõ sai tên một trường *tùy chọn* trong JSON (mục 12.1).
- Tên một số lá bài giữ tiếng Anh như trong đặc tả (Strike, Defend, Bash, Iron Wave).

Hướng phát triển:

- Bản đồ rẽ nhánh: `RunSession` đã tách quy tắc "nút nào vào được" vào `canEnter`, nên có thể đổi từ danh sách sang đồ thị mà không đụng trận đấu.
- Thêm nhân vật, sự kiện, trạng thái (ví dụ Độc) bằng lớp con mới và dữ liệu mới.
- Hoàn tác nước đi và phát lại trận: mẫu Command đã gói mỗi thao tác thành đối tượng, là nền để ghi lại lịch sử lệnh.
- Lưu giữa trận: cần thêm phần tuần tự hóa trạng thái của `CombatEngine` và `DeckManager`.

## Phụ lục A. Câu hỏi vấn đáp thường gặp

**1. Bốn tính chất OOP nằm ở đâu trong mã?**

Đóng gói: trường `private` của `Combatant` và `takeDamage` (`core/src/Combatant.cpp:22`). Kế thừa: `Player`, `Enemy` : `Combatant`. Đa hình: `Card::play` gọi `effect->execute` (`core/src/Card.cpp:42`). Trừu tượng: `ICardEffect`, `IEnemyAI`, `IBattleState`, và `Combatant` có hàm thuần ảo `onStartTurn`. Chi tiết ở mục 5.

**2. Vì sao `Combatant` là lớp trừu tượng mà không phải interface?**

Vì nó có dữ liệu và hành vi chung thật sự (máu, giáp, trạng thái, công thức nhận sát thương). Interface chỉ nêu hợp đồng, không chứa dữ liệu. `ICardEffect` thì ngược lại: các hiệu ứng không có gì chung ngoài chữ ký hàm `execute`, nên nó là interface.

**3. Lớp con có đổi được luật "Giáp trước Máu" không?**

Không. `takeDamage` không phải hàm ảo, còn `block_` và `currentHp_` là `private` (`core/include/game/core/Combatant.h:30`, `:51-56`). Lớp con chỉ điền được bước `onStartTurn()`.

**4. Thêm một hiệu ứng mới, ví dụ "Độc", phải sửa những gì?**

Viết một lớp con `ICardEffect` (và một lớp con `StatusEffect` nếu là trạng thái), thêm một dòng `registry.add("poison", ...)` trong `EffectRegistry::withDefaults` (`infrastructure/src/factories/EffectRegistry.cpp`), rồi dùng `"type": "poison"` trong JSON. Không sửa `Card`, `CombatEngine` hay `CardFactory`.

**5. Vì sao không có lớp `Slime`, `Cultist`, `Boss`?**

Vì chúng chỉ khác nhau ở số liệu và cách chọn đòn, không khác về cấu trúc. Số liệu nằm trong `enemies.json`; cách chọn đòn là một `IEnemyAI` (Strategy). Lớp con cho từng quái sẽ đưa con số vào C++, trái §5.3.

**6. Trùm chuyển pha được cài ở đâu, khi nào xảy ra?**

`PhasedAI::executeMove` (`core/src/ai/PhasedAI.cpp`): ở đầu lượt hành động của Trùm, nếu đang pha 1 và máu ≤ ngưỡng thì sang pha 2, chạy hiệu ứng "vào pha" (+4 Sức mạnh), chọn đòn mới của pha 2 và báo cho giao diện. Ngưỡng 75 và +4 nằm trong `enemies.json`.

**7. State và Strategy khác nhau thế nào trong dự án này?**

Cấu trúc giống nhau (một interface, nhiều lớp cài đặt), khác ở mục đích. Strategy: đối tượng chủ được *gắn* một cách làm từ bên ngoài và giữ nguyên (lá bài có các hiệu ứng cố định). State: đối tượng chủ *tự chuyển* giữa các trạng thái theo diễn biến (trận đấu đi từ lượt người chơi sang lượt quái rồi sang thắng / thua).

**8. Giao diện biết máu thay đổi bằng cách nào?**

Qua Observer. `CombatEngine` gọi `onHpChanged` trên mọi observer đã đăng ký; `BattleHUDView` nhận và xếp một hoạt cảnh vào `VisualEventQueue`. Core không include tệp nào của giao diện.

**9. Điều gì ngăn giao diện tự trừ năng lượng hay tự gây sát thương?**

Giao diện chỉ nhận `const` từ engine (`player()`, `enemy()`, `deck()` đều trả tham chiếu `const`), và các thao tác thay đổi nằm trong `ICombatContext` mà `CombatEngine` kế thừa `private` (`core/include/game/core/CombatEngine.h:30`). Cửa duy nhất là `execute(command)`.

**10. `save.json` có bị hỏng khi mất điện không?**

Không bị hỏng một nửa: ghi ra tệp tạm rồi đổi tên (`infrastructure/src/io/FileIO.cpp`). Nếu tệp vẫn hỏng vì lý do khác (người dùng sửa tay), `SaveManager::probe` phát hiện và nút *Tiếp tục* bị tắt.

**11. Hợp thành và tụ hợp khác nhau ra sao, cho ví dụ trong mã?**

Hợp thành: bên chứa sở hữu, hủy cùng nhau — `CombatEngine` có thành viên `DeckManager deck_`; `Player` giữ `std::unique_ptr<Card>`. Tụ hợp: chỉ mượn — `CombatEngine` giữ `Player&` và `std::vector<Enemy*>`; hết trận `Player` vẫn sống trong `RunSession`. Trong C++ dấu hiệu là: thành viên trực tiếp hoặc `unique_ptr` = sở hữu; tham chiếu hoặc con trỏ thường = mượn.

**12. Làm sao kiểm thử thứ có yếu tố ngẫu nhiên như xáo bài?**

Mọi chỗ ngẫu nhiên nhận `IRandom`. Game thật truyền `Random` (bộ sinh mt19937 có seed); test truyền bản giả trả dãy số định trước, nên biết chính xác thứ tự bài sau khi xáo (`core/src/DeckManager.cpp:79`, thuật toán Fisher–Yates).

**13. Vì sao các trạng thái lượt nằm trong core dù đặc tả xếp cho TV2?**

Phân công người viết và vị trí tầng là hai chuyện khác nhau. Trạng thái lượt là luật chơi và được engine gọi trực tiếp; đặt ở tầng ngoài sẽ khiến core phụ thuộc ngược. Xem mục 13.

**14. Sát thương có Yếu và Dễ tổn thương được tính thế nào, làm tròn ở đâu?**

(gốc + Sức mạnh) × hệ số Yếu của bên đánh × hệ số Dễ tổn thương của bên nhận, làm tròn xuống **một lần** ở cuối (`core/src/DamageCalculator.cpp`). Hai hệ số lấy từ `config.json`. Làm tròn một lần để kết quả không phụ thuộc thứ tự nhân.

**15. Nếu `cards.json` bị sửa sai thì game có sập không?**

Không. Bộ nạp ném `DataLoadError` có tên tệp, vị trí và lý do; `GameApp::run` bắt lỗi này và mở màn hình báo lỗi (`presentation/raylib/GameApp.cpp`).

**16. Dự án có bao nhiêu ca kiểm thử, và chúng chứng minh điều gì?**

409 ca, 192.321 phép kiểm, tất cả đạt (mục 12). 141 ca trong `tests/acceptance/` mang mã yêu cầu của đặc tả trong tên, nên đối chiếu được từng mục; phần còn lại kiểm từng lớp riêng lẻ và chạy trọn một lượt chơi 10 tầng không cần cửa sổ.

**17. Kiểm thử ngẫu nhiên thì làm sao tái hiện được lỗi?**

Mọi bài ngẫu nhiên dùng seed cố định và in seed khi thất bại. Chạy lại với đúng seed đó sẽ ra đúng chuỗi lệnh đó, vì mọi nguồn ngẫu nhiên của luật chơi đều đi qua `IRandom`.

**18. Con số trên ý định của quái được tính ở đâu, có khớp sát thương thật không?**

`CombatEngine::previewIntentDamage` (`core/src/CombatEngine.cpp`) dùng chung `DamageCalculator` với đòn đánh thật. Trong lượt người chơi nó dùng hệ số *sau* khi trạng thái của người chơi giảm ở cuối lượt, vì đó mới là lúc quái ra đòn. Ca `PreviewIntentDamage_IgnoresPlayerVulnerableOnItsLastStack` và nhóm `LOGIC-INTENT` kiểm điều này.

**19. Chế độ `--script` để làm gì, và nó thể hiện nguyên lý nào?**

Để phát lại thao tác và chụp ảnh màn hình mà không đụng chuột thật. Nó là một lớp `ScriptedInput` cài đặt `IInputSource`; `GameApp` không sửa gì. Đó là nguyên lý mở/đóng và đảo phụ thuộc (mục 11.1).

**20. Giao diện đẹp hơn có làm luật chơi phụ thuộc vào raylib không?**

Không. Các lớp vẽ mới (`BattleHandView`, `CombatantView`, `fx/…`) chỉ đọc trạng thái rồi vẽ. Thư viện `game_core` và `game_app` không link raylib (mục 3), nên một dòng `#include <raylib.h>` ở đó sẽ làm build lỗi.

## Phụ lục B. Tài nguyên và thư viện bên thứ ba

| Thành phần | Dùng để | Giấy phép |
|---|---|---|
| raylib 6.2 | Cửa sổ, vẽ, âm thanh, nhập liệu | zlib/libpng |
| nlohmann/json 3.12.0 | Đọc và ghi JSON (chỉ tầng infrastructure) | MIT (`third_party/nlohmann/LICENSE.MIT`) |
| doctest 2.5.3 | Khung kiểm thử | MIT (`third_party/doctest/LICENSE.txt`) |
| Phông chữ Be Vietnam Pro | Hiển thị tiếng Việt | SIL Open Font License 1.1 (`assets/fonts/OFL.txt`) |
| Biểu tượng từ game-icons.net | Hình lá bài, quái, Di vật, bình thuốc, ý định | CC BY 3.0; tên tác giả từng biểu tượng trong `assets/icons/LICENSE.txt` |
| Âm thanh `assets/sfx/*.wav` | Tiếng bấm, đánh, thắng, thua | CC0 1.0, tự tổng hợp bằng `tools/gen_sfx.py` (`assets/sfx/LICENSE.txt`) |
