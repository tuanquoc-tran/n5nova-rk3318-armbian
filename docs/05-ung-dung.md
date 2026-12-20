# 5. Ứng dụng

## 5.1. Box hợp làm gì

Máy chủ nhỏ 24/7 (~3–5 W, 4 GB RAM, eMMC):

- **Mạng:** Pi-hole / AdGuard Home, Tailscale / WireGuard.
- **Nhà thông minh / IoT:** Home Assistant, Mosquitto (MQTT), Node-RED.
- **Lưu trữ:** Samba (ổ cứng USB 3.0), Syncthing, Nextcloud, qBittorrent/Transmission, CUPS (máy in mạng).
- **Học & vọc:** Linux, Docker, Python, Nginx, bot Telegram, cron.

Không hợp: desktop, Jellyfin/Plex có transcode, việc cần GPIO.

## 5.2. Nextcloud

- Chạy được nhưng web chậm (2–5 s/trang). Không bật Office, xem trước video, nhận diện khuôn mặt.
- Cài bằng Docker: Nextcloud + MariaDB + Redis; **dữ liệu để trên ổ USB**, không để trên eMMC.
- Tránh bản Nextcloud **AIO** (quá nặng).
- Chỉ cần đồng bộ file/ảnh → **Syncthing** nhẹ hơn nhiều.

```bash
curl -fsSL https://get.docker.com | sudo sh
sudo usermod -aG docker $USER
```

## 5.3. Xiaozhi (小智 AI)

**a) Box làm backend cho thiết bị ESP32:** `xinnan-tech/xiaozhi-esp32-server`, bản Simplified, ASR/LLM/TTS gọi API cloud.
Có image Docker arm64 cộng đồng. ASR local (FunASR) nặng; Sherpa/Vosk nhẹ hơn. LLM bắt buộc qua cloud.

**b) Box thay chính ESP32 làm thiết bị:** `huangjunsen0406/py-xiaozhi`, chế độ CLI.

```bash
sudo apt install git python3-venv python3-dev portaudio19-dev
git clone https://github.com/huangjunsen0406/py-xiaozhi.git
cd py-xiaozhi && python3 -m venv .venv && source .venv/bin/activate
pip install -e .
python main.py --mode cli      # F2 bắt đầu hội thoại, F3 ngắt
```

Cần micro USB / card âm thanh USB + loa (USB, jack AV hoặc HDMI). Kiểm tra: `arecord -l`, `aplay -l`.
Kích hoạt: nhập mã hiện ra trên xiaozhi.me. Không có GPIO → dùng bàn phím hoặc wake word.

## 5.4. UART cho ESP32 / Arduino

**Cách 1 (khuyên dùng):** cắm adapter USB-UART (CP2102) vào box → `/dev/ttyUSB0`.

```bash
sudo usermod -aG dialout $USER
```

**Cách 2:** dùng header debug trên board (`/dev/ttyS2`) — phải tắt console:

```bash
sudo systemctl disable --now serial-getty@ttyS2.service
sudo nano /boot/armbianEnv.txt     # console=display
sudo reboot
```

U-Boot vẫn in log ở 1500000 lúc khởi động. Mức 3.3 V (Arduino 5 V cần chuyển mức).
Bật lại debug: `console=both` + enable lại `serial-getty@ttyS2`.

## 5.5. Box làm "máy nạp" cho Arduino/ESP32

Box không phải vi điều khiển và không có GPIO, nhưng có thể cài **Arduino CLI** hoặc **PlatformIO**,
cắm Arduino/ESP32 qua USB rồi biên dịch + nạp code qua SSH.
Mô hình gợi ý: ESP32/Arduino = "tay chân" (cảm biến, relay); box = "bộ não" (MQTT, Node-RED, Home Assistant, AI).

## 5.6. Hệ điều hành khác

Armbian (Debian/Ubuntu), DietPi (dùng bootloader từ Multitool), Android (firmware gốc/ROM cộng đồng),
LibreELEC (bản cộng đồng, mức hỗ trợ RK3318 hạn chế).
