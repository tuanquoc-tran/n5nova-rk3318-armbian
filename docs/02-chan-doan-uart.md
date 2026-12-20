# 2. Chẩn đoán qua UART

## Triệu chứng

- Box treo ở logo `androidtv` với thanh tiến trình.
- Reset bằng tăm trong lỗ AV: không vào được recovery.

## Đọc log

1. Nối UART như [phần cứng](01-phan-cung.md#uart-debug).
2. MobaXterm → Session → Serial → COM (Silicon Labs CP210x) → **gõ tay** `1500000` vào ô Speed.
3. Cắm điện box, lưu log (chuột phải → lưu ra file).

Ký tự loạn ở mọi tốc độ → kiểm tra dây GND. Loạn ở 115200 nhưng đọc được ở 1500000 → đúng.

## Log thu được (trích)

Xem [`logs/uart-bootloop-trich.txt`](../logs/uart-bootloop-trich.txt). Chuỗi lặp lại:

```
Relocate offset = 000000276b48
"Synchronous Abort" handler, ...
ESR_EL2 = ... Exception with an unknown reason
Resetting CPU ...
```

Khoảng 80 lần crash, 140+ lần reset trong một lần ghi log; không có `Starting kernel`.

## Kết luận

- DDR init + miniloader chạy được → RAM và SoC còn sống.
- **U-Boot trên eMMC crash ngay khi relocate** → dữ liệu bootloader trên eMMC hỏng.
- Thẻ SD không cứu được vì bootrom RK3318 ưu tiên eMMC (idbloader trên eMMC vẫn hợp lệ, U-Boot mới hỏng).
- → Phải vào **Maskrom** để ghi đè.

## Nguyên nhân khả dĩ (không xác định chắc)

1. Mất điện/rút điện khi box đang ghi (đặc biệt lúc tự cập nhật OTA).
2. Adapter 5V yếu, sụt áp.
3. eMMC giá rẻ suy giảm theo năm tháng.
4. Ẩm/nhiệt (mặt dưới board có vệt cặn mờ trắng).

Đo sau khi cài Armbian: `eMMC Life Time Estimation A = 0x04` (30–40%), `B = 0x01` (0–10%)
→ chip chưa mòn nhiều, nhiều khả năng là nguyên nhân 1 hoặc 2.
