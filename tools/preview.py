# SPDX-License-Identifier: MIT
import struct,zlib
from pathlib import Path
def chunk(tag,data):
 return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
for path in [Path('build/pairs.raw'), *Path('build/menu').glob('*.raw')]:
    buf=path.read_bytes()
    out=bytearray()
    for i,(v,) in enumerate(struct.iter_unpack('<H',buf)):
     if i%854==0:out.append(0)
     out.extend(((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31))
    path.with_suffix('.png').open('wb').write(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>2I5B',854,480,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(out))+chunk(b'IEND',b''))
