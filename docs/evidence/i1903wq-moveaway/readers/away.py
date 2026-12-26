"""Moves away per key: consecutive samples of a creature on a party member, 1.6 s apart at most, in which it comes 2 yd or more further from that member's old and new
place. Left out: a sample while it casts, channels or is under control. away.py LO HI EVENTS.sqlite... : seconds of the key's clock from the first blow of the second
gather when LO is negative no more than -1000 (then LO+1000, HI count from it)."""
import sqlite3, sys, bisect, collections, statistics
from math import hypot
sys.path.insert(0, str(__import__('pathlib').Path(__file__).parent))
from gatherstart import start
def steps(db, lo, hi, rel):
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    for k, inst, st in c.execute("select id,instance_id,started_ms from keystone_run order by id").fetchall():
        g = dict(c.execute("select guid,name from keystone_member where keystone_run=?", (k,))); lab = next(iter(g.values()))[-2:]
        z = st + (start(c, k, inst, st) or 1e9) * 1000 if rel else st
        u2g = {u: l for u, l, n in c.execute("select id,low,name from unit where entry=0") if g.get(l) == n}
        mem = {}
        for m in g:
            r = c.execute("select t,x/100.0,y/100.0 from member_sample where guid=? and instance_id=? and t between ? and ? order by t", (m, inst, z + lo*1000 - 3000, z + hi*1000 + 3000)).fetchall()
            mem[m] = ([a[0] for a in r], r)
        def at(m, t):
            tt, r = mem[m]; i = bisect.bisect(tt, t)
            if not 0 < i < len(tt): return None
            a, b = r[i-1], r[i]; f = (t - a[0]) / max(1, b[0] - a[0]); return a[1] + (b[1]-a[1])*f, a[2] + (b[2]-a[2])*f
        tr = collections.defaultdict(list)
        for r in c.execute("select t,unit,name,x/100.0,y/100.0,flags,target,entry from creature_sample s join unit u on u.id=s.unit where instance_id=? and t between ? and ? order by t", (inst, z + lo*1000, z + hi*1000)): tr[r[1]].append(r)
        yield lab, None
        for u, v in tr.items():
            for a, b in zip(v, v[1:]):
                m = u2g.get(a[6])
                if m is None or b[6] != a[6] or b[0] - a[0] > 1600 or (a[5] or 0) & 88 or (b[5] or 0) & 88: continue
                p, q = at(m, a[0]), at(m, b[0])
                if not p or not q: continue
                away = min(hypot(b[3]-w[0], b[4]-w[1]) - hypot(a[3]-w[0], a[4]-w[1]) for w in (p, q))
                yield lab, (u, a[2], (a[0]-st)/1000, a[3], a[4], b[3], b[4], hypot(b[3]-a[3], b[4]-a[4]), away, hypot(a[3]-p[0], a[4]-p[1]))
if __name__ == "__main__":
    lo, hi = float(sys.argv[1]), float(sys.argv[2]); rel = lo <= -1000; lo += 1000 if rel else 0
    for db in sys.argv[3:]:
        n = collections.Counter(); ent = collections.Counter(); tot = moved = 0; watched = collections.Counter(); far = []
        for lab, r in steps(db, lo, hi, rel):
            if r is None: n[lab] += 0; continue
            tot += 1; moved += r[7] > 1; watched[r[1]] += 1
            if r[8] >= 2: n[lab] += 1; ent[r[1]] += 1; far.append((lab,) + r)
        v = sorted(n.values())
        print(f"{db}: keys {len(v)}, steps {tot}, of them running {moved}, away {len(far)} ({100*len(far)/max(1,moved):.2f}% of the running), from over 8 yd {sum(r[10] > 8 for r in far)}; per key mean {statistics.mean(v):.2f}", v)
        print("   ", ", ".join(f"{e} {k} of {watched[e]}" for e, k in ent.most_common()))
        for r in (far if len(far) < 40 else []): print("    %s %s %d %.1f s (%.0f,%.0f)->(%.0f,%.0f) way %.1f away %.1f from %.0f" % (r[0], r[2], r[1], *r[3:]))
