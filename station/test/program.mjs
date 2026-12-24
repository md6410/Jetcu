/* A file that looks like a program for the ECU (firmware/lib/update/jl_update.h). Only for the simulated one. */
import { crc32 } from 'node:zlib';
export function program(version, size = 20000, board = 'V7') {
  const b = Buffer.alloc(size); for (let i = 64; i < size; i++) b[i] = i * 31;
  [0x31494c4a, 0, size, 0x70020000, 0x70020400].forEach((v, i) => b.writeUInt32LE(v, 4 * i)); b.write(board, 20); b.write(version, 32);
  b.writeUInt32LE(crc32(b.subarray(8)), 4); return b;
}
