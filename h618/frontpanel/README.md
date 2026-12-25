# Màn hình LED trước (FD6551B) — đồng hồ + biểu tượng trạng thái

Chip FD6551B (họ FD650/TM1650, 2 dây, kiểu I2C **không trả ACK**). Kernel sunxi64 không có driver
→ điều khiển từ userspace qua GPIO chardev. `fd655-clock` dựa trên
[jphein/t95z-plus-h618-armbian](https://github.com/jphein/t95z-plus-h618-armbian) (MIT), đã sửa cho FD6551.
Binary build sẵn cho arm64 (static).

## Thông số đã đo trên box Z8 Pro
| | |
|---|---|
| CLK / DAT | **PH6 (230) / PH7 (231)** |
| Lệnh bật | `0x48 = 0x01` (sáng mạnh), `0x0f` (vừa) |
| 4 ô số (trái → phải) | `0x66 0x68 0x6a 0x6c`, đoạn a..g = bit 0..6 |
| Ô biểu tượng `0x6e` | bit0 LAN, bit1 WiFi, bit2 dừng, bit3 phát, bit4 `:`, bit5 đồng hồ, bit6 USB |

## Cài
```bash
sudo timedatectl set-timezone Asia/Ho_Chi_Minh
sudo install -m755 fd655-clock /usr/local/sbin/
sudo install -m644 fd655-clock.conf /etc/
sudo install -m644 fd655-clock.service /etc/systemd/system/
sudo systemctl enable --now fd655-clock
```
Hiển thị `HH:MM` (dấu `:` nhấp nháy), biểu tượng đồng hồ luôn sáng, LAN/WiFi/USB sáng theo trạng thái thật.

## Công cụ dò (khi làm box khác)
```bash
sudo ./fd65x-probe                      # liet ke chan trong / keo len ngoai
sudo ./fd65x-probe --nhin [--nhanh] <chan...>   # thu bat sang man hinh tung cap
sudo ./fd65x-probe --fd6551 <clk> <dat>  # thu lenh/dia chi FD6551 tung buoc
sudo ./fd655-clock -c fd655-clock.conf --selftest   # tim thu tu doan va bit bieu tuong
```
