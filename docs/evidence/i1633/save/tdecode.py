"""Decode two talent export strings node by node (no node ids: position in ascending node order) and list the positions that differ."""
import sys
A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
def bits(s):
    for c in s:
        v = A.index(c)
        for i in range(6):
            yield (v >> i) & 1
def decode(s):
    b = bits(s)
    def rd(n):
        v = 0
        for i in range(n):
            v |= next(b) << i
        return v
    ver, spec = rd(8), rd(16)
    for _ in range(128): rd(1)
    nodes = []
    try:
        while True:
            sel = rd(1)
            if not sel:
                nodes.append(None); continue
            pur = rd(1)
            if not pur:
                nodes.append(("granted",)); continue
            part = rd(1); rank = rd(6) if part else None
            ch = rd(1); idx = rd(2) if ch else None
            nodes.append(("paid", rank, idx))
    except StopIteration:
        pass
    while nodes and nodes[-1] is None: nodes.pop()
    return ver, spec, nodes
def compare(a, b):
    va, sa, na = decode(a); vb, sb, nb = decode(b)
    out = []
    for i in range(max(len(na), len(nb))):
        x = na[i] if i < len(na) else None; y = nb[i] if i < len(nb) else None
        if x != y: out.append((i, x, y))
    return (va, sa, vb, sb), out
if __name__ == "__main__":
    print(compare(sys.argv[1], sys.argv[2]))
