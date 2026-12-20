# 7. Hỏi đáp & kiến thức nền

## So với Raspberry Pi

| | RK3318 box | Pi 3B+ | Pi 4 | Pi 5 |
|---|---|---|---|---|
| CPU | 4× A53 ~1.3 GHz | 4× A53 1.4 GHz | 4× A72 1.5–1.8 GHz | 4× A76 2.4 GHz |
| Tương đối | ≈1× | ≈1× | ≈2–3× | ≈5–6× |
| RAM | 4 GB | 1 GB | 1–8 GB | 2–16 GB |
| Lưu trữ | eMMC 32 GB | SD | SD/USB | SD/NVMe |
| GPIO | Không | Có | Có | Có |

## Vì sao Android TV mượt mà Linux desktop thì ì?

Android có driver độc quyền Rockchip cho GPU Mali-450 và bộ giải mã video phần cứng (VPU), giao diện TV tối ưu cho máy yếu.
Linux mainline dùng driver mở Lima (cơ bản), trình duyệt/phần lớn trình phát không dùng VPU → giải mã bằng CPU → giật.

## ESP32-S3 nhỏ vậy sao chạy được Xiaozhi?

Box mạnh hơn ESP32-S3 khoảng 10–30 lần (CPU) và ~500 lần (RAM). ESP32 chỉ thu/phát âm thanh + nén Opus + mạng,
phần AI nằm trên cloud; firmware C trên FreeRTOS tối ưu sát phần cứng. Trên box là Linux đầy đủ + Python nên "cồng kềnh" hơn nhưng vẫn dư sức.

## Board có nạp code như Arduino được không?

Không theo kiểu vi điều khiển. Viết chương trình chạy trên Linux (Python, C/C++, Node.js…), cho tự chạy bằng `systemd`.
Không có GPIO → kết hợp ESP32/Arduino qua USB-UART hoặc MQTT.

## Thay eMMC được không?

Được (BGA, cần máy khò; khung in hai lớp hỗ trợ hai cỡ chip). Có thể nâng 64/128 GB.
Chip mới trống → box tự vào Maskrom khi cắm USB, nạp như bước 3 với `rk3318_loader_ddr1.16.bin`.
Chip hiện tại còn tốt nên chưa cần thay.

## Vì sao "Generating locales" lâu?

Biên dịch dữ liệu ngôn ngữ trên một nhân A53, có thể nhiều locale khi timezone `null`, cùng lúc với tác vụ nền lần đầu.
