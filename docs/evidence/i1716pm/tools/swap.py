"""Re-encode a loadout string with nodes removed and added (each a 1-rank, non-choice node)."""
import sys
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
from wowdb2.db2 import open_table
B64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"
s, drop, add = sys.argv[1], {int(x) for x in sys.argv[2].split(',')}, {int(x) for x in sys.argv[3].split(',')}
bl = [(B64.index(c) >> i) & 1 for c in s for i in range(6)]
pos = 0
def take(n):
    global pos
    v = sum(bl[pos + i] << i for i in range(n)); pos += n; return v
out = []
def put(v, n):
    out.extend((v >> i) & 1 for i in range(n))
put(take(8), 8); put(take(16), 16)
for _ in range(4): put(take(32), 32)
nodes = sorted(r.id for r in open_table('TraitNode').records if r['TraitTreeID'] == 795)
for n in nodes:
    sel = take(1)
    rec = None
    if sel:
        pur = take(1); rec = [pur, None, None]
        if pur:
            if take(1): rec[1] = take(6)
            if take(1): rec[2] = take(2)
    if n in drop:
        assert rec and rec[0] == 1, n; rec = None
    if n in add:
        assert rec is None, n; rec = [1, None, None]
    if rec is None:
        put(0, 1); continue
    put(1, 1); put(rec[0], 1)
    if rec[0]:
        if rec[1] is None: put(0, 1)
        else: put(1, 1); put(rec[1], 6)
        if rec[2] is None: put(0, 1)
        else: put(1, 1); put(rec[2], 2)
while len(out) % 6: out.append(0)
print(''.join(B64[sum(out[i + j] << j for j in range(6))] for i in range(0, len(out), 6)))
