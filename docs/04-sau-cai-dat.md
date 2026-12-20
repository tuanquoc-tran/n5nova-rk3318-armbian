# 4. Sau khi cài: thiết lập ban đầu

## 4.1. Lần đăng nhập đầu

- User `root`, mật khẩu mặc định `1234` → đặt mật khẩu mới → tạo user thường.
- Câu `Set user language based on your location?` → **trả lời `n`**.
  Nếu trả `Y` mà chưa có mạng (timezone = `null`), bước **Generating locales** có thể chạy rất lâu hoặc như treo
  (CPU A53 yếu, `localedef` chạy một nhân, lần đầu còn resize phân vùng/tạo khóa SSH song song).
  Ctrl+C có thể không thoát được → rút điện cắm lại là an toàn ở bước này.

## 4.2. Sửa locale & múi giờ

```bash
sudo timedatectl set-timezone Asia/Ho_Chi_Minh
sudo sed -i 's/^[^#]/# &/' /etc/locale.gen
echo "en_US.UTF-8 UTF-8" | sudo tee -a /etc/locale.gen
sudo locale-gen && sudo update-locale LANG=en_US.UTF-8
```

## 4.3. Mạng

- WiFi lúc thiết lập: chọn mạng **2.4 GHz** nếu 5 GHz chập chờn; hoặc cắm LAN.
- Đổi WiFi sau: `sudo nmtui`.
- Xem IP: `ip a`. Nên giữ IP cố định trên router (DHCP reservation).
- Cổng LAN chỉ **10/100 Mbps** (~11 MB/s).

## 4.4. SSH (bỏ UART/HDMI)

Armbian bật SSH sẵn.

```
ssh <user>@<ip-box>
```

hoặc MobaXterm → Session → SSH. Lỗi `refused`: `sudo systemctl enable --now ssh`. Lỗi `timed out`: IP đã đổi.

## 4.5. Cấu hình riêng của box

```bash
sudo rk3318-config     # chip WiFi, LED, tốc độ CPU
sudo armbian-config    # cài đặt chung
```

## 4.6. Đổi tên user (tạo mới → xóa cũ)

```bash
sudo adduser tenmoi
for g in $(id -nG tuan); do [ "$g" != "tuan" ] && sudo usermod -aG "$g" tenmoi; done
# đăng nhập bằng tenmoi, kiểm tra: sudo whoami  → root
sudo deluser --remove-home tuan
```

Đổi tên máy: `sudo hostnamectl set-hostname tenmay`.

## 4.7. Sức khỏe eMMC

```bash
sudo apt install mmc-utils
sudo mmc extcsd read /dev/mmcblk2 | grep -i "life time\|eol"
```

`0x01` ≈ 0–10% đã dùng … `0x0A` ≈ 90–100%. Pre-EOL `0x01` = bình thường.
Kết quả box này: A = `0x04`, B = `0x01`.

Giảm ghi eMMC: kiểm tra `systemctl status armbian-ramlog`; dữ liệu lớn để trên ổ USB.

## 4.8. Tắt / bật

- Tắt: `sudo poweroff` → chờ ~10 giây → rút điện. Khởi động lại: `sudo reboot`.
- Bật lại: **rút và cắm lại adapter** (board không có nút nguồn; remote/Wake-on-LAN không bật được trên Armbian).
- Box chỉ ~3–5 W → có thể chạy 24/7.

## 4.9. Cập nhật

Có báo cáo box RK3318 mất hình sau khi upgrade. Dùng ổn định vài ngày rồi mới `armbian-upgrade`.
Hỏng thì nạp lại theo [bước 3](03-nap-armbian-emmc.md).

## 4.10. Desktop?

Bản minimal chỉ có console trên HDMI. Có thể `sudo apt install xfce4 lightdm` hoặc nạp bản `xfce_desktop`,
nhưng CPU ngang Pi 3 + GPU Mali-450 chỉ có driver Lima → desktop/trình duyệt chậm, video giật. Khuyên chạy headless.
