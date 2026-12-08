#!/usr/bin/env python3
"""Set the CRC32 in the trailer of a tinySA Ultra firmware image (see fw_update.h),
so STORAGE > UPDATE FIRMWARE can tell a damaged copy from a good one."""
import struct, sys, zlib

path = sys.argv[1]
d = bytearray(open(path, 'rb').read())
magic, size, crc = struct.unpack_from('<III', d, len(d) - 12)
if magic != 0x444E4546 or size != len(d):
    sys.exit('%s: no firmware trailer' % path)
struct.pack_into('<I', d, len(d) - 4, zlib.crc32(bytes(d[:-4])) & 0xFFFFFFFF)
open(path, 'wb').write(d)
print('%s: CRC %08x' % (path, zlib.crc32(bytes(d[:-4])) & 0xFFFFFFFF))
