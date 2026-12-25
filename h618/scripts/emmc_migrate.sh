#!/bin/bash
# Chuyen Armbian dang chay tu the SD sang eMMC cho box H618 Secure Boot (TOC0)
# - XOA SACH eMMC (Android cu)
# - Chep U-Boot TOC0 dang boot tren the SD (8 KiB .. 1 MiB) sang eMMC
# - Bang phan vung msdos, rootfs ext4 bat dau tu 16 MiB
set -euo pipefail
EMMC=/dev/mmcblk2
SD=/dev/mmcblk0

[ "$(id -u)" = 0 ] || { echo "Chay bang sudo"; exit 1; }
ROOTSRC=$(findmnt -n -o SOURCE /); ROOTDEV=/dev/$(lsblk -ndo pkname "$ROOTSRC")
B=$(basename "$EMMC")
[ -b "$EMMC" ]                                 || { echo "REFUSE: $EMMC khong ton tai"; exit 1; }
[ -e "${EMMC}boot0" ] && [ -e "${EMMC}boot1" ] || { echo "REFUSE: $EMMC khong co boot0/boot1 -> khong phai eMMC"; exit 1; }
[ "$(cat /sys/block/$B/device/type)" = "MMC" ] || { echo "REFUSE: $EMMC khong phai MMC"; exit 1; }
[ "$EMMC" != "$ROOTDEV" ]                      || { echo "REFUSE: $EMMC dang la o he thong"; exit 1; }
[ "$ROOTDEV" = "$SD" ]                         || { echo "REFUSE: he thong khong chay tu $SD (dang o $ROOTDEV)"; exit 1; }
MAGIC=$(dd if=$SD bs=1024 skip=8 count=1 2>/dev/null | head -c 8)
[ "$MAGIC" = "TOC0.GLH" ]                      || { echo "REFUSE: the SD khong co U-Boot TOC0 o 8 KiB"; exit 1; }
for p in rsync parted mkfs.ext4 wipefs blkid; do command -v $p >/dev/null || { echo "Thieu $p: sudo apt install rsync parted"; exit 1; }; done

echo "== Thong tin truoc khi xoa =="
echo "He thong dang chay tu: $ROOTSRC ($ROOTDEV)"
echo "eMMC dich: $EMMC ($(lsblk -ndo SIZE $EMMC))"
echo -n "eMMC user area @8K : "; dd if=$EMMC bs=1024 skip=8 count=1 2>/dev/null | head -c 8 | od -An -c | tr -d ' \n'; echo
echo -n "eMMC boot0 @0      : "; dd if=${EMMC}boot0 bs=512 count=1 2>/dev/null | head -c 8 | od -An -c | tr -d ' \n'; echo
echo
echo "!!! TOAN BO DU LIEU TREN $EMMC (Android Q10) SE BI XOA, KHONG LAY LAI DUOC !!!"
read -r -p "Go chu  XOA  (in hoa) de tiep tuc: " ans
[ "$ans" = "XOA" ] || { echo "Huy."; exit 1; }

echo "== 1/6 Xoa bang phan vung va vung bootloader cu =="
umount ${EMMC}p* 2>/dev/null || true
wipefs -a "$EMMC" >/dev/null
dd if=/dev/zero of=$EMMC bs=1M count=32 conv=fsync status=none
SECT=$(blockdev --getsz $EMMC)
dd if=/dev/zero of=$EMMC bs=512 seek=$((SECT-2048)) count=2048 conv=fsync status=none

echo "== 2/6 Tao phan vung msdos, rootfs tu 16 MiB =="
parted -s "$EMMC" mklabel msdos
parted -s --align optimal "$EMMC" mkpart primary ext4 16MiB 100%
partprobe "$EMMC"; sleep 3
mkfs.ext4 -q -F -L armbi_emmc "${EMMC}p1"
NEWUUID=$(blkid -s UUID -o value "${EMMC}p1")
OLDUUID=$(blkid -s UUID -o value "$ROOTSRC")
echo "UUID moi: $NEWUUID (cu tren SD: $OLDUUID)"

echo "== 3/6 Chep he thong (mat 10-30 phut) =="
mkdir -p /mnt/emmc && mount "${EMMC}p1" /mnt/emmc
nice -n19 ionice -c3 rsync -aHAXx --info=progress2 \
  --exclude=/mnt --exclude=/media --exclude=/lost+found --exclude=/proc --exclude=/sys \
  --exclude=/dev --exclude=/run --exclude=/tmp --exclude=/var/log.hdd \
  / /mnt/emmc/
mkdir -p /mnt/emmc/{proc,sys,dev,run,tmp,mnt,media,var/log.hdd}; chmod 1777 /mnt/emmc/tmp
rsync -aHAX /var/log.hdd/ /mnt/emmc/var/log.hdd/ 2>/dev/null || true

echo "== 4/6 Sua fstab va armbianEnv tro sang eMMC =="
sed -i "s/$OLDUUID/$NEWUUID/g" /mnt/emmc/etc/fstab
sed -i "s/^rootdev=.*/rootdev=UUID=$NEWUUID/" /mnt/emmc/boot/armbianEnv.txt
grep -n "$NEWUUID" /mnt/emmc/etc/fstab /mnt/emmc/boot/armbianEnv.txt
sync; umount /mnt/emmc

echo "== 5/6 Ghi U-Boot TOC0 (chep tu the SD) vao eMMC @8 KiB =="
dd if=$SD of=/tmp/uboot_from_sd.bin bs=1024 skip=8 count=1016 status=none
dd if=/tmp/uboot_from_sd.bin of=$EMMC bs=1024 seek=8 conv=fsync status=none
sync

echo "== 6/6 Kiem tra =="
echo -n "eMMC @8K: "; dd if=$EMMC bs=1024 skip=8 count=1 2>/dev/null | head -c 8; echo
cmp <(dd if=$SD bs=1024 skip=8 count=1016 2>/dev/null) <(dd if=$EMMC bs=1024 skip=8 count=1016 2>/dev/null) && echo "U-Boot tren eMMC giong het the SD: OK"
lsblk -o NAME,SIZE,FSTYPE,LABEL $EMMC
echo
echo "XONG. Tiep theo: sudo poweroff -> RUT THE SD -> cap dien lai (xem log UART)."
echo "Neu khong len: cam lai the SD la box boot tu the nhu cu."
