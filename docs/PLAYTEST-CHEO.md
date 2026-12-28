# Phiếu playtest chéo

**Trạng thái: chưa thực hiện.** Hai thành viên tự chơi rồi điền ba cột cuối. Chỉ ghi điều đã thấy thật; ca nào không đạt thì ghi rõ và thêm vào bug log.

- TV2 chơi thử phần của TV1 (PT-01 đến PT-08), TV1 chơi thử phần của TV2 (PT-09 đến PT-16).
- Cột **Thực tế** ghi con số nhìn thấy trên màn hình. Nên chụp ảnh bằng `F12` (lưu ở `screenshots/` cạnh `oop_game.exe`) và ghi tên ảnh.
- Để tới nhanh một tầng: thắng tầng 1 để có `save.json`, thoát game, sửa `currentStage` (ví dụ `10`) trong tệp đó, mở lại và bấm *Tiếp tục*. Sao lưu tệp trước khi sửa.

| | Họ tên | Ngày chơi | Phiên bản (commit) |
|---|---|---|---|
| TV1 | | | |
| TV2 | | | |

## TV2 chơi thử phần của TV1: luật chiến đấu và AI

| Mã | Các bước | Kết quả mong đợi | Thực tế | Đạt? | Ảnh / ghi chú |
|---|---|---|---|---|---|
| PT-01 | Tầng 1, lượt 1: kéo *Strike* vào Slime | Slime 30 → 24 HP; năng lượng 3 → 2 | | | |
| PT-02 | Tầng 1, lượt 1: đánh đúng một lá *Defend*, kết thúc lượt | Slime đánh 6, Giáp chặn 5, mất 1 HP (80 → 79) | | | |
| PT-03 | Tầng 1, lượt 3: sau khi Slime *Hóa cứng* ở lượt 2, đánh *Strike* | Slime đang có 5 Giáp, chỉ mất 1 HP | | | |
| PT-04 | Tầng 1, lượt 1: đánh *Bash* rồi *Strike* | Slime mất 8 rồi 9 (30 → 13 HP); *Strike* mạnh hơn nhờ Dễ tổn thương | | | |
| PT-05 | Tầng 2: ghi số trên ý định của Cultist ở lượt 2, 3, 4 | 7, rồi 9, rồi 11 | | | |
| PT-06 | Khi HP ≤ 60, bấm *Bình Máu* | Hồi đúng 20 HP; năng lượng không đổi; ô thuốc trống | | | |
| PT-07 | Dùng hết 3 năng lượng, kéo thêm một lá giá 1 vào quái | Bị từ chối; lá bài về tay; HP quái không đổi | | | |
| PT-08 | Tầng 10: đánh Boss xuống ≤ 75 HP, kết thúc lượt khi không có Giáp, không bị Dễ tổn thương và Boss không bị Yếu | Đầu lượt Boss chuyển pha 2, nhận 4 Sức mạnh, đánh 24 | | | |

## TV1 chơi thử phần của TV2: bản đồ, lưu trữ, giao diện

| Mã | Các bước | Kết quả mong đợi | Thực tế | Đạt? | Ảnh / ghi chú |
|---|---|---|---|---|---|
| PT-09 | Lượt chơi mới: bấm tầng 3 trên bản đồ | Bị từ chối, vẫn ở bản đồ | | | |
| PT-10 | Qua tầng 1, ghi lại HP, Vàng, số lá bài; thoát hẳn game, mở lại, *Tiếp tục* | Đúng tầng 2; HP, Vàng, bộ bài như cũ | | | |
| PT-11 | Thoát game, xóa dòng `gold` trong `save.json`, mở lại | Nút *Tiếp tục* bị tắt, có thông báo, game không sập | | | |
| PT-12 | Tầng 5: *Nghỉ ngơi*, ghi HP trước và sau | Hồi 24 HP (30% của 80), không vượt 80; không rèn được nữa | | | |
| PT-13 | Tầng 5 (lượt chơi khác): *Rèn bài* chọn *Strike*, vào trận sau và đánh lá đó | Lá thành *Strike+*, gây 9 sát thương gốc | | | |
| PT-14 | Tầng 7 với ít Vàng (sửa `gold` thành `10`): mua một món | Hiện "Không đủ Vàng"; Vàng và bộ bài không đổi | | | |
| PT-15 | Trong trận: kéo *Strike* thả vào khoảng trống | Lá bài về tay; năng lượng không đổi | | | |
| PT-16 | Tầng 5: nghỉ xong, bấm *Tiếp tục* thật nhanh hai lần | Chỉ qua một tầng (tới tầng 6), không nhảy tầng | | | |

## Tổng kết

| | Số ca | Đạt | Không đạt | Lỗi mới tìm thấy |
|---|---|---|---|---|
| TV2 thử phần TV1 | 8 | | | |
| TV1 thử phần TV2 | 8 | | | |
