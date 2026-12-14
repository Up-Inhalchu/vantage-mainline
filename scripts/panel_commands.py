#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Convert downstream DSI command hex blobs into mainline-style C commands.

The vendor devicetree stores command sequences as flat hex lists in the
downstream dsi_cmd_desc format:

    dtype(1) last(1) vc(1) ack(1) wait(1) payload_len_be(2) payload...

This script splits a blob into single commands and prints them as C.

Usage: panel_commands.py <file-with-hex-blob> [name]
   or: panel_commands.py --dts <panel.dts> [prop-name]
"""

import re
import sys

# dtype(1) last(1) vc(1) ack(1) wait(2, LE) len(1) payload...
HEADER = 7


def parse_blob(data):
    cmds = []
    i = 0
    while i + HEADER <= len(data):
        dtype = data[i]
        wait = data[i + 4] | (data[i + 5] << 8)
        plen = data[i + 6]
        payload = data[i + HEADER:i + HEADER + plen]
        if len(payload) != plen:
            break
        cmds.append((dtype, wait, payload))
        i += HEADER + plen
    return cmds


def to_calls(cmds, ctx="dsi_ctx"):
    """Emit mipi_dsi_dcs_write_seq_multi() calls with delays."""
    out = []
    for dtype, wait, payload in cmds:
        if not payload:
            continue
        cmd, params = payload[0], payload[1:]
        args = ", ".join(f"0x{b:02x}" for b in params)
        fn = "mipi_dsi_dcs_write_seq_multi"
        if dtype == 0x29:
            fn = "mipi_dsi_generic_write_seq_multi"
        call = f"\t{fn}(&{ctx}, 0x{cmd:02x}" + (f", {args}" if args else "") + ");"
        out.append(call)
        if wait:
            out.append(f"\tmipi_dsi_msleep(&{ctx}, {wait});")
    return "\n".join(out)


def to_c(cmds, name):
    out = [f"/* generated from the vendor panel data: {len(cmds)} commands */"]
    for n, (dtype, wait, payload) in enumerate(cmds):
        hexed = ", ".join(f"0x{b:02x}" for b in payload)
        out.append(f"/* cmd {n}: dtype 0x{dtype:02x} wait {wait} ms */")
        out.append(f"static const u8 {name}_{n}[] = {{ {hexed} }};")
    out.append("")
    out.append(f"static const struct dsi_cmd {name}[] = {{")
    for n, (dtype, wait, payload) in enumerate(cmds):
        out.append(f"\t{{ {name}_{n}, sizeof({name}_{n}), {wait} }},")
    out.append("};")
    return "\n".join(out)


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if "--dts" in sys.argv:
        text = open(sys.argv[2]).read()
        name = sys.argv[3] if len(sys.argv) > 3 else "qcom,mdss-dsi-on-command"
        m = re.search(re.escape(name) + r"\s*=\s*\[(.*?)\];", text, re.S)
        if not m:
            raise SystemExit(f"{name} not found")
        data = [int(x, 16) for x in re.findall(r"[0-9a-fA-F]{2}", m.group(1))]
    else:
        text = open(sys.argv[1]).read()
        data = [int(x, 16) for x in re.findall(r"[0-9a-fA-F]{2}", text)]
    if "--calls" in sys.argv:
        cmds = parse_blob(data)
        print(to_calls(cmds))
    else:
        print(to_c(parse_blob(data), "panel_cmd"))


if __name__ == "__main__":
    main()
