# Box "Z8 Pro" Allwinner H618 — Armbian trên chip đã bật Secure Boot

Trạng thái: ✅ Armbian 26.11 Trixie minimal, kernel `6.18.70-current-sunxi64`, **chạy từ eMMC**, RAM 4 GB,
Ethernet + WiFi SV6256P, **màn hình LED trước hiện đồng hồ + biểu tượng LAN/WiFi/USB** (25/12/2026).

| | |
|---|---|
| SoC / RAM / PMIC | H618 (coi như H616) / DDR3 4 GB **1,5 V** / AXP1530 (= AXP313) |
| eMMC | 29 GB — **không chạy được chế độ DDR** |
| WiFi | SV6256P (`SSV6006C0`) — driver [cdhigh/armbian_sv6256p](https://github.com/cdhigh/armbian_sv6256p) |
| Màn hình trước | FD6551B, CLK = PH6 (230), DAT = PH7 (231), **không trả ACK** |
| Secure Boot | **đã đốt** (sau khi nạp firmware iATV Q10), ROTPK chưa đốt → chạy U-Boot **TOC0 tự ký** |
| Image gốc | Armbian **Tanix TX6s AXP313** Trixie minimal |

## Bắt buộc phải nhớ
1. **Nguồn 5 V ≥ 2 A.** Adapter 1 A làm box reset ngẫu nhiên.
2. Chỉ dùng **`uboot/uboot_toc0_600MHz_4GB.bin`** (TOC0, DRAM 600 MHz 1,5 V, nhận đủ 4 GB). Ảnh thường (eGON) không boot.
3. dtb `sun50i-h616-tanix-tx6s-axp313.dtb` phải được sửa: **VDD-DRAM 1,5 V** và **eMMC không DDR**. Script `z8pro-fix-dtb` + hook apt tự làm lại sau mỗi lần apt.
4. **Không** dùng `armbian-install`, **không** "Update bootloader" trong armbian-config (ghi U-Boot eGON → không boot).
5. Lệnh lâu (apt nâng nhân, chép eMMC) chạy qua **UART** hoặc trong **tmux**.
6. Thẻ SD luôn được ưu tiên khi boot → thẻ SD cứu hộ là đường lui.

## Nội dung
```
uboot/uboot_toc0_600MHz_4GB.bin      U-Boot đang chạy
uboot/z8pro_h618_toc0_defconfig      + 0001-*.patch: để build lại (U-Boot v2026.07, TF-A v2.14.0)
dtb/sun50i-h616-tanix-tx6s-axp313-z8pro.dtb   dtb đã sửa (kernel 6.18.70)
scripts/z8pro-fix-dtb, 99z8pro-dtb, install-z8pro-fix.sh   tự sửa dtb sau mỗi lần apt
scripts/emmc_migrate.sh              chuyển hệ thống thẻ SD → eMMC
scripts/armbianEnv.txt, 20-wifi.yaml.example
frontpanel/fd655-clock (+ .c, .conf, .service)   đồng hồ màn hình LED trước
```

## 1. Cài vào thẻ SD (làm trên Raspberry Pi/Linux)
Tải image: `https://dl.armbian.com/tanix-tx6s-axp313/Trixie_current_minimal`
```bash
DEV=/dev/mmcblk0                          # KIEM TRA bang lsblk, khong phai o he thong
xzcat Armbian_*.img.xz | sudo dd of=$DEV bs=4M status=progress conv=fsync
sudo dd if=/dev/zero of=$DEV bs=1024 seek=8 count=1016 conv=fsync
sudo dd if=uboot/uboot_toc0_600MHz_4GB.bin of=$DEV bs=1024 seek=8 conv=fsync
sudo dd if=$DEV bs=1024 skip=8 count=1 2>/dev/null | head -c 8; echo     # TOC0.GLH

sudo mount ${DEV}p1 /mnt/the
F=/mnt/the/boot/armbianEnv.txt
sudo sed -i '/^fdtfile=/d;/^verbosity=/d;/^console=/d;/^extraargs=/d' $F
printf "fdtfile=allwinner/sun50i-h616-tanix-tx6s-axp313.dtb\nverbosity=7\nconsole=serial\nextraargs=cpufreq.off=1 regulator_ignore_unused clk_ignore_unused printk.time=1\n" | sudo tee -a $F
# sua dtb (can goi device-tree-compiler tren may nay)
D=/mnt/the/boot/dtb/allwinner/sun50i-h616-tanix-tx6s-axp313.dtb
P=/soc/i2c@7081400/pmic@36/regulators/dcdc3
sudo fdtput -d $D /soc/mmc@4022000 mmc-ddr-3_3v
sudo fdtput -t s $D /soc/mmc@4022000 compatible allwinner,sun50i-h616-emmc allwinner,sun50i-a100-emmc allwinner,sun50i-h5-emmc
sudo fdtput -t i $D $P regulator-min-microvolt 1500000
sudo fdtput -t i $D $P regulator-max-microvolt 1500000
sync; sudo umount /mnt/the
```
(Nếu image cùng kernel 6.18.70 thì có thể chép thẳng `dtb/sun50i-h616-tanix-tx6s-axp313-z8pro.dtb` đè lên dtb gốc.)

Cắm thẻ vào box, UART 115200. Đăng nhập `root` / `1234` (**tắt bộ gõ tiếng Việt**), tạo user, locale chọn Skip.

## 2. Sau lần boot đầu (trên box, qua UART/SSH)
Chép thư mục này sang box (PowerShell): `scp -r D:\n5nova-rk3318-armbian\h618 tuan@IP_BOX:~/h618`
```bash
cd ~/h618
sudo bash scripts/install-z8pro-fix.sh            # cai z8pro-fix-dtb + hook apt
# nang nhan cho khop headers (chay trong tmux/UART)
sudo apt update
sudo apt install -y linux-image-current-sunxi64 linux-dtb-current-sunxi64 linux-headers-current-sunxi64 dkms build-essential git wpasupplicant tmux rsync parted
# TRUOC KHI REBOOT: phai thay "z8pro-fix-dtb: da sua /boot/dtb-<ban moi>/..." va:
D=/boot/dtb/allwinner/sun50i-h616-tanix-tx6s-axp313.dtb
fdtget $D /soc/mmc@4022000 compatible                                         # co ...h5-emmc
fdtget $D /soc/i2c@7081400/pmic@36/regulators/dcdc3 regulator-max-microvolt  # 1500000
sudo reboot
```
WiFi:
```bash
cd ~ && git clone https://github.com/cdhigh/armbian_sv6256p.git && cd armbian_sv6256p
sudo bash ./install-dkms.sh && sudo modprobe ssv6x5x          # co wlan0
sudo cp ~/h618/scripts/20-wifi.yaml.example /etc/netplan/20-wifi.yaml && sudo nano /etc/netplan/20-wifi.yaml
sudo chmod 600 /etc/netplan/20-wifi.yaml && sudo netplan apply
```

## 3. Chuyển sang eMMC (xoá Android trên eMMC)
```bash
sudo bash ~/h618/scripts/emmc_migrate.sh      # go XOA de xac nhan; chep he thong + U-Boot TOC0 sang eMMC
sudo poweroff                          # rut the SD, cap dien lai
```
Kiểm tra: `lsblk` → `/` nằm trên `mmcblk2p1`; `free -h` ~3.8Gi; `dmesg | grep mmc2:` → `high speed MMC card` (không DDR).

## 4. Màn hình LED trước (FD6551B)
```bash
cd ~/h618/frontpanel
sudo timedatectl set-timezone Asia/Ho_Chi_Minh
sudo install -m755 fd655-clock /usr/local/sbin/
sudo install -m644 fd655-clock.conf /etc/
sudo install -m644 fd655-clock.service /etc/systemd/system/
sudo systemctl enable --now fd655-clock
```
Hiện `HH:MM` (dấu `:` nhấp nháy), biểu tượng đồng hồ luôn sáng; LAN / WiFi / USB sáng theo trạng thái thật.
Giảm độ sáng: `ctrl = 0f` trong `/etc/fd655-clock.conf` rồi `sudo systemctl restart fd655-clock`.

| Thông số đã đo | |
|---|---|
| Lệnh bật `0x48` | `0x01` sáng mạnh, `0x0f` vừa |
| 4 ô số trái → phải | `0x66 0x68 0x6a 0x6c`, đoạn a..g = bit 0..6 |
| Ô biểu tượng `0x6e` | bit0 LAN, bit1 WiFi, bit2 dừng, bit3 phát, bit4 `:`, bit5 đồng hồ, bit6 USB |

Kernel sunxi64 không có driver `tm16xx` nên điều khiển từ userspace qua GPIO chardev (chạy được qua mọi lần nâng nhân).
`fd655-clock` dựa trên [jphein/t95z-plus-h618-armbian](https://github.com/jphein/t95z-plus-h618-armbian) (MIT), đã thêm hỗ trợ FD6551.
Build lại: `aarch64-linux-gnu-gcc -O2 -static -o fd655-clock fd655-clock.c` (hoặc `gcc` ngay trên box).

## Khôi phục nhanh
| Triệu chứng | Làm gì |
|---|---|
| Log đầu là `HELLO! SBOOT is starting!` | không có U-Boot TOC0 → làm lại thẻ SD theo mục 1 |
| Treo ở `Scanning for Btrfs filesystems` → `hung_task` panic | dtb mất bản sửa → chạy lại lệnh `fdtput` mục 1 trên phân vùng đó |
| U-Boot: `...axp313.dtb was not found`, rơi vào `=>` | apt nâng nhân bị ngắt → trỏ lại `/boot/dtb` về thư mục `dtb-<ban>` còn file, chép dtb trong repo vào; boot rồi `sudo dpkg --configure -a && sudo z8pro-fix-dtb` |
| Reset ngẫu nhiên | nguồn yếu → adapter ≥ 2 A |
| `free -h` chỉ ~1.9Gi | U-Boot cũ → ghi lại `uboot_toc0_600MHz_4GB.bin` |
| Mất `wlan0` | `dkms status`; `sudo modprobe -r ssv6x5x; sudo modprobe ssv6x5x` |
| Màn hình LED tắt | `systemctl status fd655-clock`; kiểm tra `/etc/fd655-clock.conf` (scl 230, sda 231, noack 1) |
