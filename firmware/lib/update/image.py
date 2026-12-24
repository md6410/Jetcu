#!/usr/bin/env python3
"""Finishes a program for jl_update: image.py <raw binary> <update file> [<file for the head alone>]

Fills size and check value into the head at the start of the program (jl_image in jl_update.h)."""
import binascii
import struct
import sys

data = bytearray(open(sys.argv[1], "rb").read())
data += b"\xff" * (-len(data) % 4)
magic, _, _, address, vectors = struct.unpack_from("<5I", data)
if magic != 0x31494C4A:
    raise SystemExit("no head at the start of " + sys.argv[1])
struct.pack_into("<I", data, 8, len(data))
struct.pack_into("<I", data, 4, binascii.crc32(data[8:]))
open(sys.argv[2], "wb").write(data)
if len(sys.argv) > 3:
    open(sys.argv[3], "wb").write(data[:64])
print(f"{sys.argv[2]}: {len(data)} bytes, {data[32:64].split(bytes(1))[0].decode()}")
