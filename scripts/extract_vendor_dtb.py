#!/usr/bin/env python3
"""Extract DTBs from a Motorola vendor_boot.img and dtbo.img.

Usage:
  ./extract_vendor_dtb.py vendor_boot.img dtbo.img outdir

The dtbo header on this device is big-endian; the vendor_boot header is
little-endian Android vendor_boot v4.
"""
import os
import struct
import sys


def be32(d, o):
    return struct.unpack_from('>I', d, o)[0]


def extract_dtbo(path, outdir):
    d = open(path, 'rb').read()
    magic, total, hdr, entsz, cnt, entoff, page, ver = struct.unpack_from('>8I', d, 0)
    if magic != 0xd7b7ab1e:
        raise SystemExit('bad dtbo magic: %#x' % magic)
    os.makedirs(outdir, exist_ok=True)
    for i in range(cnt):
        sz, off, _id, _rev = struct.unpack_from('>4I', d, entoff + i * entsz)
        blob = d[off:off + sz]
        if blob[:4] != b'\xd0\x0d\xfe\xed':
            raise SystemExit('dtbo entry %d is not FDT' % i)
        out = os.path.join(outdir, 'dtbo_%d.dtb' % i)
        open(out, 'wb').write(blob)
        print('%s (%d bytes)' % (out, len(blob)))


def extract_vendor_boot(path, outdir):
    d = open(path, 'rb').read()
    if d[:8] != b'VNDRBOOT':
        raise SystemExit('bad vendor_boot magic')
    page = struct.unpack_from('<I', d, 12)[0]
    vr_size = struct.unpack_from('<I', d, 24)[0]
    dtb_size = struct.unpack_from('<I', d, 2100)[0]
    dtb_off = ((page + vr_size + page - 1) // page) * page
    blob = d[dtb_off:dtb_off + dtb_size]
    if blob[:4] != b'\xd0\x0d\xfe\xed':
        raise SystemExit('vendor_boot dtb is not FDT')
    os.makedirs(outdir, exist_ok=True)
    out = os.path.join(outdir, 'vendor_boot.dtb')
    open(out, 'wb').write(blob)
    print('%s (%d bytes)' % (out, len(blob)))


if __name__ == '__main__':
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    extract_vendor_boot(sys.argv[1], sys.argv[3])
    extract_dtbo(sys.argv[2], sys.argv[3])
