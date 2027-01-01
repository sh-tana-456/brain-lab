# SPDX-License-Identifier: MIT
import pathlib, struct, sys, zlib, re
src, dst = map(pathlib.Path, sys.argv[1:])
data = src.read_bytes()
if not re.fullmatch("[a-z0-9]{1,8}", dst.stem) or not 4 <= len(data) <= 2097136:
    raise SystemExit("Invalid app name or size")
dst.write_bytes(struct.pack("<4sIII", b"BRN1", 1, len(data), zlib.crc32(data)) + data)
