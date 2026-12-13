#!/usr/bin/env python3
import struct, sys

def be32(d, o): return struct.unpack_from('>I', d, o)[0]

def parse(fn):
    d = open(fn, 'rb').read()
    magic, totalsize, off_struct, off_strings, off_rsv, version, last_comp, bootcpu, size_strings, size_struct = struct.unpack_from('>10I', d, 0)
    assert magic == 0xd00dfeed, hex(magic)
    strings = d[off_strings:off_strings+size_strings]
    pos = off_struct
    stack = []
    nodes = []  # (path, props dict)
    while pos < off_struct + size_struct:
        tok = be32(d, pos); pos += 4
        if tok == 1:
            end = d.index(b'\0', pos)
            name = d[pos:end].decode('utf-8', 'replace')
            pos = (end + 4) & ~3
            stack.append(name)
            nodes.append(('/' + '/'.join([x for x in stack if x]), {}))
        elif tok == 2:
            if stack: stack.pop()
        elif tok == 3:
            ln, nameoff = struct.unpack_from('>II', d, pos); pos += 8
            end = strings.index(b'\0', nameoff)
            pname = strings[nameoff:end].decode('utf-8', 'replace')
            val = d[pos:pos+ln]; pos = (pos + ln + 3) & ~3
            if nodes:
                nodes[-1][1][pname] = val
        elif tok == 4:
            pass
        elif tok == 9:
            break
        else:
            raise RuntimeError('bad token %d at %d' % (tok, pos))
    return nodes

def sval(v):
    return v.rstrip(b'\0').decode('utf-8', 'replace') if isinstance(v, (bytes, bytearray)) else str(v)

if __name__ == '__main__':
    fn = sys.argv[1]
    nodes = parse(fn)
    print('nodes', len(nodes))
    for path, props in nodes[:5]:
        print(path, {k: sval(v)[:120] for k, v in props.items() if k in ('model','compatible','device_type')})
    if len(sys.argv) > 2:
        import re
        pat = sys.argv[2]
        for path, props in nodes:
            if re.search(pat, path, re.I):
                print('==', path)
                for k, v in props.items():
                    txt = sval(v)
                    if len(txt) > 200: txt = txt[:200] + '...'
                    print('  %-28s %s' % (k, txt))
