#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Cross-check enabled DTB nodes against drivers built into the kernel.

Usage: check_dtb_drivers.py <dtb> <modules.builtin.modinfo> [Image]

Finds nodes with status "okay"/"ok" (or no status) whose compatible list
has no matching built-in OF driver alias. When the kernel Image is given,
compatible strings present in the binary also count as matched (built-in
drivers without MODULE_DEVICE_TABLE do not appear in modinfo).
"""

import os
import re
import subprocess
import sys


def compatibles_from_dtb(dtb):
    text = subprocess.run([os.environ.get("DTC", "dtc"),
                           "-I", "dtb", "-O", "dts", dtb],
                          capture_output=True, text=True, check=True).stdout
    nodes = []
    stack = []
    for line in text.splitlines():
        m = re.match(r"^\s*([A-Za-z0-9_,.\-]+)(@[0-9a-fA-F]+)? \{", line)
        if m:
            stack.append(dict(name=m.group(1) + (m.group(2) or ""),
                              compatible=None, status=None))
            continue
        if re.match(r"^\s*\};", line):
            if stack:
                nodes.append(stack.pop())
            continue
        if stack:
            cm = re.match(r'^\s*compatible = (.*);', line)
            if cm:
                stack[-1]["compatible"] = re.findall(r'"([^"]+)"', cm.group(1))
            sm = re.match(r'^\s*status = "([^"]+)";', line)
            if sm:
                stack[-1]["status"] = sm.group(1)
    return nodes


def builtin_aliases(modinfo):
    data = open(modinfo, "rb").read().decode(errors="replace")
    aliases = set()
    for field in data.split("\0"):
        if field.startswith("of:"):
            # of:NT<null>Cqcom,foo or of:Nfoo<null>T...C...
            for part in field.split("\x00"):
                m = re.search(r"C(.+)$", part)
                if m:
                    aliases.add(m.group(1))
    # fallback: plain string scan
    for m in re.finditer(r"of:[^\x00]*?C([A-Za-z0-9_,.\-]+)", data):
        aliases.add(m.group(1))
    return aliases


def main():
    if len(sys.argv) not in (3, 4):
        raise SystemExit(__doc__)
    dtb, modinfo = sys.argv[1], sys.argv[2]
    aliases = builtin_aliases(modinfo)
    image = open(sys.argv[3], "rb").read() if len(sys.argv) == 4 else b""
    enabled = [n for n in compatibles_from_dtb(dtb)
               if n["compatible"] and n["status"] not in ("disabled", "fail")]
    handled_by_core = {"arm,armv8", "arm,psci-1.0", "arm,gic-v3",
                       "arm,armv8-timer", "fixed-clock", "fixed-factor-clock",
                       "simple-bus", "shared-dma-pool", "ramoops"}
    unmatched = []
    for n in enabled:
        if any(c in handled_by_core for c in n["compatible"]):
            continue
        if any(c in aliases for c in n["compatible"]):
            continue
        if image and any(c.encode() in image for c in n["compatible"]):
            continue
        unmatched.append(n)
    print(f"{len(enabled)} enabled nodes with compatible, "
          f"{len(unmatched)} without a built-in driver:")
    for n in unmatched:
        print(f"  {n['name']:40s} {' '.join(n['compatible'])}")


if __name__ == "__main__":
    main()
