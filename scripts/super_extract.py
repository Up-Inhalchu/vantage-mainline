#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Read Android super.img (sparse chunks + dynamic partition metadata).

Usage:
  super_extract.py list    <chunk...>
  super_extract.py extract <partition> <outfile> <chunk...>

The sparse expansion is virtual: only the requested partition extents are
read from the chunk files, so a 30 GB super image costs no extra disk.
"""

import struct
import sys

SPARSE_MAGIC = 0xED26FF3A
GEOMETRY_MAGIC = 0x616C4467
METADATA_MAGIC = 0x414C5030
SUPER_OFFSET = 4096
GEOMETRY_SIZE = 4096

CHUNK_RAW = 0xCAC1
CHUNK_FILL = 0xCAC2
CHUNK_DONT_CARE = 0xCAC3
CHUNK_CRC32 = 0xCAC4


class SparseImage:
    """Virtual view of super.img.

    Every super.img_sparsechunk.N file is a complete sparse image of the
    whole partition; each one only carries real data for its own region and
    marks the rest DONT_CARE. Real chunks therefore win over holes.
    """

    def __init__(self, paths):
        self.chunks = []  # (raw_block_off, raw_size, kind, path, file_off)
        self.block_size = None
        import re

        def numeric(p):
            m = re.search(r"(\d+)$", p)
            return int(m.group(1)) if m else 0

        for path in sorted(paths, key=numeric):
            self._index(path)

    def _index(self, path):
        with open(path, "rb") as f:
            hdr = f.read(28)
            magic, major, minor, fhs, chs, blk_sz, total_blks, total_chunks, crc = \
                struct.unpack("<IHHHHIIII", hdr)
            if magic != SPARSE_MAGIC:
                raise SystemExit(f"{path}: not an Android sparse image")
            if self.block_size is not None and blk_sz != self.block_size:
                raise SystemExit(f"{path}: block size mismatch")
            self.block_size = blk_sz
            off = fhs
            raw_block = 0
            for _ in range(total_chunks):
                f.seek(off)
                ctype, _, chunk_sz, total_sz = struct.unpack("<HHII", f.read(chs))
                data_off = off + chs
                if ctype in (CHUNK_RAW, CHUNK_FILL):
                    self.chunks.append((raw_block, chunk_sz, ctype, path, data_off))
                if ctype in (CHUNK_RAW, CHUNK_FILL, CHUNK_DONT_CARE):
                    raw_block += chunk_sz
                off += total_sz

    def read(self, offset, size):
        out = bytearray(size)
        end = offset + size
        for raw_block, nblocks, ctype, path, data_off in self.chunks:
            chunk_start = raw_block * self.block_size
            chunk_end = chunk_start + nblocks * self.block_size
            if chunk_end <= offset or chunk_start >= end:
                continue
            lo = max(offset, chunk_start) - chunk_start
            hi = min(end, chunk_end) - chunk_start
            n = hi - lo
            dst = max(offset, chunk_start) - offset
            if ctype == CHUNK_RAW:
                with open(path, "rb") as f:
                    f.seek(data_off + lo)
                    out[dst:dst + n] = f.read(n)
            else:
                with open(path, "rb") as f:
                    f.seek(data_off)
                    fill = f.read(4)
                out[dst:dst + n] = (fill * ((n + 3) // 4))[:n]
        return bytes(out)


def metadata(img):
    geo = img.read(SUPER_OFFSET, GEOMETRY_SIZE)
    magic, = struct.unpack_from("<I", geo, 0)
    if magic != GEOMETRY_MAGIC:
        raise SystemExit("no super metadata geometry")
    # magic(4) struct_size(4) checksum[32] max_size slots block_size
    max_size, slots, block_size = struct.unpack_from("<III", geo, 40)

    # primary + backup geometry, then metadata slot 0
    hdr_off = SUPER_OFFSET + 2 * GEOMETRY_SIZE
    hdr = img.read(hdr_off, max_size)
    magic, = struct.unpack_from("<I", hdr, 0)
    if magic != METADATA_MAGIC:
        raise SystemExit("bad metadata header magic")
    header_size, = struct.unpack_from("<I", hdr, 8)

    # Table descriptors live at 0x50 (partitions), 0x5c (extents),
    # 0x68 (groups), 0x74 (block devices) as {offset, num_entries,
    # entry_size}; offsets are relative to the end of the header.
    def desc(off):
        o, n, esz = struct.unpack_from("<III", hdr, off)
        return hdr_off + header_size + o, n, esz

    p_off, nparts, p_esz = desc(0x50)
    e_off, nextents, e_esz = desc(0x5c)

    parts = []
    for i in range(nparts):
        base = p_off + i * p_esz
        name = img.read(base, 36).split(b"\0")[0].decode()
        attrs, first_extent, num_extents, group = struct.unpack(
            "<IIII", img.read(base + 36, 16))
        parts.append(dict(name=name, attrs=attrs, first_extent=first_extent,
                          num_extents=num_extents, group=group, extents=[]))

    extents = []
    for i in range(nextents):
        num_sectors, target_type, target_data, target_source, _pad = \
            struct.unpack("<QIIII", img.read(e_off + i * e_esz, 24))
        extents.append((num_sectors, target_type, target_data, target_source))

    for p in parts:
        for i in range(p["num_extents"]):
            p["extents"].append(extents[p["first_extent"] + i])

    return dict(block_size=block_size, parts=parts)


def cmd_list(chunks):
    meta = metadata(SparseImage(chunks))
    print(f"logical block size: {meta['block_size']}")
    for p in meta["parts"]:
        sectors = sum(e[0] for e in p["extents"])
        print(f"{p['name']:24s} {sectors * 512 / (1024**3):8.2f} GiB  "
              f"attrs={p['attrs']:#x} extents={p['num_extents']}")


def cmd_extract(name, outfile, chunks):
    img = SparseImage(chunks)
    meta = metadata(img)
    part = next((p for p in meta["parts"] if p["name"] == name), None)
    if not part:
        raise SystemExit(f"partition {name!r} not found")
    total = 0
    with open(outfile, "wb") as out:
        for num_sectors, target_type, target_data, target_source in part["extents"]:
            size = num_sectors * 512
            if target_type == 0:  # LINEAR
                out.write(img.read(target_data * 512, size))
            elif target_type == 1:  # ZERO
                out.write(b"\0" * size)
            else:
                raise SystemExit(f"unsupported extent type {target_type}")
            total += size
    print(f"{outfile}: {name} {total} bytes")


def main():
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    cmd = sys.argv[1]
    if cmd == "list":
        cmd_list(sys.argv[2:])
    elif cmd == "extract" and len(sys.argv) >= 5:
        cmd_extract(sys.argv[2], sys.argv[3], sys.argv[4:])
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main()
