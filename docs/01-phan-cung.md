# 1. Phần cứng & sơ đồ chân

## Thông số

| Thành phần | Chi tiết |
|---|---|
| Board | `MGCTV150-RK3318_DDR3-4bit_V1.2`, in ngày 2019-07-19 |
| Tem mặt sau | `AK1908-00047-D4E32G` / `RK3318` / `20190828-08-A` (4 GB RAM, 32 GB eMMC) |
| SoC | RK3318, nằm dưới tản nhiệt nhôm |
| RAM | 8 chip Samsung `K4B4G0446B` (4 mặt trên + 4 mặt dưới), DDR3 **x4** |
| eMMC | BIWIN `BWCTASC…P32G`, BGA, góc dưới bên phải mặt trên, cạnh mắt hồng ngoại |
| WiFi | Module SDIO hàn trên board, có ăng-ten dây |
| Cổng | 1× USB 3.0 (lưỡi xanh), 1× USB 2.0 (lưỡi đen, **cổng OTG dùng để nạp**), LAN 10/100, HDMI, AV 3.5mm, SPDIF, khe microSD |
| Header 4 chân | Góc trên bên phải (cạnh khe thẻ), có ký hiệu ▷ = UART debug |
| Header trắng lớn | Bên phải, cắm màn hình LED mặt trước |

Ảnh: [`images/01-vi-tri-emmc-mat-tren.png`](../images/01-vi-tri-emmc-mat-tren.png)
(đỏ = eMMC, vàng = mắt hồng ngoại, xanh = SoC dưới tản nhiệt).

Lưu ý: ô vuông màu đồng nhiều chân bên trái eMMC là **chân hàn của chip không được gắn** — không liên quan, đừng chập vào.

## UART debug

- Vị trí: 4 lỗ hàn góc trên bên phải mặt trên (nhìn mặt sau là góc trên bên trái).
- Mức điện áp: **3.3 V**.
- Thứ tự chân: đo bằng đồng hồ để xác nhận:
  - **GND**: thông mạch với vỏ cổng USB.
  - **VCC**: đứng yên 3.3 V → **không nối**.
  - **TX**: dao động lúc vừa cấp điện.
  - **RX**: chân còn lại.
- Nối: GND–GND, TX(board)→RXD(adapter), RX(board)→TXD(adapter).
- Tốc độ: **1 500 000 baud**, 8N1, không flow control.
- Adapter đã dùng: **CP2102** (SILABS). Đọc được ở 1 500 000 dù hơi rớt ký tự (CP2102 không chính thức hỗ trợ tốc độ này; CH340/FT232/CP2104 ổn hơn).

## Điểm test để vào Maskrom (mặt dưới)

- eMMC là BGA → không chạm được chân CLK trực tiếp.
- Mặt dưới, đúng vùng nằm dưới eMMC có **2 điểm test tròn màu đồng xếp dọc** (A, B).
  Ảnh: [`images/02-diem-test-maskrom-mat-duoi.png`](../images/02-diem-test-maskrom-mat-duoi.png).
- Đo điện áp lúc box đang chạy: cả A và B ~0 V → không phải chân nguồn → an toàn để chập xuống GND.
- Chập A (hoặc B) xuống GND (vỏ cổng USB) **trước khi** cấp điện → box vào Maskrom.

> ✍️ Ghi lại điểm đã dùng thành công: `A / B` (điền vào đây).

## Cáp USB A–A tự làm

Hai sợi cáp USB cũ, nối **trắng–trắng (D−), xanh lá–xanh lá (D+), đen–đen (GND)**.
**Không nối dây đỏ (5V)** — box lấy điện từ adapter.

Nếu cáp lạ màu: cắm vào PC, đo cặp dây ra +5 V → đó là 5V/GND. Trên đầu USB-A, chân data cạnh chân 5V là D−, cạnh chân GND là D+.
Nhầm D+/D− không hỏng gì, chỉ cần đổi lại.

Thứ tự chân USB-A: `1 = 5V (đỏ)`, `2 = D− (trắng)`, `3 = D+ (xanh lá)`, `4 = GND (đen)`. Hai chân ngoài dài hơn.
