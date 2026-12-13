#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Generate mainline reserved-memory nodes from decompiled stock DTBs.

The stock vendor_boot DTB has the base reserved-memory list and the stock
DTBO adds/overrides some regions (ramoops, ...). This script merges both
and emits plain DTS nodes (labels and phandles dropped).

Usage: gen_reserved_mem.py vendor_boot.dts dtbo_0.dts > reserved-memory.dtsi
"""

import re
import sys

NODE_RE = re.compile(r"^(\t+)([A-Za-z0-9_]+): ([A-Za-z0-9_,.\-]+(?:@[0-9a-fA-F]+)?) \{$")
PLAIN_NODE_RE = re.compile(r"^(\t+)([A-Za-z0-9_,.\-]+(?:@[0-9a-fA-F]+)?) \{$")
PROP_RE = re.compile(r"^(\t+)([A-Za-z0-9_,.\-]+) = (.*);$")
BOOL_RE = re.compile(r"^(\t+)([A-Za-z0-9_,.\-]+);$")

KEEP = {"compatible", "reg", "no-map", "status", "ranges",
        "console-size", "record-size", "pmsg-size", "ftrace-size",
        "ecc-size"}
DROP = {"phandle"}


def reserved_block(path):
    """Return the text of the reserved-memory block (brace balanced)."""
    text = open(path, encoding="utf-8", errors="replace").read()
    start = text.index("reserved_memory: reserved-memory {")
    depth = 0
    for i in range(start, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return text[start:i + 1]
    raise SystemExit("unbalanced reserved-memory block")


def parse_reserved(path):
    """Return {node_name: {prop: value_or_True}} for a reserved-memory block."""
    nodes = {}
    cur = None
    depth = None
    for line in reserved_block(path).splitlines():
        line = line.rstrip("\n")
        m = NODE_RE.match(line) or PLAIN_NODE_RE.match(line)
        if m and m.group(1) == "\t\t" and cur is None:
            name = m.group(3) if m.lastindex == 3 else m.group(2)
            if "@" in name:
                cur = name
                nodes.setdefault(cur, {})
                depth = "\t\t"
            continue
        if cur is None:
            continue
        if line == depth + "};":
            cur = None
            continue
        pm = PROP_RE.match(line)
        if pm and pm.group(1) == depth + "\t":
            nodes[cur][pm.group(2)] = pm.group(3)
            continue
        bm = BOOL_RE.match(line)
        if bm and bm.group(1) == depth + "\t":
            nodes[cur][bm.group(2)] = True
    return nodes


def parse_overlay(path):
    """Return reserved-memory additions from DTBO fragments."""
    text = open(path, encoding="utf-8", errors="replace").read()
    nodes = {}
    for m in re.finditer(
            r"fragment@\d+ \{\s*target = <&reserved_memory>;\s*__overlay__ \{(.*?)\n\t\t\};",
            text, re.S):
        body = m.group(1)
        cur = None
        for line in body.splitlines():
            nm = NODE_RE.match(line) or PLAIN_NODE_RE.match(line)
            if nm and nm.group(1) == "\t\t\t":
                name = nm.group(3) if nm.lastindex == 3 else nm.group(2)
                cur = name
                nodes.setdefault(cur, {})
                continue
            if cur is None:
                continue
            if line == "\t\t\t};":
                cur = None
                continue
            pm = PROP_RE.match(line)
            if pm and pm.group(1) == "\t\t\t\t":
                nodes[cur][pm.group(2)] = pm.group(3)
            bm = BOOL_RE.match(line)
            if bm and bm.group(1) == "\t\t\t\t":
                nodes[cur][bm.group(2)] = True
    return nodes


def emit(nodes):
    print("reserved-memory {")
    print("\t#address-cells = <2>;")
    print("\t#size-cells = <2>;")
    print("\tranges;")
    print()
    for name, props in nodes.items():
        print(f"\t{name} {{")
        for prop, val in props.items():
            if prop in DROP or prop not in KEEP:
                continue
            if val is True:
                print(f"\t\t{prop};")
            else:
                print(f"\t\t{prop} = {val};")
        print("\t};")
        print()
    print("};")


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    nodes = parse_reserved(sys.argv[1])
    nodes.update(parse_overlay(sys.argv[2]))
    emit(nodes)


if __name__ == "__main__":
    main()
