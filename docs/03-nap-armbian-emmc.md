# 3. Vào Maskrom & nạp Armbian vào eMMC

Quy trình đã chạy thành công ngày 2026-12-19 (giờ VN). Không cần thẻ SD.

## 3.1. Chuẩn bị trên Windows

| File | Nguồn | Ghi chú |
|---|---|---|
| `DriverAssitant_v5.14.zip` | [`tools/windows/`](../tools/windows) (gốc: `https://dl.radxa.com/tools/windows/`) | Driver USB Rockchip. Chạy `DriverInstall.exe` bằng **Run as administrator** → Install Driver (nếu có driver cũ: Uninstall trước). |
| `RKDevTool_Release_v2.96_zh.zip` | [`tools/windows/`](../tools/windows) (gốc: `https://dl.radxa.com/tools/windows/`) | Công cụ nạp. Giao diện tiếng Trung → xem 3.2. |
| `rk3318_loader_ddr1.16.bin` | thư mục [`loader/`](../loader) của repo này | **Loader đã chạy được.** |
| Image Armbian `rk3318-box` | [github.com/armbian/community/releases](https://github.com/armbian/community/releases) | Đã dùng: `Armbian_community_26.11.0-trunk.137_Rk3318-box_trixie_current_6.18.64_minimal.img.xz` (~369 MB → giải nén 1808 MiB). |

Giải nén `.img.xz` bằng WinRAR/7-Zip → được file `.img` (WinRAR có thể tạo **thư mục trùng tên** chứa file — chọn file bên trong).
RKDevTool **không** tự giải nén.

## 3.2. Đổi RKDevTool sang tiếng Anh

Mở `config.ini` trong thư mục RKDevTool bằng **Notepad++**, ở mục `[Language]` sửa `Selected=1` → `Selected=2`, lưu.
File là UTF-16; nếu mở lại vẫn tiếng Trung: Encoding → **UTF-16 LE BOM** → lưu lại.

## 3.3. Cấu hình tab Download Image

| ☑ | Address | Name | Path | Storage |
|---|---|---|---|---|
| ☑ | 0x00000000 | Loader | `rk3318_loader_ddr1.16.bin` | (trống) |
| ☑ | 0x00000000 | Image | `Armbian_…_minimal.img` | **EMMC** |

- Xoá/bỏ tick mọi dòng khác (chuột phải → Add/Delete Item).
- Tick **Write by Address**.
- Storage của Image **phải là EMMC** (chọn SPINOR là lỗi hay gặp).

## 3.4. Vào Maskrom

**Bẫy quan trọng:** nếu cáp A–A còn dây 5V, board có điện **ngay khi cắm cáp vào PC** → đến lúc chập + cắm adapter thì bootrom đã chạy xong → chập vô tác dụng.

Chọn một trong hai:

**A. Dùng USB làm "công tắc" (cáp còn dây 5V):** rút adapter hẳn; rút cáp khỏi PC; chập điểm test → GND; giữ nguyên, cắm cáp vào PC; 3 giây sau bỏ nhíp.

**B. Cắt dây 5V trong cáp (khuyên dùng, đã làm thực tế):** cắm cáp A–A (đèn board phải tắt); chập điểm test → GND; giữ nguyên, cắm adapter; 3 giây sau bỏ nhíp.

Thành công khi RKDevTool hiện **`Found One MASKROM Device`** (ô chọn thiết bị ghi `1-9 :MASKROM` hoặc tương tự).

- Cổng trên board: **USB 2.0 lưỡi đen** (không phải USB 3.0 lưỡi xanh).
- Cổng trên PC: cổng phía sau, tránh hub.

## 3.5. Nạp

Bấm **Run**. Log đúng sẽ là:

```
Download Boot Start
Download Boot Success
Wait For Maskrom Start / Success
Test Device Start / Success
Check Chip Start / Success
Get FlashInfo Start / Success
Prepare IDB Start / Success
Download IDB Start / Success
Wait For Maskrom Start / Success
Test Device Start / Success
Start to switch storage into EMMC
Start to download Armbian_community_...img
Download Armbian_... (tiến trình %)
...
Download image OK
```

Ghi 1.8 GB mất vài phút. Không chạm cáp/board trong lúc nạp.

## 3.6. Lỗi `Download Boot Fail — please check ddr`

Gặp khi dùng loader đóng gói từ **DDR blob chung RK3328** (`rk3328_ddr_333MHz_v1.22.bin` từ rkbin).
RAM của board là DDR3 **x4** — blob chung không init được.

**Sửa:** dùng `rk3318_loader_ddr1.16.bin` (DDR init `1.16 20190713` riêng cho RK3318, tách từ image Armbian).
Sau mỗi lần fail phải **reset**: rút cáp + rút nguồn, vào lại Maskrom.

Cách tự dựng lại loader: xem [`tools/`](../tools).

Lưu ý: loader `rk3328_loader_ddr786_v1.06.243.bin` hay được nhắc trên mạng **không còn** trong kho rkbin hiện tại.

## 3.7. Khởi động lần đầu

Rút cáp A–A, cắm HDMI + adapter. Trên UART/HDMI sẽ thấy U-Boot Armbian → kernel → `login:`.
Tiếp theo: [Sau khi cài](04-sau-cai-dat.md).

## 3.8. Thử trước khi chập (không rủi ro)

- Giữ nút reset trong lỗ AV khi cấp điện → xem RKDevTool có báo LOADER/MASKROM không.
- Giữ Ctrl+C trong terminal UART khi cấp điện.
Trên box này cả hai **không** hiệu quả (U-Boot crash quá sớm), nhưng có thể đúng với box khác.

## 3.9. Phương án cuối

Không vào được Maskrom → gỡ hẳn chip eMMC bằng máy khò → RK3318 sẽ boot từ thẻ microSD có ghi Armbian.
