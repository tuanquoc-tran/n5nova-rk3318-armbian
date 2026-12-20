#!/usr/bin/env bash
# Đóng gói loader RKDevTool cho RK3318 từ DDR blob + miniloader/usbplug của rkbin.
# Cần: Linux x86_64, file tools/boot_merger từ https://github.com/rockchip-linux/rkbin
#
#   ./tools/build_loader.sh /đường/dẫn/boot_merger
#
# Kết quả: loader/rk3318_loader_ddr1.16.bin
set -euo pipefail
BM=${1:?"Cần đường dẫn tới boot_merger (rkbin/tools/boot_merger)"}
cd "$(dirname "$0")/../loader"
chmod +x "$BM"
"$BM" rkboot/RK3318.ini
sha256sum rk3318_loader_ddr1.16.bin
