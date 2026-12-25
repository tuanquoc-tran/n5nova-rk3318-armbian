#!/bin/bash
# Cai script tu sua dtb + hook apt len he thong Armbian (chay tren box, trong thu muc scripts/)
set -e
[ "$(id -u)" = 0 ] || { echo "Chay bang sudo"; exit 1; }
cd "$(dirname "$0")"
command -v fdtput >/dev/null || apt-get install -y device-tree-compiler
install -m 755 z8pro-fix-dtb /usr/local/sbin/z8pro-fix-dtb
install -m 644 99z8pro-dtb /etc/apt/apt.conf.d/99z8pro-dtb
/usr/local/sbin/z8pro-fix-dtb
echo "Da cai. Kiem tra:"
D=/boot/dtb/allwinner/sun50i-h616-tanix-tx6s-axp313.dtb
fdtget $D /soc/mmc@4022000 compatible
fdtget $D /soc/i2c@7081400/pmic@36/regulators/dcdc3 regulator-max-microvolt
