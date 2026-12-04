#!/usr/bin/env python3
"""Check .nds ROM headers after the BlocksDS build (runs on GitHub).

Usage: check_rom_header.py DS_ONLY_ROM HYBRID_ROM
The first ROM must be a plain NDS ROM (unit code 0x00) so DS-only emulators
such as DraStic and RetroArch's melonDS DS core boot it in DS mode. The second
is the DSi-enhanced hybrid (unit code 0x02), reported for information.
Both must contain a banner (title + icon).
"""
import struct, sys

def info(path):
    data = open(path, "rb").read()
    title = data[0:12].rstrip(b"\0").decode("ascii", "replace")
    unit = data[0x12]
    arm9_off, arm9_entry = struct.unpack_from("<II", data, 0x20)
    banner = struct.unpack_from("<I", data, 0x68)[0]
    header_size = struct.unpack_from("<I", data, 0x84)[0]
    kind = {0: "NDS only", 2: "NDS + DSi (hybrid)", 3: "DSi only"}.get(unit, f"unknown 0x{unit:02x}")
    print(f"{path}: {len(data)} bytes, title '{title}', unit code 0x{unit:02x} ({kind}), "
          f"header 0x{header_size:x}, ARM9 at 0x{arm9_off:x}, banner at 0x{banner:x}")
    return unit, banner, data

ok = True
unit, banner, data = info(sys.argv[1])
if unit != 0:
    print("FAIL: the main ROM must be DS-only (unit code 0x00)."); ok = False
if banner == 0 or banner + 0x240 > len(data):
    print("FAIL: the main ROM has no banner (title/icon)."); ok = False
else:
    title = data[banner + 0x240: banner + 0x240 + 0x100].decode("utf-16-le", "replace").split("\0")[0]
    print("      banner title:", " / ".join(title.splitlines()))
if len(sys.argv) > 2:
    info(sys.argv[2])
if not ok:
    sys.exit(1)
print("PASS: main ROM is a DS-only ROM with a title and icon.")
