"""Verify flash ranges and the shareware payload without connecting a Pico."""
import argparse
import struct
from pathlib import Path

ARM_SECURE = 0xE48BFF59
DATA = 0xE48BFF58
ABSOLUTE = 0xE48BFF57
FLASH_START = 0x10000000
WHD_START = 0x10100000
FLASH_END = 0x10400000


def read_image(path, family, start, limit):
    raw = path.read_bytes()
    if not raw or len(raw) % 512:
        raise ValueError(f"{path}: incomplete UF2")
    chunks = {}
    for offset in range(0, len(raw), 512):
        magic0, magic1, flags, address, size, _, _, block_family = (
            struct.unpack_from("<8I", raw, offset)
        )
        (end_magic,) = struct.unpack_from("<I", raw, offset + 508)
        if (magic0, magic1, end_magic) != (0x0A324655, 0x9E5D5157, 0x0AB16F30):
            raise ValueError(f"{path}: invalid UF2 magic at byte {offset}")
        if flags & 0x2000 == 0:
            raise ValueError(f"{path}: missing family flag")
        if family == ARM_SECURE and block_family == ABSOLUTE and address == 0x10FFFF00:
            # RP2350 E10 SDK metadata is a different family from flash payload.
            continue
        if block_family != family or not 0 < size <= 476:
            raise ValueError(f"{path}: invalid family or payload size")
        if address in chunks or not start <= address < address + size <= limit:
            raise ValueError(f"{path}: duplicate address or payload outside flash region")
        chunks[address] = raw[offset + 32 : offset + 32 + size]

    end = start
    for address, payload in sorted(chunks.items()):
        if address != end:
            raise ValueError(f"{path}: gap or overlap at {end:#010x}")
        end += len(payload)
    if end == start:
        raise ValueError(f"{path}: empty payload")
    print(f"{path}: [{start:#010x}, {end:#010x})")
    return b"".join(payload for _, payload in sorted(chunks.items()))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for argument in ("pattern", "game", "data", "whd"):
        parser.add_argument(argument, type=Path)
    args = parser.parse_args()
    read_image(args.pattern, ARM_SECURE, FLASH_START, WHD_START)
    read_image(args.game, ARM_SECURE, FLASH_START, WHD_START)
    packed = read_image(args.data, DATA, WHD_START, FLASH_END)
    whd = args.whd.read_bytes()
    if not whd.startswith(b"IWHD") or not packed.startswith(whd) or any(packed[len(whd):]):
        raise SystemExit("Data UF2 does not contain the expected IWHD payload")


if __name__ == "__main__":
    main()
