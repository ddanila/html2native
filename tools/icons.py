"""Generate fixed-size 32-bit Windows icons for the host and DAC lamp panel."""

from pathlib import Path
import struct
import math


def pixel(x, y, ural):
    if math.hypot(max(abs(x - 31.5) - 20, 0), max(abs(y - 31.5) - 20, 0)) > 11:
        return 0
    if ural:
        if y >= 43:
            if math.hypot(x - 32, y - 53) < 7:
                return 0xFF29332F
            if 10 <= x <= 54 and 49 <= y <= 55:
                return 0xFFCBB576
            return 0xFF8E9585
        dx = x - ((x // 16) * 16 + 8)
        dy = y - (13 if y < 22 else 31)
        r = math.hypot(dx, dy)
        on = (x // 16 in (0, 1, 3)) if y < 22 else x // 16 == 2
        if r < 4:
            return 0xFFFFE39A if on else 0xFF1A2522
        if r < 6:
            return 0xFFC0B9A2
        return 0xFF384949
    if 8 <= x < 56 and 12 <= y < 52:
        if y < 21:
            return 0xFFFFC369
        if abs(abs(x - 32) - (16 - abs(y - 36))) < 2.6 and abs(y - 36) < 10:
            return 0xFF193B42
        return 0xFFF8F3DF
    return 0xFF194B53


for name in ["app", "ural-1"]:
    data = struct.pack("<IiiHHIIiiII", 40, 64, 128, 1, 32, 0, 16384, 0, 0, 0, 0)
    data += b"".join(
        struct.pack("<I", pixel(x, y, name == "ural-1"))
        for y in reversed(range(64))
        for x in range(64)
    )
    data += bytes(512)
    Path("icons", name + ".ico").write_bytes(
        struct.pack("<HHHBBBBHHII", 0, 1, 1, 64, 64, 0, 0, 1, 32, len(data), 22) + data
    )
