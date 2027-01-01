# SPDX-License-Identifier: MIT
from pathlib import Path
import struct, zlib
for path in Path("build").glob("*.app"):
    data=path.read_bytes()
    assert struct.unpack("<4sIII",data[:16])==(b"BRN1",1,len(data)-16,zlib.crc32(data[16:]))
    assert data[16:]==path.with_suffix(".bin").read_bytes()
    print("PASS",path,len(data),"bytes")
