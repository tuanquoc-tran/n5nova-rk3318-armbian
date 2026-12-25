# Magicsee N5 NOVA (RK3318) — Cứu box & cài Armbian vào eMMC

Ghi chép đầy đủ quá trình hồi sinh một TV box **Magicsee N5 NOVA** bị kẹt ở logo Android TV,
rồi biến nó thành máy chủ Linux (Armbian) chạy thẳng từ eMMC — **không cần thẻ SD**.

> Trạng thái: ✅ Armbian `v26.11 trixie minimal`, kernel `6.18.64-current-rockchip64` chạy ổn định từ eMMC.

## Tóm tắt nhanh

| Mục | Giá trị |
|---|---|
| Box | Magicsee N5 NOVA (4 GB RAM / 32 GB eMMC) |
| Board | `MGCTV150-RK3318_DDR3-4bit_V1.2` (2019-07-19) |
| SoC | Rockchip RK3318 (4× Cortex-A53, biến thể của RK3328) |
| RAM | 8× Samsung K4B4G0446B (DDR3, x4) = 4 GB |
| eMMC | BIWIN `BWCTASC…P32G` 32 GB, BGA |
| Lỗi ban đầu | U-Boot trên eMMC hỏng → `Synchronous Abort` → reset vô hạn |
| Cách sửa | Maskrom (chập điểm test) → RKDevTool → ghi image Armbian vào eMMC |
| Mấu chốt | Loader phải dùng **DDR init 1.16 riêng cho RK3318** (loader chung RK3328 báo `check ddr`) |

## Mục lục

1. [Phần cứng & sơ đồ chân](docs/01-phan-cung.md)
2. [Chẩn đoán qua UART](docs/02-chan-doan-uart.md)
3. [Vào Maskrom & nạp Armbian vào eMMC](docs/03-nap-armbian-emmc.md) ← **quy trình chính**
4. [Sau khi cài: thiết lập ban đầu](docs/04-sau-cai-dat.md)
5. [Ứng dụng: Nextcloud, Xiaozhi, UART/ESP32, Arduino CLI…](docs/05-ung-dung.md)
6. [Quay lại Android TV](docs/06-quay-lai-android.md)
7. [Hỏi đáp & kiến thức nền](docs/07-hoi-dap.md)

## Nội dung repo

```
loader/
  rk3318_loader_ddr1.16.bin   ← loader dùng cho RKDevTool (ĐÃ CHẠY ĐƯỢC)
  SHA256SUMS
  bin/                        ← các thành phần để đóng gói lại loader
  rkboot/RK3318.ini           ← cấu hình boot_merger
tools/
  windows/                    ← DriverAssistant + RKDevTool (đã dùng) + script tải lại
  extract_ddr_from_armbian.py ← tách DDR blob từ image Armbian
  build_loader.sh             ← đóng gói loader bằng boot_merger
images/                       ← ảnh board có chú thích
logs/                         ← trích log UART lúc box lỗi
```

## Box thứ hai: "Z8 Pro" Allwinner H618 (Secure Boot)

Ghi chép riêng ở thư mục [`h618/`](h618/README.md): Armbian trên chip H618 đã đốt cầu chì Secure Boot
(U-Boot TOC0 tự ký), sửa device tree cho RAM 1,5 V và eMMC, WiFi SV6256P, màn hình LED trước (FD6551B), chuyển sang eMMC,
và bảng khôi phục nhanh.

## Cảnh báo

- Làm theo tài liệu này là **tự chịu rủi ro**. Nạp sai có thể làm box không khởi động được.
- Các file nhị phân của Rockchip (`miniloader`, `usbplug`) lấy từ kho
  [rockchip-linux/rkbin](https://github.com/rockchip-linux/rkbin); DDR blob 1.16 được tách từ image
  [Armbian community](https://github.com/armbian/community) cho `rk3318-box`. Bản quyền thuộc chủ sở hữu tương ứng.
