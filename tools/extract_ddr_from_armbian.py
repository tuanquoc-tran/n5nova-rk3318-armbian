#!/usr/bin/env python3
"""Tách DDR init blob (RK3318, "DDR version 1.16") từ image Armbian rk3318-box.

Image Armbian chứa idbloader ở sector 64 (offset 0x8000):
  0x8000  header 2 KB (RC4)
  0x8800  DDR blob, bắt đầu bằng magic "RK32"
  ...     U-Boot SPL ở biên 2 KB kế tiếp

Cách dùng:
  python3 extract_ddr_from_armbian.py Armbian_..._Rk3318-box_....img out.bin
  (đọc được cả file .img.xz)
"""
import lzma
import re
import sys

IDB_DATA = 0x8800


def read_head(path, size=16 * 1024 * 1024):
    opener = lzma.open if path.endswith(".xz") else open
    with opener(path, "rb") as f:
        return f.read(size)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    d = read_head(sys.argv[1])
    if d[IDB_DATA:IDB_DATA + 4] != b"RK32":
        sys.exit("Không thấy magic RK32 ở 0x8800 — image khác bố cục?")
    marker = d.find(b"DDR version", IDB_DATA)
    if marker < 0:
        sys.exit("Không thấy chuỗi 'DDR version' — không phải DDR blob Rockchip?")
    # SPL bắt đầu ở biên 2 KB đầu tiên (sau chuỗi version) mà ngay trước nó là padding 0.
    end = (marker + 0x7FF) & ~0x7FF
    while d[end - 16:end] != bytes(16):
        end += 0x800
        if end > 0x40000:
            sys.exit("Không xác định được điểm kết thúc blob")
    blob = d[IDB_DATA:end].rstrip(b"\x00")
    m = re.search(rb"\d+\.\d+ \d{8}", d[IDB_DATA:end])
    ver = m.group().decode() if m else "?"
    with open(sys.argv[2], "wb") as f:
        f.write(blob)
    print(f"Đã ghi {sys.argv[2]}: {len(blob)} byte, 0x{IDB_DATA:x}-0x{IDB_DATA + len(blob):x}, ver={ver}")


if __name__ == "__main__":
    main()
