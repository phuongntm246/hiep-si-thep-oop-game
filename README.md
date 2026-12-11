# Hiệp Sĩ Thép: game thẻ bài vượt ải (đồ án OOP MI4090)

Game thẻ bài theo lượt, lấy cảm hứng từ *Slay the Spire*: người chơi điều khiển **Hiệp Sĩ Thép** leo 10 tầng, đánh quái bằng bộ bài, ghé trạm nghỉ, cửa hàng, rương kho báu, rồi đấu Boss *Chúa Tể Hắc Ám* hai pha.

- Ngôn ngữ C++17, đồ họa raylib 6.2.
- Kiến trúc 3 tầng: Core, Infrastructure, Presentation.
- Mọi thông số luật chơi nằm trong các tệp JSON.

Tài liệu kèm theo:
- [`docs/OOP-MAPPING.md`](docs/OOP-MAPPING.md): ánh xạ 4 tính chất OOP, SOLID, Design Pattern, 6 quan hệ UML, 16 thực thể, 18 lớp, UC → Scene/Controller sang từng `tệp:dòng`.
- [`docs/uml/`](docs/uml/): sơ đồ lớp sinh từ header thật. Sơ đồ tổng quan là [`class-diagram.svg`](docs/uml/class-diagram.svg); các sơ đồ chi tiết là `core-combat`, `core-engine`, `run-infra`, `presentation` (`.svg`, `.png`, nguồn `.puml`).

---

## 1. Tính năng theo Use Case

| UC | Chức năng | Màn hình |
|---|---|---|
| UC01 | **Chơi mới / Tiếp tục hành trình.** Nút *Tiếp tục* chỉ bật khi `save.json` tồn tại và hợp lệ; nếu không có hoặc hỏng thì hiện thông báo và gợi ý *Chơi mới*. Chơi mới: Tầng 1, HP 80/80, 99 Vàng, 3 Năng lượng, bộ bài 5 Strike + 4 Defend + 1 Bash. | Menu chính |
| UC02 | **Bản đồ 10 tầng.** Nút đã qua có dấu ✓, nút hiện tại sáng và bấm được, các nút sau bị khóa. Bấm nút khóa hoặc đã xong thì bị từ chối, màn hình giữ nguyên. | Bản đồ |
| UC03 | **Đánh bài bằng kéo-thả.** Bài cần mục tiêu thả lên quái; bài không cần mục tiêu thả lên vùng phía trên tay bài. Thiếu năng lượng hoặc chưa tới lượt thì bài quay về tay kèm thông báo. Rút bài khi chồng rút cạn thì tự xáo lại chồng bỏ, có thông báo "Xáo lại chồng bài bỏ". | Trận đấu |
| UC04 | **Dùng bình thuốc** (không tốn năng lượng). Bình cần mục tiêu thì chọn quái. Ô trống hoặc đang lượt quái thì không dùng được. | Trận đấu |
| UC05 | **Kết thúc lượt và AI quái.** Quái hiện ý định (đánh bao nhiêu, phòng thủ, buff/debuff). Boss sang **pha 2** khi HP ≤ 75 (+4 Strength, đổi bộ chiêu), có banner báo. | Trận đấu |
| UC06 | **Thắng/thua và nhận thưởng.** Thắng: nhận Vàng, chọn 1 trong 3 lá bài hoặc *Bỏ qua thẻ thưởng*, thắng Elite được thêm 1 Di vật, sau đó tự lưu và về bản đồ. Thua hoặc thắng Boss: bảng tổng kết (số tầng, quái đã hạ, bộ bài, điểm). | Kết quả |
| UC07 | **Trạm nghỉ.** *Nghỉ ngơi* hồi 30% MaxHP; *Rèn bài* nâng cấp 1 lá lên bản "+". Nút Rèn bài bị làm mờ khi mọi lá đã nâng cấp. | Lửa trại |
| UC08 | **Cửa hàng** (5 thẻ bài, 2 bình thuốc, 2 Di vật, dịch vụ xóa bài; thiếu tiền thì báo *"Không đủ Vàng"*) và **Rương kho báu** (1 Di vật ngẫu nhiên hoặc 50 Vàng). | Cửa hàng / Sự kiện |
| F1.1.2 | **Tạm dừng** (ESC): Tiếp tục, Xem bộ bài, Cài đặt, Về menu chính, Thoát. Game bên dưới đứng yên. | Tạm dừng |
| F1.1.3 | **Cài đặt** âm lượng và tốc độ hiệu ứng (0.5× / 1× / 2×), lưu vào `settings.json`. | Cài đặt |
| F1.3.1 | **Tự động lưu** ở mỗi lần chuyển màn (sau khi hoàn thành một tầng). | |
| F1.3.3 | **Nạp toàn bộ nội dung từ JSON.** Dữ liệu lỗi thì hiện màn hình báo lỗi kèm tên tệp và vị trí lỗi, game không bị crash. | |

## 2. Cài đặt toolchain (Windows 10/11 x64)

Mọi công cụ là bản portable trong `D:\tools`, không cài gì lên ổ C:.

| Công cụ | Phiên bản | Nguồn |
|---|---|---|
| WinLibs GCC (UCRT, POSIX threads, SEH) | 16.2.0 | `winlibs-x86_64-posix-seh-gcc-16.2.0-mingw-w64ucrt-14.0.0-r3.zip` (github.com/brechtsanders/winlibs_mingw) |
| CMake | 4.5.1 | `cmake-4.5.1-windows-x86_64.zip` (github.com/Kitware/CMake) |
| Ninja | 1.13.2 | `ninja-win.zip` (github.com/ninja-build/ninja) |

```powershell
New-Item -ItemType Directory -Force D:\tools | Out-Null; Set-Location D:\tools
curl.exe -L -o winlibs.zip https://github.com/brechtsanders/winlibs_mingw/releases/download/16.2.0posix-23.1.3-14.0.0-ucrt-r3/winlibs-x86_64-posix-seh-gcc-16.2.0-mingw-w64ucrt-14.0.0-r3.zip
tar -xf winlibs.zip                      # -> D:\tools\mingw64 (đường dẫn không được có dấu cách)
curl.exe -L -o cmake.zip https://github.com/Kitware/CMake/releases/download/v4.5.1/cmake-4.5.1-windows-x86_64.zip
tar -xf cmake.zip; Rename-Item cmake-4.5.1-windows-x86_64 cmake
curl.exe -L -o ninja.zip https://github.com/ninja-build/ninja/releases/download/v1.13.2/ninja-win.zip
New-Item -ItemType Directory -Force ninja | Out-Null; tar -xf ninja.zip -C ninja
Remove-Item winlibs.zip, cmake.zip, ninja.zip
```

Thêm vào `PATH` **theo đúng thứ tự: `cmake` trước `mingw64`**. Lý do: WinLibs kèm một bản `cmake.exe` riêng trong `mingw64\bin`, và bản này lỗi TLS khi CMake tải raylib bằng FetchContent.

```powershell
$env:Path = "D:\tools\cmake\bin;D:\tools\ninja;D:\tools\mingw64\bin;$env:Path"
g++ --version; cmake --version; ninja --version
```

Thư viện bên thứ ba:
- `nlohmann/json` 3.12.0 và `doctest` 2.5.3 đã nằm sẵn trong `third_party/`.
- raylib 6.2 được CMake tự tải ở lần cấu hình đầu (URL kèm SHA-256 trong `cmake/Raylib.cmake`).
- Máy không có mạng: giải nén raylib-6.2 ở đâu đó rồi thêm `-DFETCHCONTENT_SOURCE_DIR_RAYLIB=<thư mục>` vào lệnh cấu hình.

## 3. Build, test, chạy, đóng gói

Chạy từ thư mục gốc của repo. Có hai preset là `debug` và `release`, cùng dùng Ninja và `gcc`/`g++` trong `PATH`.

```powershell
cmake --preset debug                         # cấu hình (lần đầu tải raylib)
cmake --build --preset debug                 # build game, test, balance_sim
build\debug\bin\game_tests.exe               # 249 test case doctest
ctest --preset debug                         # hoặc chạy test qua CTest
build\debug\bin\oop_game.exe                 # chạy game (bản debug có cửa sổ console)

cmake --preset release
cmake --build --preset release
build\release\bin\oop_game.exe               # bản release: không có cửa sổ console

cd build\release; cpack                      # -> dist\OOPCardGame-win64.zip
```

- Thư mục build nằm trong `build/<preset>/`. Game chạy trong `build/<preset>/bin/`; `data/` và `assets/` được chép cạnh `oop_game.exe` mỗi lần build.
- Exe link tĩnh (`-static`), không cần DLL của MinGW.
- Gói ZIP `dist/OOPCardGame-win64.zip` gồm `oop_game.exe`, `data/`, `assets/`, `README.md` và `licenses/`. Giải nén ra rồi chạy `oop_game.exe` là chơi được.
- Mức cảnh báo: `-Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor -Woverloaded-virtual`, mã của nhóm không có cảnh báo nào.

Đường dẫn repo có dấu cách. CMake + Ninja xử lý được, nhưng nếu một bước nào đó lỗi vì dấu cách thì dùng `subst R: "<đường dẫn repo>"` rồi build từ `R:\`.

## 4. Cách chơi

| Thao tác | Chuột | Bàn phím |
|---|---|---|
| Đánh bài | Kéo lá bài và thả lên quái (bài tấn công đơn mục tiêu) hoặc thả lên vùng phía trên tay bài (bài không cần mục tiêu). Thả chỗ khác thì hủy. | Phím `1`–`9` chọn lá thứ n, sau đó bấm vào quái, hoặc `Enter` với bài không cần mục tiêu. |
| Dùng bình thuốc | Bấm ô thuốc; bình cần mục tiêu thì bấm tiếp vào quái. | |
| Hủy chọn / kéo | Chuột phải | `ESC` |
| Kết thúc lượt | Nút *Kết thúc lượt* | `E` |
| Tạm dừng | | `ESC` (trên Bản đồ, Trận đấu, Trạm nghỉ, Cửa hàng, Sự kiện) |
| Xác nhận *Tiếp tục* | Nút | `Enter` (màn Sự kiện, Trạm nghỉ, Kết quả) |
| Chụp màn hình | | `F12`, ảnh lưu vào `screenshots/` cạnh exe |

Lá bài không đủ năng lượng được vẽ mờ. Di chuột lên trạng thái (Weak, Vulnerable, Strength) để xem giải thích. Thông số của tooltip lấy từ `config.json`.

Khi trận đấu đang diễn hoạt cảnh (sát thương, banner lượt, Boss chuyển pha), thao tác tạm bị khóa. Tốc độ hoạt cảnh chỉnh trong *Cài đặt*.

*Về menu chính* hoặc *Thoát* giữa chừng một tầng sẽ mất phần chơi của tầng đó. Lần lưu gần nhất là lúc bắt đầu tầng, và game có hỏi xác nhận trước.

## 5. Cấu trúc thư mục (3 tầng, phụ thuộc một chiều)

```
OOP Game/
├─ CMakeLists.txt, CMakePresets.json, cmake/Raylib.cmake
├─ core/                    Game.Core (game::core): luật chơi thuần C++, không JSON, không raylib
│  ├─ include/game/core/    Combatant, Player, Enemy, Card, ICardEffect, IEnemyAI, CombatEngine, DeckManager,
│  │  │                     StatusEffect, IBattleState, IBattleCommand, ICombatObserver, Relic, Potion
│  │  ├─ effects/  ai/  statuses/  states/      các Strategy / State cụ thể
│  │  └─ run/               RunSession, StageNode, Shop, TreasureEvent, RestSiteVisit, RewardService, ...
│  └─ src/
├─ infrastructure/          Game.Infrastructure (game::infra): đọc JSON, Factory, ISaveRepository ← SaveManager, SettingsStore
├─ presentation/
│  ├─ app/                  game::app: scene stack, controller, StageFlow, BattleHUDView (không dùng raylib, có test)
│  └─ raylib/               game::ui: GameApp, SceneLoader, scenes/, widgets/, RAII cho font/âm thanh -> oop_game.exe
├─ data/                    cards, enemies, relics, potions, stages, config, settings.default (.json)
├─ assets/                  fonts/ (Be Vietnam Pro + OFL), sfx/ (.wav CC0)
├─ tests/                   core/ run/ infra/ app/ + fixtures/ + support/ (doctest)
├─ tools/                   balance_sim/ (bot tự chơi), gen_uml.py (sơ đồ lớp), gen_sfx.py (âm thanh)
├─ third_party/             nlohmann/json.hpp, doctest/doctest.h (kèm giấy phép)
└─ docs/                    OOP-MAPPING.md, uml/, screenshots/
```

Chiều phụ thuộc: `presentation/raylib` → `presentation/app` → `infrastructure` → `core`. CMake ép chiều này:
- `game_core` không link JSON hay raylib.
- `nlohmann_json` chỉ link PRIVATE vào `game_infra`.
- Chỉ `oop_game` link raylib.

## 6. Dữ liệu JSON: "không có luật ẩn" (§5.3)

| Tệp | Nội dung |
|---|---|
| `data/config.json` | Chỉ số người chơi, bộ bài khởi đầu, số bài rút/lượt, giới hạn tay bài, hệ số Weak (×0.75) / Vulnerable (×1.5), thưởng sau trận, giá cửa hàng, % hồi máu ở trạm nghỉ, công thức điểm. |
| `data/cards.json` | 21 lá bài: chi phí 0–2, loại, độ hiếm, danh sách hiệu ứng của bản thường và bản "+". |
| `data/enemies.json` | 6 loại quái: HP, các đòn (hiệu ứng + ý định) và AI (`sequence`, `weightedRandom`, `phased`). |
| `data/relics.json`, `data/potions.json` | 8 Di vật (thời điểm kích hoạt + hiệu ứng), 6 bình thuốc. |
| `data/stages.json` | 10 tầng: loại nút, quái, lựa chọn của rương (kèm nhãn nút, vd. `"Nhận {value} Vàng"`), số hàng ở cửa hàng. |
| `data/settings.default.json` | Âm lượng, tốc độ hiệu ứng mặc định và các tốc độ được phép. |

- Trong `config.json`:
  - Khóa `_comment` ghi rõ giá trị nào lấy từ đặc tả.
  - Mảng `_proposals` liệt kê các giá trị **nhóm đề xuất** vì đặc tả không nêu: số ô thuốc, bình thuốc khởi đầu, số bài rút/lượt, giới hạn tay, thưởng, giá, điểm.
- Thêm hiệu ứng hoặc kiểu AI mới chỉ cần một lớp C++ mới và một dòng đăng ký (`EffectRegistry`/`AiRegistry`). Thêm quái, bài hoặc relic mới chỉ cần sửa JSON.
- Toàn bộ dữ liệu được kiểm tra khi khởi động: kiểu, khoảng giá trị, id trùng, tham chiếu id, loại hiệu ứng/AI. Lỗi thì hiện màn hình báo lỗi nêu tệp và vị trí.

## 7. Tệp lưu

- `save.json` và `settings.json` nằm **cạnh `oop_game.exe`**. Hãy giải nén game vào thư mục có quyền ghi.
- `save.json` được ghi:
  - ngay khi bắt đầu lượt chơi mới;
  - sau mỗi tầng hoàn thành (Auto-Save, §4.3).
- `save.json` lưu: seed, tầng hiện tại, HP/MaxHP, Vàng, bộ bài (kèm trạng thái nâng cấp), Di vật, bình thuốc, thống kê.
- Cách ghi an toàn: ghi ra tệp tạm rồi đổi tên, nên tắt máy giữa chừng không làm hỏng save.
- `save.json` **bị xóa khi lượt chơi kết thúc** (thua, hoặc thắng Boss), vì không còn gì để tiếp tục.
- Ghi tệp thất bại (ổ đầy, không có quyền): game vẫn chạy tiếp và hiện thông báo *"Không lưu được tiến trình"*.
- `settings.json` lưu âm lượng và tốc độ hiệu ứng. Tệp hỏng thì dùng giá trị mặc định.

## 8. Kiểm thử và cân bằng

- **249 test case doctest** (`build\<preset>\bin\game_tests.exe`):
  - `tests/core`: sát thương, trạng thái, hiệu ứng bài, chồng bài, AI, engine.
  - `tests/run`: tiến trình, cửa hàng, trạm nghỉ, thưởng, kho báu.
  - `tests/infra`: nạp JSON và các tệp lỗi trong `tests/fixtures`, factory, lưu/đọc save, settings.
  - `tests/app`: scene stack, controller, kéo-thả, StageFlow.
  - Có test chạy trọn một lượt chơi 10 tầng không cần cửa sổ, đi qua đúng các controller và scene stack của game.
- **`balance_sim`** (`build\debug\bin\balance_sim.exe [runs=500] [firstSeed=1] [dataDir]`):
  - Một bot tham lam tự chơi trọn các lượt với dữ liệu thật, rồi in tỉ lệ thắng và tầng thường bị thua.
  - Theo lần chạy gần nhất của nhóm, bot thắng khoảng 89,6%.
  - Dùng sau mỗi lần sửa số liệu trong JSON.

## 9. Quyết định thiết kế và các điểm đặc tả mâu thuẫn đã xử lý

| Điểm trong đặc tả | Cách xử lý |
|---|---|
| Boss pha 2: "+4 Strength" và "đánh 20 dmg" (§5.1 #7, UC05) | Đòn cơ bản 20, cộng Strength 4 = **24 sát thương mỗi đòn** (trước Weak/Vulnerable). Chuyển pha một lần, xét ở đầu lượt của Boss khi HP ≤ 75. |
| Cửa hàng: §4.2 "5 thẻ bài, 2 Relic, xóa bài" và UC08 "5 thẻ bài, 2 Potion, xóa bài" | Bán **5 thẻ bài + 2 bình thuốc + 2 Di vật + xóa bài**, thỏa cả hai. Số lượng nằm trong `stages.json`. |
| Kho báu: §4.2 "Relic khởi đầu" và UC08 "Relic ngẫu nhiên" | 1 **Di vật ngẫu nhiên thuộc nhóm khởi đầu** (`tier: starter`) hoặc **50 Vàng**, chọn đúng 1 lần rồi bấm *Tiếp tục*. |
| Cultist "+2 Strength mỗi lượt", đánh "5 + Strength" | Lượt 1 buff +2. Từ lượt 2, mỗi đòn gây 5 + Strength rồi tự +2 Strength, nên sát thương là **7 / 9 / 11 / …** |
| UC04 yêu cầu có ≥ 1 bình thuốc nhưng đặc tả không cho bình khởi đầu | Người chơi bắt đầu với **1 Bình Máu** (`startingPotions`, có trong `_proposals`), có 3 ô thuốc. |
| Không nói số phận `save.json` sau khi kết thúc lượt chơi | **Xóa save** khi thua hoặc thắng Boss. Nút *Tiếp tục* bị tắt. |
| 6 loại quái có hành vi khác nhau | Không viết lớp con cho từng quái. Dùng **3 AI tổng quát chạy theo dữ liệu**: `SequenceAI`, `WeightedRandomAI`, `PhasedAI` (Boss = 2 AI con + ngưỡng HP). |
| §5.2 #13 và UC06 nêu trạng thái Victory/Defeat, nhưng §7.1 chỉ có 2 trạng thái lượt | Thêm **`VictoryState`, `DefeatState`**. `VictoryState` kích hoạt Di vật "sau trận thắng". |
| §7.1 xếp `IBattleState`, các trạng thái, `StageNode`, `RunSession` vào TV2 (Infrastructure & Presentation) | Đặt ở **tầng core**, vì đây là logic thuần mà `CombatEngine` và luật bản đồ dùng trực tiếp. Phần đọc/ghi JSON vẫn ở infrastructure. |
| Thắng Boss: UC06 ghi "về MapScene" | Không có tầng 11, nên hiện bảng tổng kết chiến thắng rồi về menu chính. |
| §6.4 gán Kho báu cho `ShopController` | Thêm `EventController` riêng (SRP). |
| `BattleHUDView` là `MonoBehaviour` của Unity | Tách thành `app::BattleHUDView` (Observer, không dùng raylib, có test) và `ui::BattleHUDRenderer` (chỉ vẽ). |
| Quan hệ §7.2: Enemy → IEnemyAI, RunSession → Card | Trong mã là hợp thành; lý do ở `docs/OOP-MAPPING.md` §8. |
| "Điểm số" (F1.3.2) không có công thức | Điểm = 100/tầng + 20/quái + 50/Elite + 500 khi hạ Boss (`config.json` `score`). |

## 10. Ảnh chụp màn hình

Ảnh nằm trong [`docs/screenshots/`](docs/screenshots/), chụp từ bản build thật của game (1280×720):

| Ảnh | Nội dung |
|---|---|
| ![](docs/screenshots/01-main-menu.png) | **01** Menu chính, chưa có save: nút *Tiếp tục* bị tắt, kèm thông báo (UC01) |
| ![](docs/screenshots/02-main-menu-continue.png) | **02** Menu chính, có save hợp lệ: *Tiếp tục hành trình* bấm được |
| ![](docs/screenshots/03-map.png) | **03** Bản đồ 10 tầng lúc bắt đầu (UC02) |
| ![](docs/screenshots/04-map-progress.png) | **04** Bản đồ giữa chặng: nút đã qua có dấu ✓, nút sau bị khóa |
| ![](docs/screenshots/05-battle-drag.png) | **05** Kéo-thả lá bài lên quái (UC03) |
| ![](docs/screenshots/06-battle-potion-tooltip.png) | **06** Tooltip của ô bình thuốc: Bình Máu, không tốn Năng lượng (UC04) |
| ![](docs/screenshots/07-battle-statuses-block.png) | **07** Trạng thái hiệu ứng (Sức mạnh, Dễ tổn thương), Giáp và ý định của quái; rê chuột lên quái hiện tooltip giải thích (UC05) |
| ![](docs/screenshots/08-reward.png) | **08** Thưởng sau trận: Vàng, chọn 1 trong 3 lá hoặc bỏ qua (UC06) |
| ![](docs/screenshots/09-reward-elite-relic.png) | **09** Thưởng Elite có thêm Di vật |
| ![](docs/screenshots/10-event-treasure.png) | **10** Rương Kho Báu Cổ: Di vật hoặc 50 Vàng (UC08) |
| ![](docs/screenshots/11-rest-site.png) | **11** Trạm nghỉ: Nghỉ ngơi / Rèn bài (UC07) |
| ![](docs/screenshots/12-rest-smith.png) | **12** Chọn lá bài để rèn: rê chuột lên lá bài hiện bản sau khi nâng cấp |
| ![](docs/screenshots/13-rest-done.png) | **13** Sau khi hành động: kết quả (*Đã nâng cấp: Bash+* / *Đã hồi X HP*) và nút *Tiếp tục* |
| ![](docs/screenshots/14-pause.png) | **14** Tạm dừng (F1.1.2) |
| ![](docs/screenshots/15-settings.png) | **15** Cài đặt âm lượng, tốc độ hiệu ứng (F1.1.3) |
| ![](docs/screenshots/16-deck-view.png) | **16** Xem bộ bài (MasterDeck) |
| ![](docs/screenshots/17-shop-not-enough-gold.png) | **17** Cửa hàng, giao dịch bị từ chối: *"Không đủ Vàng"*; giá không đủ tiền tô đỏ, ô Xóa bài đã dùng (UC08) |
| ![](docs/screenshots/18-result-defeat.png) | **18** Thua trận: bảng tổng kết hành trình (UC06) |
| ![](docs/screenshots/19-result-victory.png) | **19** Hạ Boss: tổng kết chiến thắng |
| ![](docs/screenshots/20-error.png) | **20** Màn hình báo lỗi khi thiếu hoặc sai tệp dữ liệu JSON: tên tệp, JSON pointer và lý do bằng tiếng Việt (F1.3.3) |
| ![](docs/screenshots/21-battle-boss-phase2.png) | **21** Boss Chúa Tể Hắc Ám ở pha 2 (Cuồng nộ): nhận Sức mạnh 4, ý định tấn công 24 |

## 11. Giấy phép bên thứ ba

| Thành phần | Giấy phép | Tệp |
|---|---|---|
| raylib 6.2 | zlib/libpng | `licenses/raylib-zlib-LICENSE.txt` trong gói ZIP (bản gốc trong mã nguồn raylib được tải về) |
| nlohmann/json 3.12.0 | MIT | `third_party/nlohmann/LICENSE.MIT` |
| doctest 2.5.3 | MIT | `third_party/doctest/LICENSE.txt` |
| Be Vietnam Pro (font) | SIL Open Font License 1.1 | `assets/fonts/OFL.txt` |
| Âm thanh `assets/sfx/*.wav` | CC0 1.0 (tự tổng hợp bằng `tools/gen_sfx.py`) | `assets/sfx/LICENSE.txt` |
