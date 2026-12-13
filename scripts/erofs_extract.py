#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Minimal EROFS reader (flat plain / flat inline data, no compression).

Usage:
  erofs_extract.py list    <image> [path]
  erofs_extract.py extract <image> <path> <outfile>
"""

import struct
import sys

EROFS_SUPER_OFFSET = 1024
EROFS_MAGIC = 0xE0F5E1E2

FT_REG = 1
FT_DIR = 2


class Erofs:
    def __init__(self, path):
        self.f = open(path, "rb")
        self.f.seek(EROFS_SUPER_OFFSET)
        sb = self.f.read(128)
        magic, = struct.unpack_from("<I", sb, 0)
        if magic != EROFS_MAGIC:
            raise SystemExit(f"{path}: not an EROFS image")
        self.blkszbits = sb[12]
        self.blksz = 1 << self.blkszbits
        self.root_nid, = struct.unpack_from("<H", sb, 14)
        self.meta_blkaddr, = struct.unpack_from("<I", sb, 40)

    def iloc(self, nid):
        return self.meta_blkaddr * self.blksz + (nid << 5)

    def read_inode(self, nid):
        self.f.seek(self.iloc(nid))
        raw = self.f.read(64)
        i_format, i_xattr, i_mode, i_nlink = struct.unpack_from("<HHHH", raw, 0)
        version = i_format & 1
        datalayout = (i_format >> 1) & 7
        if version == 0:
            size, = struct.unpack_from("<I", raw, 8)
            raw_blk, = struct.unpack_from("<I", raw, 16)
            inode_size = 32
        else:
            size, = struct.unpack_from("<Q", raw, 8)
            raw_blk, = struct.unpack_from("<I", raw, 16)
            inode_size = 64
        # 1 header (12 bytes) + (n - 1) * 4 bytes of inline xattrs
        xattr_size = 12 + 4 * (i_xattr - 1) if i_xattr else 0
        return dict(nid=nid, mode=i_mode, size=size, raw_blk=raw_blk,
                    datalayout=datalayout, inode_size=inode_size + xattr_size)

    def inode_data(self, ino):
        layout = ino["datalayout"]
        if layout == 0:  # flat plain
            self.f.seek(ino["raw_blk"] * self.blksz)
            return self.f.read(ino["size"])
        if layout == 2:  # flat inline
            nblocks = ino["size"] // self.blksz
            rest = ino["size"] % self.blksz
            out = b""
            if nblocks:
                self.f.seek(ino["raw_blk"] * self.blksz)
                out = self.f.read(nblocks * self.blksz)
            if rest:
                self.f.seek(self.iloc(ino["nid"]) + ino["inode_size"])
                out += self.f.read(rest)
            return out
        raise SystemExit(f"nid {ino['nid']}: unsupported data layout {layout}")

    def listdir(self, ino):
        data = self.inode_data(ino)
        entries = []
        for base in range(0, len(data), self.blksz):
            blk = data[base:base + self.blksz]
            if len(blk) < 12:
                break
            pos = 0
            ents = []
            while pos + 12 <= len(blk):
                nid, nameoff, ftype, _ = struct.unpack_from("<QHBB", blk, pos)
                if nameoff == 0 or nameoff > len(blk):
                    break
                ents.append((nid, nameoff, ftype))
                pos += 12
            for i, (nid, nameoff, ftype) in enumerate(ents):
                end = ents[i + 1][1] if i + 1 < len(ents) else len(blk)
                name = blk[nameoff:end].split(b"\0")[0].decode(errors="replace")
                entries.append((name, nid, ftype))
        return entries

    def lookup(self, path):
        ino = self.read_inode(self.root_nid)
        for part in [p for p in path.split("/") if p]:
            if (ino["mode"] & 0xF000) != 0x4000:
                raise SystemExit(f"{path}: {part}: parent is not a directory")
            entry = next((e for e in self.listdir(ino) if e[0] == part), None)
            if not entry:
                raise SystemExit(f"{path}: no such file or directory: {part}")
            ino = self.read_inode(entry[1])
        return ino


def cmd_list(img, path):
    for name, nid, ftype in img.listdir(img.lookup(path)):
        print(f"{'d' if ftype == FT_DIR else '-'} {nid:8d} {name}")


def main():
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    img = Erofs(sys.argv[2])
    if sys.argv[1] == "list":
        path = sys.argv[3] if len(sys.argv) > 3 else "/"
        cmd_list(img, path)
    elif sys.argv[1] == "extract" and len(sys.argv) == 5:
        ino = img.lookup(sys.argv[3])
        data = img.inode_data(ino)
        open(sys.argv[4], "wb").write(data)
        print(f"{sys.argv[4]}: {len(data)} bytes")
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main()
