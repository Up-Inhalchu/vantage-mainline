#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Android boot / vendor_boot image v4 packer and unpacker (ALOR/vantage).

Layouts follow the stock XT2603-1 images:

  boot.img v4
    header (1584 bytes, page aligned) | kernel | ramdisk

  vendor_boot.img v4
    header (2128 bytes, page aligned) | vendor ramdisk | dtb |
    vendor ramdisk table | bootconfig
"""

import argparse
import os
import struct
import sys

PAGE = 4096
BOOT_MAGIC = b"ANDROID!"
VENDOR_MAGIC = b"VNDRBOOT"

BOOT_HEADER_SIZE = 1584
VENDOR_HEADER_SIZE = 2128
CMDLINE_SIZE = 1536
VENDOR_CMDLINE_SIZE = 2048

# Defaults copied from the stock fw_vantage/vendor_boot.img header.
VENDOR_KERNEL_ADDR = 0x8000
VENDOR_RAMDISK_ADDR = 0x1000000
VENDOR_TAGS_ADDR = 0x100
VENDOR_DTB_ADDR = 0x1F00000


def pad(n):
    return (PAGE - (n % PAGE)) % PAGE


def write_aligned(f, data):
    f.write(data)
    f.write(b"\0" * pad(len(data)))


def read_aligned(f, size):
    data = f.read(size)
    f.read(pad(size))
    return data


def pack_boot(args):
    kernel = open(args.kernel, "rb").read() if args.kernel else b""
    ramdisk = open(args.ramdisk, "rb").read() if args.ramdisk else b""
    cmdline = args.cmdline.encode()[:CMDLINE_SIZE]

    hdr = bytearray(BOOT_HEADER_SIZE)
    hdr[0:8] = BOOT_MAGIC
    struct.pack_into("<I", hdr, 8, len(kernel))
    struct.pack_into("<I", hdr, 12, len(ramdisk))
    struct.pack_into("<I", hdr, 16, 0)  # os_version
    struct.pack_into("<I", hdr, 20, BOOT_HEADER_SIZE)
    struct.pack_into("<I", hdr, 40, 4)  # header_version
    hdr[44:44 + len(cmdline)] = cmdline

    with open(args.output, "wb") as f:
        write_aligned(f, bytes(hdr))
        write_aligned(f, kernel)
        write_aligned(f, ramdisk)
    print(f"{args.output}: boot v4 kernel={len(kernel)} ramdisk={len(ramdisk)}")


def pack_vendor(args):
    ramdisk = open(args.ramdisk, "rb").read() if args.ramdisk else b""
    dtb = open(args.dtb, "rb").read() if args.dtb else b""
    bootconfig = open(args.bootconfig, "rb").read() if args.bootconfig else b""
    cmdline = args.cmdline.encode()[:VENDOR_CMDLINE_SIZE]

    hdr = bytearray(VENDOR_HEADER_SIZE)
    hdr[0:8] = VENDOR_MAGIC
    struct.pack_into("<I", hdr, 8, 4)  # header_version
    struct.pack_into("<I", hdr, 12, PAGE)
    struct.pack_into("<I", hdr, 16, VENDOR_KERNEL_ADDR)
    struct.pack_into("<I", hdr, 20, VENDOR_RAMDISK_ADDR)
    struct.pack_into("<I", hdr, 24, len(ramdisk))
    hdr[28:28 + len(cmdline)] = cmdline
    struct.pack_into("<I", hdr, 2076, VENDOR_TAGS_ADDR)
    struct.pack_into("<I", hdr, 2096, VENDOR_HEADER_SIZE)
    struct.pack_into("<I", hdr, 2100, len(dtb))
    struct.pack_into("<Q", hdr, 2104, VENDOR_DTB_ADDR)

    table = b""
    if ramdisk:
        # One 108-byte table entry describing the whole vendor ramdisk,
        # same as the stock image.
        entry = bytearray(108)
        struct.pack_into("<I", entry, 0, len(ramdisk))  # ramdisk size
        struct.pack_into("<I", entry, 4, 0)             # ramdisk offset
        struct.pack_into("<I", entry, 8, 1)             # type: platform
        struct.pack_into("<I", entry, 12, 0)            # board id
        struct.pack_into("<I", entry, 16, 0)            # page size
        struct.pack_into("<I", entry, 20, 0)            # name length
        table = bytes(entry)
    struct.pack_into("<4I", hdr, 2112, len(table),
                     1 if ramdisk else 0, 108, len(bootconfig))

    with open(args.output, "wb") as f:
        write_aligned(f, bytes(hdr))
        if ramdisk:
            write_aligned(f, ramdisk)
        if dtb:
            write_aligned(f, dtb)
        if table:
            write_aligned(f, table)
        if bootconfig:
            f.write(bootconfig)
    print(f"{args.output}: vendor_boot v4 ramdisk={len(ramdisk)} dtb={len(dtb)}")


def unpack(args):
    os.makedirs(args.outdir, exist_ok=True)
    with open(args.image, "rb") as f:
        data = f.read()

    if data[:8] == BOOT_MAGIC:
        ks, rs = struct.unpack_from("<II", data, 8)
        hs, = struct.unpack_from("<I", data, 20)
        off = PAGE
        open(os.path.join(args.outdir, "kernel"), "wb").write(data[off:off + ks])
        off += ks + pad(ks)
        open(os.path.join(args.outdir, "ramdisk"), "wb").write(data[off:off + rs])
        print(f"boot v4 kernel={ks} ramdisk={rs} header_size={hs}")
    elif data[:8] == VENDOR_MAGIC:
        hv, ps, ka, ra, vrs = struct.unpack_from("<5I", data, 8)
        tags, = struct.unpack_from("<I", data, 2076)
        hs, dsz = struct.unpack_from("<II", data, 2096)
        da, = struct.unpack_from("<Q", data, 2104)
        tbl, num, esz, bc = struct.unpack_from("<4I", data, 2112)
        off = PAGE
        open(os.path.join(args.outdir, "vendor_ramdisk"), "wb").write(data[off:off + vrs])
        off += vrs + pad(vrs)
        open(os.path.join(args.outdir, "dtb"), "wb").write(data[off:off + dsz])
        off += dsz + pad(dsz)
        open(os.path.join(args.outdir, "ramdisk_table"), "wb").write(data[off:off + tbl])
        off += tbl + pad(tbl)
        open(os.path.join(args.outdir, "bootconfig"), "wb").write(data[off:off + bc])
        cmdline = data[28:28 + VENDOR_CMDLINE_SIZE].split(b"\0")[0].decode(errors="replace")
        print(f"vendor_boot v4 hv={hv} page={ps} kernel_addr={ka:#x} "
              f"ramdisk_addr={ra:#x} ramdisk={vrs} dtb={dsz} dtb_addr={da:#x} "
              f"tags={tags:#x} table={tbl}/{num}x{esz} bootconfig={bc}")
        print(f"cmdline: {cmdline}")
    else:
        sys.exit(f"{args.image}: unknown image magic {data[:8]!r}")


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    sub = ap.add_subparsers(dest="cmd", required=True)

    u = sub.add_parser("unpack")
    u.add_argument("image")
    u.add_argument("outdir")
    u.set_defaults(func=unpack)

    b = sub.add_parser("pack-boot")
    b.add_argument("--kernel", help="kernel image (omit for init_boot)")
    b.add_argument("--ramdisk")
    b.add_argument("--cmdline", default="")
    b.add_argument("-o", "--output", required=True)
    b.set_defaults(func=pack_boot)

    v = sub.add_parser("pack-vendor")
    v.add_argument("--dtb")
    v.add_argument("--ramdisk")
    v.add_argument("--bootconfig")
    v.add_argument("--cmdline", default="")
    v.add_argument("-o", "--output", required=True)
    v.set_defaults(func=pack_vendor)

    args = ap.parse_args()
    args.func(args)


if __name__ == "__main__":
    main()
