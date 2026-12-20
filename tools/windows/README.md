# Công cụ Windows

| File | Dùng để | Nguồn gốc |
|---|---|---|
| `DriverAssitant_v5.14.zip` | Driver USB Rockchip (Maskrom/Loader) | https://dl.radxa.com/tools/windows/ |
| `RKDevTool_Release_v2.96_zh.zip` | Nạp loader + image vào eMMC | https://dl.radxa.com/tools/windows/ |

Đây đúng là hai file đã dùng để nạp thành công. Kiểm tra toàn vẹn: `SHA256SUMS`.
Nếu repo không kèm file zip (ví dụ khi đưa lên GitHub), chạy `download_tools.ps1` để tải lại và tự kiểm tra checksum.

## Cài đặt nhanh

1. Giải nén `DriverAssitant_v5.14.zip` → chuột phải `DriverInstall.exe` → **Run as administrator** → **Install Driver**.
2. Giải nén `RKDevTool_Release_v2.96_zh.zip` → mở `config.ini` bằng Notepad++ → `[Language]` sửa `Selected=1` thành `Selected=2` → lưu (giữ UTF-16 LE BOM).
3. Chạy `RKDevTool.exe`, làm theo [docs/03-nap-armbian-emmc.md](../../docs/03-nap-armbian-emmc.md).
