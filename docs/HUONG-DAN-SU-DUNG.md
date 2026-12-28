# Hướng dẫn sử dụng — Hiệp Sĩ Thép

*Hiệp Sĩ Thép* là game thẻ bài theo lượt: bạn leo 10 tầng, mỗi tầng là một trận đấu, một rương báu, một lửa trại hoặc một cửa hàng, và tầng cuối là Trùm *Chúa Tể Hắc Ám*. Tài liệu này hướng dẫn cài đặt, cách chơi, và có bảng tra mọi lá bài, kẻ địch, Di vật, bình thuốc.

Các bảng số liệu ở mục 5 được sinh tự động từ các tệp `data/*.json` của game, nên luôn khớp với bản game đi kèm.

## Mục lục

1. [Chạy game](#1-chạy-game)
2. [Đi qua từng màn hình](#2-đi-qua-từng-màn-hình)
3. [Điều khiển](#3-điều-khiển)
4. [Luật chơi tóm tắt](#4-luật-chơi-tóm-tắt)
5. [Bảng tra cứu](#5-bảng-tra-cứu)
6. [Cài đặt](#6-cài-đặt)
7. [Tệp lưu và cách chơi lại từ đầu](#7-tệp-lưu-và-cách-chơi-lại-từ-đầu)
8. [Xử lý sự cố](#8-xử-lý-sự-cố)
9. [Chế độ kịch bản (nâng cao)](#9-chế-độ-kịch-bản-nâng-cao)
10. [Build từ mã nguồn](#10-build-từ-mã-nguồn)

---

## 1. Chạy game

Yêu cầu: Windows 10 hoặc 11, 64-bit. Không cần cài đặt gì thêm.

1. Giải nén `OOPCardGame-win64.zip` vào một thư mục **có quyền ghi**, ví dụ `D:\Games\`. Không nên giải nén vào `C:\Program Files`, vì game cần ghi tệp lưu cạnh tệp chạy.
2. Mở thư mục `OOPCardGame-win64` vừa giải nén và chạy `oop_game.exe`.

Trong thư mục có:

| Mục | Vai trò |
|---|---|
| `oop_game.exe` | Tệp chạy game. Không cần DLL nào đi kèm. |
| `data\` | Dữ liệu luật chơi (các tệp JSON). Phải nằm cạnh `oop_game.exe`. |
| `assets\` | Phông chữ, âm thanh, hình ảnh. Phải nằm cạnh `oop_game.exe`. |
| `licenses\` | Giấy phép của các thư viện và tài nguyên bên thứ ba. |
| `README.md` | Giới thiệu dự án. |

Khi chơi, game tự tạo thêm `save.json` (tiến trình), `settings.json` (cài đặt) và thư mục `screenshots\` (nếu bạn chụp màn hình) ở cùng chỗ.

Cửa sổ game kéo đổi cỡ được; hình ảnh tự co giãn và giữ đúng tỉ lệ. Nhấn `F11` để bật hoặc tắt toàn màn hình.

Lần đầu chạy, Windows SmartScreen có thể hiện cảnh báo vì tệp chạy không có chữ ký số. Chọn *More info* → *Run anyway* để tiếp tục.

## 2. Đi qua từng màn hình

Ảnh minh họa chụp từ bản build thật của game ở cỡ 1280×720.

### 2.1. Menu chính

![Menu chính khi chưa có tệp lưu](screenshots/01-main-menu.png)

- **Chơi mới:** bắt đầu từ tầng 1 với bộ bài khởi đầu. Nếu đang có tiến trình cũ, tiến trình đó sẽ bị thay bằng lượt chơi mới.
- **Tiếp tục hành trình:** chỉ bấm được khi có tệp lưu hợp lệ. Nếu không có tệp lưu, hoặc tệp bị hỏng, nút bị tắt và game hiện thông báo gợi ý chọn *Chơi mới* (ảnh trên).
- **Cài đặt**, **Thoát**.

Góc dưới màn hình nhắc hai phím tắt dùng được ở mọi nơi: `F11` (toàn màn hình) và `F12` (chụp màn hình).

![Menu chính khi đã có tệp lưu](screenshots/02-main-menu-continue.png)

### 2.2. Bản đồ

![Bản đồ lúc bắt đầu](screenshots/03-map.png)

Bản đồ là một đường 10 tầng. Chỉ **tầng hiện tại** (nút đang phát sáng) bấm vào được. Tầng đã qua có dấu tích; các tầng phía sau có hình ổ khóa. Bấm vào tầng bị khóa hoặc đã xong thì game từ chối và giữ nguyên màn hình. Rê chuột lên một nút để xem tầng đó có gì.

![Bản đồ giữa chặng](screenshots/04-map-progress.png)

Thanh trên cùng cho biết máu, Vàng, tầng hiện tại, các ô bình thuốc và Di vật đang có. Hai nút góc dưới phải mở *Xem bộ bài* và *Tạm dừng* (phím `ESC`).

### 2.3. Trận đấu

![Kéo một lá bài lên kẻ địch](screenshots/05-battle-drag.png)

Những thứ cần nhìn trong một trận:

| Vị trí trên màn hình | Là gì |
|---|---|
| Thanh trên cùng | Máu, Vàng, tầng đang chơi, Di vật đang có, lượt thứ mấy, và nhắc phím tắt. |
| Góc trên trái | Các **ô bình thuốc**. |
| Giữa, bên trái | Nhân vật của bạn, kèm thanh máu; số trong hình khiên là **Giáp**; hàng biểu tượng bên dưới là các **trạng thái**. |
| Giữa, bên phải | Kẻ địch. Biểu tượng và con số phía trên đầu là **ý định**: lượt tới nó sẽ làm gì (đánh bao nhiêu, mấy đòn, phòng thủ, cường hóa hay gây suy yếu). |
| Phía dưới, giữa | **Tay bài**, xòe hình quạt. Số trong vòng tròn ở góc lá bài là năng lượng phải trả. Số nhỏ phía trên mỗi lá là phím số để chọn lá đó. Lá không đủ năng lượng để đánh được vẽ tối đi. |
| Góc dưới trái | Quả cầu **năng lượng** (còn lại / tối đa) và **chồng rút** kèm số lá. |
| Góc dưới phải | Nút **Kết thúc lượt**, **chồng bỏ** và **chồng loại** kèm số lá. |

Đánh bài: kéo lá bài và thả lên kẻ địch (với bài cần mục tiêu), hoặc thả lên vùng phía trên tay bài (với bài không cần mục tiêu). Khi kéo bài cần mục tiêu, một **mũi tên** chỉ từ lá bài tới con trỏ, và kẻ địch đang được nhắm có khung đánh dấu (ảnh trên). Thả ở chỗ khác thì lá bài quay về tay.

![Chú giải của ô bình thuốc](screenshots/06-battle-potion-tooltip.png)

Dùng bình thuốc: bấm vào ô thuốc. Bình cần mục tiêu thì bấm tiếp vào một kẻ địch. Dùng bình **không tốn năng lượng**, nhưng chỉ dùng được trong lượt của bạn.

![Trạng thái, Giáp và ý định](screenshots/07-battle-statuses-block.png)

Rê chuột lên một trạng thái (Sức mạnh, Yếu, Dễ tổn thương), lên kẻ địch, hoặc lên một chồng bài để xem giải thích.

![Trùm ở pha 2](screenshots/21-battle-boss-phase2.png)

Ở tầng 10, khi máu của Trùm xuống tới ngưỡng, nó chuyển sang **pha 2 — Cuồng nộ**: nhận thêm Sức mạnh và đổi bộ chiêu. Game hiện banner báo, hình Trùm đổi sang dạng bốc lửa và có hào quang đỏ.

Khi game đang diễn hoạt cảnh (số sát thương, banner lượt, Trùm đổi pha), thao tác tạm bị khóa. Muốn nhanh hơn, tăng tốc độ hoạt ảnh trong *Cài đặt*.

### 2.4. Phần thưởng sau trận

![Thưởng sau trận thường](screenshots/08-reward.png)

Thắng trận, bạn nhận Vàng và được **chọn 1 trong 3 lá bài** để thêm vào bộ bài. Có thể bấm **Bỏ qua thẻ thưởng** nếu không muốn lá nào (bộ bài gọn thường mạnh hơn). Bấm *Tiếp tục* để về bản đồ; lúc này game tự lưu.

![Thưởng Tinh anh có thêm Di vật](screenshots/09-reward-elite-relic.png)

Thắng quái Tinh anh (tầng 6) được thêm 1 Di vật.

### 2.5. Rương kho báu (tầng 3)

![Rương Kho Báu Cổ](screenshots/10-event-treasure.png)

Chọn **một** trong hai ô: nhận Di vật đang hiện (ô ghi rõ tên và tác dụng), hoặc nhận Vàng. Chọn xong bấm *Tiếp tục*.

### 2.6. Trạm nghỉ — lửa trại (tầng 5 và 9)

![Lửa trại](screenshots/11-rest-site.png)

Chỉ được làm **một** trong hai việc:

- **Nghỉ ngơi:** hồi máu theo phần trăm máu tối đa (không vượt quá máu tối đa). Ô này ghi sẵn số máu sẽ hồi.
- **Rèn bài:** chọn một lá chưa nâng cấp để nâng lên bản "+". Rê chuột lên lá bài để xem trước bản nâng cấp. Nếu mọi lá đều đã nâng cấp, nút này bị làm mờ.

![Chọn lá để rèn](screenshots/12-rest-smith.png)

![Sau khi đã chọn](screenshots/13-rest-done.png)

### 2.7. Cửa hàng (tầng 7)

![Cửa hàng báo không đủ Vàng](screenshots/17-shop-not-enough-gold.png)

Cửa hàng bán thẻ bài, bình thuốc, Di vật và dịch vụ **Xóa bài** (bỏ hẳn một lá khỏi bộ bài, mỗi lần ghé chỉ dùng được một lần). Giá của món bạn chưa đủ tiền mua được tô đỏ; cố mua sẽ hiện *"Không đủ Vàng"* và không mất gì. Bấm **Rời cửa hàng** để về bản đồ.

### 2.8. Tạm dừng, xem bộ bài, cài đặt

![Tạm dừng](screenshots/14-pause.png)

Nhấn `ESC` ở Bản đồ, Trận đấu, Trạm nghỉ, Cửa hàng hoặc Sự kiện để tạm dừng. Game bên dưới đứng yên. Từ đây có thể *Tiếp tục*, *Xem bộ bài*, vào *Cài đặt*, *Về Menu chính* hoặc *Thoát*.

*Về Menu chính* và *Thoát* giữa chừng một tầng sẽ **mất phần đang chơi của tầng đó** (lần lưu gần nhất là lúc bắt đầu tầng). Game hỏi xác nhận trước.

![Xem bộ bài](screenshots/16-deck-view.png)

![Cài đặt](screenshots/15-settings.png)

### 2.9. Kết thúc hành trình

![Thua trận](screenshots/18-result-defeat.png)

Hết máu là thua: game hiện bảng tổng kết (số tầng đã vượt, kẻ địch đã hạ, bộ bài, điểm số) và nút về menu chính. Tệp lưu bị xóa, lần sau phải *Chơi mới*.

![Chiến thắng](screenshots/19-result-victory.png)

Hạ được Trùm ở tầng 10 là hoàn thành hành trình. Tệp lưu cũng được xóa.

### 2.10. Màn hình báo lỗi dữ liệu

![Màn hình báo lỗi](screenshots/20-error.png)

Nếu một tệp trong `data\` bị thiếu hoặc bị sửa sai, game không sập mà hiện màn hình này, nêu tên tệp, vị trí và lý do. Cách khắc phục ở mục 8.

## 3. Điều khiển

### 3.1. Trong trận đấu

| Việc muốn làm | Chuột | Bàn phím |
|---|---|---|
| Đánh bài cần mục tiêu | Kéo lá bài, thả lên kẻ địch | Phím `1`–`9` chọn lá thứ n trên tay (tính từ trái), rồi bấm chuột vào kẻ địch |
| Đánh bài không cần mục tiêu | Kéo lá bài, thả lên vùng phía trên tay bài | Phím `1`–`9` chọn lá, rồi `Enter` (hoặc bấm chuột vào vùng phía trên tay bài) |
| Đổi lá đang chọn | | Nhấn một phím số khác |
| Dùng bình thuốc | Bấm ô thuốc; bình cần mục tiêu thì bấm tiếp vào kẻ địch | |
| Hủy kéo / hủy chọn / hủy nhắm thuốc | Chuột phải | `ESC` |
| Kết thúc lượt | Nút *Kết thúc lượt* | `E` |
| Xem giải thích | Rê chuột lên trạng thái, kẻ địch, ô thuốc | |

Lưu ý về `ESC` trong trận: nếu đang kéo hoặc đang chọn dở thì `ESC` hủy thao tác đó; nếu không thì `ESC` mở màn *Tạm dừng*.

### 3.2. Các màn hình khác

| Phím | Tác dụng |
|---|---|
| `ESC` | Mở *Tạm dừng* (ở Bản đồ, Trận đấu, Trạm nghỉ, Cửa hàng, Sự kiện); đóng màn đang phủ lên (Tạm dừng, Xem bộ bài, Cài đặt) |
| `Enter` | Thay cho nút *Tiếp tục* ở màn Phần thưởng / Kết quả, Trạm nghỉ, Sự kiện |
| `F11` | Bật / tắt toàn màn hình |
| `F12` | Chụp màn hình; ảnh lưu vào thư mục `screenshots\` cạnh `oop_game.exe` |

Mọi nút trên màn hình đều bấm bằng chuột trái.

## 4. Luật chơi tóm tắt

### 4.1. Một lượt diễn ra thế nào

1. **Đầu lượt của bạn:** Giáp cũ của bạn bị xóa, năng lượng hồi đầy, bạn rút bài. Kẻ địch cho thấy ý định của lượt tới.
2. **Trong lượt:** đánh bài và dùng bình thuốc theo thứ tự tùy ý, miễn là còn đủ năng lượng.
3. **Kết thúc lượt:** bài còn trên tay vào chồng bỏ. Các trạng thái có thời hạn trên người bạn giảm 1.
4. **Lượt kẻ địch:** từng kẻ địch còn sống lần lượt xóa Giáp cũ của nó, thực hiện đúng ý định đã báo, rồi giảm 1 các trạng thái có thời hạn của nó.
5. Quay lại bước 1. Trận kết thúc ngay khi mọi kẻ địch hết máu (thắng) hoặc bạn hết máu (thua).

### 4.2. Năng lượng và bài

- Mỗi lá bài tốn một lượng năng lượng ghi trên lá. Thiếu năng lượng thì không đánh được.
- Năng lượng không dùng hết **không** cộng dồn sang lượt sau.
- Ba loại bài: **Tấn công**, **Kỹ năng**, **Năng lực**.
- Bài đánh xong vào chồng bỏ. Bài có chữ **Tiêu hao**, và mọi bài loại Năng lực, vào chồng loại: không quay lại trong trận này (trận sau vẫn có).
- Khi cần rút mà chồng rút đã hết, chồng bỏ được xáo lại thành chồng rút mới (game báo *"Xáo lại chồng bài bỏ"*).
- Tay bài có giới hạn; đạt giới hạn thì không rút thêm.

### 4.3. Giáp và sát thương

- **Giáp** chặn sát thương trước; phần vượt quá Giáp mới trừ vào máu.
- Giáp chỉ tồn tại tới đầu lượt kế tiếp của chính người có Giáp. Vì vậy Giáp bạn tạo trong lượt mình sẽ đỡ đòn trong lượt kẻ địch ngay sau đó.
- Một số tác dụng làm **mất máu trực tiếp**, bỏ qua Giáp (ví dụ cái giá của lá *Offering*).

### 4.4. Trạng thái

| Trạng thái | Tác dụng | Thời hạn |
|---|---|---|
| **Sức mạnh** | Mỗi đòn tấn công gây thêm sát thương bằng số Sức mạnh. | Hết trận. Không giảm theo lượt. |
| **Yếu** | Gây ít sát thương hơn. | Con số là số lượt còn lại; giảm 1 ở cuối lượt của người mang trạng thái. |
| **Dễ tổn thương** | Nhận nhiều sát thương hơn. | Như trên. |

Sát thương của một đòn = (sát thương gốc + Sức mạnh của bên đánh), nhân hệ số Yếu nếu bên đánh đang Yếu, nhân hệ số Dễ tổn thương nếu bên nhận đang Dễ tổn thương, rồi làm tròn xuống. Hệ số cụ thể ở bảng 5.6. Con số trên ý định của kẻ địch đã tính sẵn các hệ số này: đó là lượng sát thương mỗi đòn bạn sẽ nhận nếu kết thúc lượt ngay (trước khi trừ Giáp). Nếu Dễ tổn thương của bạn sẽ hết ở cuối lượt này thì con số không tính nó nữa.

### 4.5. Ý định của kẻ địch

| Ý định | Nghĩa |
|---|---|
| Tấn công | Sẽ đánh; có ghi sát thương mỗi đòn và số đòn. |
| Phòng thủ | Sẽ tự tạo Giáp. |
| Cường hóa | Sẽ tự tăng sức (ví dụ thêm Sức mạnh). |
| Suy yếu | Sẽ gây Yếu / Dễ tổn thương lên bạn. |
| Tấn công + … | Vừa đánh vừa làm một việc ở trên. |

Kẻ địch luôn làm đúng điều đã báo.

### 4.6. Bình thuốc và Di vật

- **Bình thuốc** dùng một lần, không tốn năng lượng, chỉ dùng trong lượt của bạn. Số ô có hạn; ô đầy thì không mua thêm được.
- **Di vật** có tác dụng bị động suốt hành trình, tự kích hoạt vào thời điểm ghi trong bảng 5.3 (bắt đầu trận, đầu mỗi lượt, sau trận thắng).

### 4.7. Các loại nút trên bản đồ

| Loại nút | Điều xảy ra | Hoàn thành khi |
|---|---|---|
| Quái thường | Đánh 1–2 kẻ địch. | Hạ hết kẻ địch và nhận thưởng xong. |
| Quái Tinh anh | Kẻ địch mạnh; thưởng nhiều Vàng hơn, bài hiếm hơn và 1 Di vật. | Như trên. |
| Trùm cuối | Trùm 2 pha. | Hạ Trùm: hoàn thành hành trình. |
| Sự kiện / Kho báu | Chọn 1 trong các phần thưởng của rương. | Chọn xong, bấm *Tiếp tục*. |
| Trạm nghỉ | Nghỉ ngơi hoặc Rèn bài. | Chọn xong, bấm *Tiếp tục*. |
| Cửa hàng | Mua bán bằng Vàng. | Bấm *Rời cửa hàng*. |

Game tự lưu mỗi khi một tầng hoàn thành.

### 4.8. Vài gợi ý cho người mới

- Đọc ý định trước khi đánh: kẻ địch sắp đánh mạnh thì ưu tiên Giáp; nó sắp phòng thủ hay cường hóa thì dồn sát thương.
- Cultist (tầng 2) mạnh dần mỗi lượt: hạ càng nhanh càng tốt.
- Đánh *Bash* trước các lá tấn công khác để tận dụng Dễ tổn thương.
- Không nhất thiết phải lấy thẻ thưởng. Bộ bài ít lá thì rút được lá mạnh thường xuyên hơn.
- Giữ bình thuốc cho Tinh anh (tầng 6) và Trùm (tầng 10).

## 5. Bảng tra cứu

### 5.1. Thẻ bài

"NL" là năng lượng. Bản "+" có được khi Rèn bài ở trạm nghỉ.

<!-- BEGIN:cards -->

| Tên | Loại | Độ hiếm | Mục tiêu | Giá (NL) | Bản thường | Giá "+" | Bản nâng cấp "+" |
|---|---|---|---|---|---|---|---|
| **Strike** | Tấn công | Cơ bản | 1 kẻ địch | 1 | Gây 6 sát thương. | 1 | Gây 9 sát thương. |
| **Defend** | Kỹ năng | Cơ bản | Không cần mục tiêu | 1 | Nhận 5 Giáp. | 1 | Nhận 8 Giáp. |
| **Bash** | Tấn công | Cơ bản | 1 kẻ địch | 2 | Gây 8 sát thương. Gây 2 Dễ tổn thương. | 2 | Gây 10 sát thương. Gây 3 Dễ tổn thương. |
| **Iron Wave** | Tấn công | Thường | 1 kẻ địch | 1 | Nhận 5 Giáp. Gây 5 sát thương. | 1 | Nhận 7 Giáp. Gây 7 sát thương. |
| **Twin Strike** | Tấn công | Thường | 1 kẻ địch | 1 | Gây 5 sát thương 2 lần. | 1 | Gây 7 sát thương 2 lần. |
| **Cleave** | Tấn công | Thường | Mọi kẻ địch (không cần chọn) | 1 | Gây 8 sát thương lên MỌI kẻ địch. | 1 | Gây 11 sát thương lên MỌI kẻ địch. |
| **Pommel Strike** | Tấn công | Thường | 1 kẻ địch | 1 | Gây 9 sát thương. Rút 1 lá. | 1 | Gây 10 sát thương. Rút 2 lá. |
| **Shrug It Off** | Kỹ năng | Thường | Không cần mục tiêu | 1 | Nhận 8 Giáp. Rút 1 lá. | 1 | Nhận 11 Giáp. Rút 1 lá. |
| **Quick Jab** | Tấn công | Thường | 1 kẻ địch | 0 | Gây 4 sát thương. | 0 | Gây 6 sát thương. |
| **Clothesline** | Tấn công | Thường | 1 kẻ địch | 2 | Gây 12 sát thương. Gây 2 Yếu. | 2 | Gây 14 sát thương. Gây 3 Yếu. |
| **Hút Máu** | Tấn công | Ít gặp | 1 kẻ địch | 1 | Gây 6 sát thương. Hồi HP bằng lượng máu kẻ địch mất. | 1 | Gây 9 sát thương. Hồi HP bằng lượng máu kẻ địch mất. |
| **Uppercut** | Tấn công | Ít gặp | 1 kẻ địch | 2 | Gây 13 sát thương. Gây 1 Yếu, 1 Dễ tổn thương. | 2 | Gây 13 sát thương. Gây 2 Yếu, 2 Dễ tổn thương. |
| **Iron Skin** | Kỹ năng | Ít gặp | Không cần mục tiêu | 2 | Nhận 12 Giáp. | 2 | Nhận 16 Giáp. |
| **Seeing Red** | Kỹ năng | Ít gặp | Không cần mục tiêu | 1 | Nhận 2 Năng lượng. Tiêu hao. | 0 | Nhận 2 Năng lượng. Tiêu hao. |
| **Battle Trance** | Kỹ năng | Ít gặp | Không cần mục tiêu | 0 | Rút 3 lá. | 0 | Rút 4 lá. |
| **Inflame** | Năng lực | Ít gặp | Không cần mục tiêu | 1 | Nhận 2 Sức mạnh. Tiêu hao. | 1 | Nhận 3 Sức mạnh. Tiêu hao. |
| **Intimidate** | Kỹ năng | Ít gặp | Mọi kẻ địch (không cần chọn) | 0 | Gây 1 Yếu lên MỌI kẻ địch. Tiêu hao. | 0 | Gây 2 Yếu lên MỌI kẻ địch. Tiêu hao. |
| **Bludgeon** | Tấn công | Hiếm | 1 kẻ địch | 2 | Gây 24 sát thương. | 2 | Gây 32 sát thương. |
| **Impervious** | Kỹ năng | Hiếm | Không cần mục tiêu | 2 | Nhận 30 Giáp. Tiêu hao. | 2 | Nhận 40 Giáp. Tiêu hao. |
| **Offering** | Kỹ năng | Hiếm | Không cần mục tiêu | 0 | Mất 6 HP. Nhận 2 Năng lượng. Rút 3 lá. Tiêu hao. | 0 | Mất 6 HP. Nhận 2 Năng lượng. Rút 5 lá. Tiêu hao. |
| **Reaper** | Tấn công | Hiếm | Mọi kẻ địch (không cần chọn) | 2 | Gây 4 sát thương lên MỌI kẻ địch. Hồi HP bằng tổng máu mất. Tiêu hao. | 2 | Gây 5 sát thương lên MỌI kẻ địch. Hồi HP bằng tổng máu mất. Tiêu hao. |

Tổng cộng 21 lá.

<!-- END:cards -->

### 5.2. Kẻ địch

<!-- BEGIN:enemies -->

| Kẻ địch | Hạng | HP | Các đòn (ý định): tác dụng | Cách chọn đòn |
|---|---|---|---|---|
| **Slime Nhỏ** | Thường | 30 | *Húc* (Tấn công): gây 6 sát thương<br>*Hóa cứng* (Phòng thủ): nhận 5 Giáp | Lặp: Húc → Hóa cứng |
| **Cultist** | Thường | 40 | *Nghi lễ* (Cường hóa): tự nhận 2 Sức mạnh<br>*Đòn Hắc Ám* (Tấn công + Cường hóa): gây 5 sát thương, tự nhận 2 Sức mạnh | Mở đầu: Nghi lễ; sau đó lặp: Đòn Hắc Ám |
| **Goblin Trinh Sát** | Thường | 22 | *Đâm liên hoàn* (Tấn công): gây 3 sát thương × 2 đòn<br>*Chơi bẩn* (Suy yếu): gây 1 Yếu lên người chơi | Ngẫu nhiên: Đâm liên hoàn (trọng số 70), Chơi bẩn (trọng số 30); không dùng một đòn quá 2 lần liên tiếp |
| **Pháp Sư Độc Dược** | Thường | 65 | *Lời nguyền độc* (Suy yếu): gây 2 Yếu lên người chơi, gây 2 Dễ tổn thương lên người chơi<br>*Tia độc* (Tấn công): gây 8 sát thương | Lặp: Lời nguyền độc → Tia độc → Tia độc |
| **Hiệp Sĩ Hắc Ám** | Tinh anh | 75 | *Chém nặng* (Tấn công): gây 12 sát thương<br>*Thủ thép* (Phòng thủ): nhận 12 Giáp | Lặp: Chém nặng → Thủ thép |
| **Chúa Tể Hắc Ám** | Trùm | 150 | *Hắc Kiếm* (Tấn công): gây 14 sát thương<br>*Tường Bóng Tối* (Phòng thủ): nhận 15 Giáp<br>*Cuồng Nộ* (Tấn công): gây 20 sát thương | Pha 1: Lặp: Hắc Kiếm → Tường Bóng Tối. Khi HP ≤ 75 sang pha 2 (tự nhận 4 Sức mạnh): Lặp: Cuồng Nộ → Cuồng Nộ → Tường Bóng Tối |

<!-- END:enemies -->

Sát thương trong bảng là sát thương gốc, chưa cộng Sức mạnh và chưa nhân hệ số trạng thái. Ví dụ Trùm ở pha 2 có 4 Sức mạnh nên đòn *Cuồng Nộ* gây 20 + 4 = 24.

### 5.3. Di vật

<!-- BEGIN:relics -->

| Di vật | Nhóm | Kích hoạt | Tác dụng |
|---|---|---|---|
| **Máu Quỷ** | Khởi đầu | Sau trận thắng | Hồi 6 HP sau mỗi trận thắng. |
| **Bùa Sức Mạnh** | Khởi đầu | Bắt đầu trận | Nhận 1 Sức mạnh khi bắt đầu trận. |
| **Mỏ Neo Sắt** | Khởi đầu | Bắt đầu trận | Nhận 10 Giáp khi bắt đầu trận. |
| **Túi Chuẩn Bị** | Thường | Bắt đầu trận | Rút thêm 2 lá khi bắt đầu trận. |
| **Lọ Máu** | Thường | Bắt đầu trận | Hồi 2 HP khi bắt đầu trận. |
| **Trống Trận** | Thường | Bắt đầu trận | Gây 1 Dễ tổn thương lên MỌI kẻ địch khi bắt đầu trận. |
| **Đèn Lồng** | Ít gặp | Bắt đầu trận | Nhận 1 Năng lượng khi bắt đầu trận. |
| **Khiên Đồng** | Ít gặp | Đầu mỗi lượt | Nhận 3 Giáp đầu mỗi lượt. |

<!-- END:relics -->

Rương ở tầng 3 cho Di vật nhóm *Khởi đầu*. Di vật của Tinh anh và của cửa hàng thuộc các nhóm còn lại.

### 5.4. Bình thuốc

<!-- BEGIN:potions -->

| Bình thuốc | Độ hiếm | Mục tiêu | Tác dụng |
|---|---|---|---|
| **Bình Máu** | Thường | Không cần mục tiêu | Hồi 20 HP. |
| **Bình Năng Lượng** | Thường | Không cần mục tiêu | Nhận 2 Năng lượng ngay lập tức. |
| **Bình Lửa** | Thường | 1 kẻ địch | Gây 20 sát thương lên 1 kẻ địch. |
| **Bình Giáp** | Thường | Không cần mục tiêu | Nhận 12 Giáp. |
| **Bình Suy Nhược** | Thường | 1 kẻ địch | Gây 3 Yếu lên 1 kẻ địch. |
| **Bình Sức Mạnh** | Ít gặp | Không cần mục tiêu | Nhận 2 Sức mạnh. |

<!-- END:potions -->

### 5.5. Mười tầng

<!-- BEGIN:stages -->

| Tầng | Loại nút | Tên | Nội dung |
|---|---|---|---|
| 1 | Quái thường | Slime Nhỏ | 1× Slime Nhỏ (30 HP) |
| 2 | Quái thường | Cultist | 1× Cultist (40 HP) |
| 3 | Sự kiện / Kho báu | Rương Kho Báu Cổ | Chọn 1: 1 Di vật ngẫu nhiên nhóm Khởi đầu hoặc 50 Vàng |
| 4 | Quái thường | Goblin Trinh Sát | 2× Goblin Trinh Sát (22 HP) |
| 5 | Trạm nghỉ | Lửa trại giữa chặng | Nghỉ ngơi hoặc Rèn bài |
| 6 | Quái Tinh anh | Hiệp Sĩ Hắc Ám | 1× Hiệp Sĩ Hắc Ám (75 HP) |
| 7 | Cửa hàng | Thương nhân | 5 thẻ bài, 2 bình thuốc, 2 Di vật, dịch vụ xóa bài |
| 8 | Quái thường | Pháp Sư Độc Dược (Khó) | 1× Pháp Sư Độc Dược (65 HP) |
| 9 | Trạm nghỉ | Lửa trại trước cổng Boss | Nghỉ ngơi hoặc Rèn bài |
| 10 | Trùm cuối | Chúa Tể Hắc Ám | 1× Chúa Tể Hắc Ám (150 HP) |

<!-- END:stages -->

### 5.6. Thông số chung

<!-- BEGIN:config -->

| Thông số | Giá trị (từ `data/config.json`) |
|---|---|
| Máu tối đa (MaxHP) | 80 |
| Năng lượng mỗi lượt | 3 |
| Vàng khởi đầu | 99 |
| Bộ bài khởi đầu | 5 Strike + 4 Defend + 1 Bash |
| Số ô bình thuốc | 3 |
| Bình thuốc khởi đầu | Bình Máu |
| Số bài rút đầu mỗi lượt | 5 |
| Giới hạn bài trên tay | 10 |
| Yếu (Weak) | gây ít hơn 25% sát thương (×0.75) |
| Dễ tổn thương (Vulnerable) | nhận thêm 50% sát thương (×1.5) |
| Trạm nghỉ: Nghỉ ngơi | hồi 30% MaxHP |
| Thưởng quái thường | 10–20 Vàng; chọn 1 trong 3 lá |
| Thưởng Tinh anh | 25–35 Vàng; chọn 1 trong 3 lá (ít nhất 1 lá Hiếm); 1 Di vật nhóm Thường/Ít gặp |
| Thưởng Trùm | 100 Vàng |
| Giá thẻ bài (Vàng) | Thường 50, Ít gặp 75, Hiếm 150 |
| Giá bình thuốc (Vàng) | Thường 50, Ít gặp 75 |
| Giá Di vật (Vàng) | Thường 150, Ít gặp 200 |
| Phí xóa bài (Vàng) | 75 |
| Bộ bài tối thiểu để được xóa | phải còn nhiều hơn 5 lá |
| Điểm số | 100/tầng + 20/kẻ địch + 50/Tinh anh + 500 khi hạ Trùm |

<!-- END:config -->

## 6. Cài đặt

Mở từ Menu chính hoặc từ màn Tạm dừng.

<!-- BEGIN:settings -->

| Mục | Mặc định | Giá trị cho phép |
|---|---|---|
| Âm lượng | 80% | 0%–100% |
| Tốc độ hoạt ảnh | 1x | 0.5x / 1x / 2x |

<!-- END:settings -->

- **Âm lượng:** kéo thanh trượt; thả ra sẽ nghe thử một tiếng bấm ở mức âm lượng mới.
- **Tốc độ hoạt ảnh:** bấm một trong các mức. Nó chỉ đổi tốc độ *hiển thị* các chuyển động; luật chơi và kết quả không đổi.

Bấm **Lưu** để ghi ngay, hoặc **Quay lại** (hay `ESC`) để đóng; khi đóng, cài đặt cũng được ghi. Cài đặt nằm trong `settings.json` cạnh `oop_game.exe` và giữ nguyên cho lần chơi sau.

## 7. Tệp lưu và cách chơi lại từ đầu

| Tệp | Vị trí | Chứa gì | Được ghi khi nào |
|---|---|---|---|
| `save.json` | Cạnh `oop_game.exe` | Tầng hiện tại, máu, Vàng, bộ bài (kể cả lá đã nâng cấp), Di vật, bình thuốc, thống kê, seed của lượt chơi | Khi bắt đầu lượt chơi mới và sau mỗi tầng hoàn thành |
| `settings.json` | Cạnh `oop_game.exe` | Âm lượng, tốc độ hoạt ảnh | Khi lưu cài đặt |

Những điều nên biết:

- Game chỉ lưu **giữa hai tầng**. Thoát khi đang ở giữa một trận thì lần sau *Tiếp tục* sẽ bắt đầu lại tầng đó từ đầu.
- `save.json` **tự bị xóa** khi bạn thua hoặc khi hạ được Trùm.
- Chỉ có một ô lưu. Chọn *Chơi mới* sẽ thay tiến trình cũ.

Cách đặt lại:

- **Chơi lại từ đầu:** chọn *Chơi mới* ở menu chính, hoặc thoát game rồi xóa `save.json`.
- **Đưa cài đặt về mặc định:** thoát game rồi xóa `settings.json`.
- **Mang tiến trình sang máy khác:** chép `save.json` sang đặt cạnh `oop_game.exe` của máy kia (cùng phiên bản game).

Không nên sửa `save.json` bằng tay. Game kiểm tra kỹ tệp này; nếu nội dung không hợp lệ, nút *Tiếp tục* sẽ bị tắt.

## 8. Xử lý sự cố

| Hiện tượng | Nguyên nhân thường gặp | Cách xử lý |
|---|---|---|
| Hiện màn hình *"Không đọc được dữ liệu trò chơi"* | Thiếu thư mục `data\`, hoặc một tệp JSON bị sửa sai. Màn hình ghi rõ tệp và vị trí lỗi. | Giải nén lại gói ZIP. Luôn chạy `oop_game.exe` từ trong thư mục đã giải nén, không chạy trực tiếp từ trong tệp ZIP và không chép riêng tệp exe đi nơi khác. |
| Nút *Tiếp tục hành trình* bị tắt | Chưa có `save.json`; lượt chơi trước đã kết thúc (thua hoặc thắng Trùm); hoặc tệp lưu bị hỏng. | Chọn *Chơi mới*. |
| Hiện *"Không lưu được tiến trình — trò chơi vẫn tiếp tục"* | Thư mục game không có quyền ghi, hoặc ổ đĩa đầy. | Chuyển cả thư mục game sang nơi có quyền ghi (ví dụ `D:\Games\`, Desktop). Lượt chơi hiện tại vẫn chơi tiếp được nhưng sẽ không được lưu. |
| Hiện *"Không lưu được cài đặt"* | Như trên. | Như trên. |
| Lá bài quay về tay, hiện *"Không đủ năng lượng"* | Chi phí lá bài lớn hơn năng lượng còn lại. | Đánh lá rẻ hơn hoặc kết thúc lượt. |
| Hiện *"Chưa tới lượt của bạn"* hoặc không kéo được bài | Đang lượt kẻ địch, hoặc hoạt cảnh đang chạy. | Chờ hoạt cảnh xong. Có thể tăng tốc độ hoạt ảnh trong *Cài đặt*. |
| Hiện *"Mục tiêu không hợp lệ"* | Bài cần mục tiêu nhưng không thả lên một kẻ địch còn sống. | Thả lá bài đúng lên kẻ địch. |
| Hiện *"Túi bình thuốc đã đầy"* ở cửa hàng | Mọi ô thuốc đều đang có bình. | Dùng bớt bình trong trận rồi mới mua thêm. |
| Hiện *"Bộ bài quá ít để xóa thêm"* | Bộ bài đã ở mức tối thiểu. | Không xóa thêm được. |
| Không có tiếng | Âm lượng trong game bằng 0, hoặc Windows đang tắt tiếng ứng dụng. | Vào *Cài đặt* kéo âm lượng lên; kiểm tra Volume Mixer của Windows. |
| Windows chặn không cho chạy | SmartScreen cảnh báo tệp không có chữ ký số. | *More info* → *Run anyway*. |
| Chữ tiếng Việt hiện thành ô vuông | Thiếu thư mục `assets\fonts\`. | Giải nén lại gói ZIP. |

## 9. Chế độ kịch bản (nâng cao)

Phần này dành cho người muốn chụp lại ảnh minh họa hoặc trình diễn một chuỗi thao tác lặp lại y hệt. Người chơi bình thường không cần dùng.

```powershell
oop_game.exe --script <tệp kịch bản> [--seed <số>]
```

- Game đọc thao tác từ tệp văn bản thay cho chuột và bàn phím thật. Con trỏ do kịch bản điều khiển được vẽ trên màn hình.
- `--seed` cố định seed của lượt chơi mới, nên bài rút và ý định của quái giống nhau ở mọi lần chạy.
- Game tự đóng khi gặp lệnh `quit` hoặc khi hết kịch bản.
- `save.json` và `settings.json` cạnh tệp exe vẫn được dùng như khi chơi thường.

Mỗi dòng là một lệnh; tọa độ tính theo màn hình 1280×720; `#` mở đầu chú thích.

| Lệnh | Nghĩa |
|---|---|
| `wait <giây>` | Để game chạy trong khoảng thời gian đó. |
| `move <x> <y>` | Di con trỏ (để hiện chú giải). |
| `click <x> <y>` | Bấm chuột trái. |
| `rclick <x> <y>` | Bấm chuột phải (hủy). |
| `drag <x1> <y1> <x2> <y2> [giây]` | Nhấn, kéo, thả. |
| `press <x> <y>` / `release <x> <y>` | Giữ chuột trái qua nhiều lệnh (để chụp ảnh giữa lúc kéo). |
| `key <TÊN>` | `ESC`, `ENTER`, `E`, `1`..`9`, `F11`. |
| `shot <tệp.png>` | Lưu khung hình hiện tại. |
| `quit` | Đóng game. |

Ví dụ, vào trận đầu tiên rồi chụp ảnh:

```
wait 1.6
click 640 351        # Chơi mới
wait 1.8
click 130 392        # nút tầng 1 trên bản đồ
wait 3.0
shot tran-dau.png
```

Các kịch bản mẫu dùng để tạo ảnh trong tài liệu này nằm ở `tools/shots/` của mã nguồn; mô tả đầy đủ ở `tools/README-script.md`.

## 10. Build từ mã nguồn

Phần này dành cho người muốn tự biên dịch. Hướng dẫn đầy đủ (liên kết tải công cụ, từng lệnh) nằm trong [README.md](../README.md), mục 2 và 3.

Cần có trong `PATH`, theo đúng thứ tự `cmake` trước `mingw64`: CMake, Ninja, GCC của WinLibs (MinGW-w64, UCRT).

```powershell
$env:Path = "D:\tools\cmake\bin;D:\tools\ninja;D:\tools\mingw64\bin;$env:Path"

cmake --preset debug                 # cấu hình; lần đầu tự tải raylib
cmake --build --preset debug         # build game, bộ test, công cụ cân bằng
build\debug\bin\game_tests.exe       # chạy bộ kiểm thử (423 ca)
build\debug\bin\oop_game.exe         # chạy game (bản debug)

cmake --preset release
cmake --build --preset release
build\release\bin\oop_game.exe       # bản release, không có cửa sổ console

cd build\release; cpack              # đóng gói -> dist\OOPCardGame-win64.zip
```

- `data\` và `assets\` được chép cạnh `oop_game.exe` sau mỗi lần build, nên chạy thẳng từ `build\<preset>\bin\` được.
- Máy không có mạng: giải nén mã nguồn raylib 6.2 ra một thư mục rồi thêm `-DFETCHCONTENT_SOURCE_DIR_RAYLIB=<thư mục>` vào lệnh cấu hình.
- Muốn thử đổi luật chơi không cần build lại: sửa các tệp trong `data\` cạnh tệp exe rồi chạy lại game. Nếu sửa sai, game sẽ chỉ ra chỗ sai (mục 2.10).
