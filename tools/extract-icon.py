#!/usr/bin/env python3
# ************************************************************************
#
#   xmdv - Application Icon Extractor
#
#   FILE:      extract-icon.py
#
#   PURPOSE:   Copies the PNG frames out of WinMDV's winmdv.ico into the
#              hicolor icon theme layout under assets/icons/hicolor, so
#              xmdv shows exactly the same pixels as WinMDV at every size.
#              The frames are written byte for byte, never re-encoded or
#              resampled; assets/icons/xmdv.svg remains the master artwork
#              and is installed as the scalable icon.
#
#              Usage: tools/extract-icon.py <path to winmdv.ico>
#
#   Update:    2026.11 Created for xmdv, port of WinMDV
#
# ************************************************************************

import os
import struct
import sys

PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
HICOLOR_SIZES = {16, 24, 32, 48, 64, 96, 128, 256}


def main():
    if len(sys.argv) != 2:
        sys.exit("usage: extract-icon.py <winmdv.ico>")
    with open(sys.argv[1], "rb") as source:
        data = source.read()
    reserved, kind, count = struct.unpack_from("<HHH", data, 0)
    if reserved != 0 or kind != 1:
        sys.exit("not an icon file")
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets", "icons", "hicolor")
    for index in range(count):
        width, height = struct.unpack_from("<BB", data, 6 + 16 * index)
        size, offset = struct.unpack_from("<II", data, 6 + 16 * index + 8)
        frame = data[offset:offset + size]
        # The ICO header stores 256 as 0.
        width = width or 256
        height = height or 256
        # 20 and 40 pixel frames serve Windows scaling steps and have no
        # hicolor directory, so icon themes would never look them up.
        if width not in HICOLOR_SIZES:
            continue
        if not frame.startswith(PNG_SIGNATURE):
            sys.exit("frame %dx%d is not PNG; regenerate winmdv.ico with tools/generate-icon.ps1" % (width, height))
        folder = os.path.join(root, "%dx%d" % (width, height), "apps")
        os.makedirs(folder, exist_ok=True)
        with open(os.path.join(folder, "org.tianwang.xmdv.png"), "wb") as target:
            target.write(frame)
        print("%dx%d" % (width, height))


if __name__ == "__main__":
    main()
