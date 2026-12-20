# Công cụ dựng lại loader

Loader trong `loader/` đã chạy thực tế. Nếu muốn tự dựng lại (hoặc dùng image Armbian mới hơn):

```bash
# 1. Tách DDR blob từ image Armbian rk3318-box (đọc được cả .img.xz)
python3 tools/extract_ddr_from_armbian.py Armbian_..._Rk3318-box_....img.xz \
        loader/bin/rk3318_ddr_333MHz_v1.16_armbian.bin
#   → "Đã ghi ...: 28580 byte, 0x8800-0xf7a4, ver=1.16 20190713"

# 2. Đóng gói bằng boot_merger (Linux x86_64, lấy từ rkbin/tools/boot_merger)
./tools/build_loader.sh /đường/dẫn/boot_merger
```

Thành phần (`loader/rkboot/RK3318.ini`):

| Mục | File |
|---|---|
| CODE471 (DDR init qua USB) | `rk3318_ddr_333MHz_v1.16_armbian.bin` |
| CODE472 (usbplug) | `rk322xh_usbplug_v2.54.bin` (rkbin) |
| FlashData | `rk3318_ddr_333MHz_v1.16_armbian.bin` |
| FlashBoot | `rk322xh_miniloader_v2.50.bin` (rkbin) |

Loader dựng lại sẽ khác file gốc ở **4 byte thời gian build** (offset 18–21) và **4 byte CRC cuối file** — bình thường.

Loader đóng gói với `rk3328_ddr_333MHz_v1.22.bin` (DDR blob chung RK3328) **không** chạy trên board này: `Download Boot Fail — please check ddr`.
