# 6. Quay lại Android TV

- Firmware gốc N5 NOVA (Android 9) dạng `.img` cho RKDevTool.
  Link trên androidtvbox.eu đã gỡ; androidpctv.com còn bài firmware (bản 06-11-2019, 09-12-2019).
  Trang tải nhiều quảng cáo: tick "I am human", **bỏ tick "Download Addon"**, đóng cửa sổ phụ.
- Firmware mô tả bản 64 GB; board này 32 GB — thường cùng firmware nhưng chưa xác nhận.

## Cách nạp

1. Vào Maskrom như [bước 3.4](03-nap-armbian-emmc.md#34-vào-maskrom).
2. Tab **Upgrade Firmware** → **Firmware** → chọn `.img` → **Upgrade**.
   (Firmware gốc có loader/DDR init riêng bên trong, không cần chọn loader.)
3. Rút cáp, cắm HDMI + nguồn, lần đầu 3–5 phút.

Nạp Android sẽ xóa Armbian. Muốn quay lại Linux: làm lại bước 3.
