"""Strict stalls by 20 yd cell (read-only): cell.py <window.sqlite> <stall.txt> [x,y,z].
For each 'no damage, no heal' stall stall.py listed, the member's position mid-stall (its event row with a position
nearest the stall's midpoint, map 33), cell = round(x/20)*20, round(y/20)*20, round(z/10)*10. Prints the cell
counts and, when a cell is given, that cell's count and stalls."""
import sqlite3, sys, re, collections
c = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
want = tuple(int(v) for v in sys.argv[3].split(',')) if len(sys.argv) > 3 else None
cells = collections.Counter(); hits = []
for block in open(sys.argv[2]).read().split('== ')[1:]:
    g = block.split()[0]
    if not g.startswith('Party'):
        continue
    E = c.execute("select min(t) from event where feature='run' and type='enter' and json_extract(payload,'$.group')=?", (g,)).fetchone()[0]
    m = re.search(r"stalls >15 s \(no damage, no heal\) \d+: (\[.*\])", block)
    for name, cls, start, dur in eval(m.group(1)):
        guid = c.execute("select guid from bot where name=?", (name,)).fetchone()[0]
        mid = E + int((start + dur / 2) * 1000)
        r = c.execute("select x, y, z from event where guid=? and map=33 and x is not null and t between ? and ? order by abs(t-?) limit 1",
                      (guid, mid - 30000, mid + 30000, mid)).fetchone()
        cell = (round(r[0] / 20) * 20, round(r[1] / 20) * 20, round(r[2] / 10) * 10) if r else None
        cells[cell] += 1
        if cell == want:
            hits.append((g[-2:], name, cls, start, dur, tuple(round(v, 1) for v in r)))
print("cells:", ', '.join(f"{k}:{v}" for k, v in cells.most_common(12)))
if want:
    print(f"cell {want}: {len(hits)} stalls, {round(sum(h[4] for h in hits))} s")
    for h in hits:
        print("  ", h)
