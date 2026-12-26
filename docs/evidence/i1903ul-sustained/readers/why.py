"""The seconds outside the bursts in which a member does not act (gaps.py), each gap with its place, creatures struck, how far it walked, the
yards to its nearest creature and to the tank, and what its events say. why.py DB SPEC [MIN_S]"""
from gaps import *
import json, math
db, spec = sys.argv[1], sys.argv[2]; lim = float(sys.argv[3]) if len(sys.argv) > 3 else 2.0
d = sqlite3.connect(f'file:{db}?mode=ro', uri=True); sm = C.Counter(); rows = []
for s in ours(db):
    o, l = lost(s, spec, lim); g = next(g for g, m in s.mem.items() if mc.SPEC_NAMES.get(m[0]) == spec); tank = next(g for g, m in s.mem.items() if m[0] in (250, 268, 104))
    by = C.defaultdict(list)
    for x, gap in l.items(): by[gap].append(x)
    pos = lambda who, t: d.execute('select x/100.0,y/100.0,flags,hp*100/max(max_hp,1) from member_sample where guid=? and run_id=? and t<=? order by t desc limit 1', (who, s.run, s.st + t * 1000)).fetchone()
    for (a, z), xs in sorted(by.items()):
        p, q, tk = pos(g, a + .5), pos(g, z), pos(tank, (a + z) / 2); m = pos(g, (a + z) / 2)
        near = sorted(math.dist(m[:2], (x / 100, y / 100)) for x, y in d.execute('select x,y from creature_sample where instance_id=? and t between ? and ? and hp>0 group by unit', (s.inst, s.st + (a + z) * 500 - 600, s.st + (a + z) * 500 + 600)))
        ev = C.Counter(f'{f}.{ty}:' + ','.join(str(v) for k, v in json.loads(pl).items() if k in ('result', 'why', 'reason', 'what', 'claim', 'owner', 'kind', 'spell_name', 'mode', 'rule'))[:60] for f, ty, pl in d.execute("select feature,type,payload from event_row where run_id=? and guid=? and t between ? and ? and feature not in ('chain','heal','timeline')", (s.run, g, s.st + a * 1000 + 300, s.st + z * 1000 - 50)))
        walk = math.dist(p[:2], q[:2]); nr = near[0] if near else 99
        cause = ('out of reach, walks' if walk > 4 else 'out of reach, stands') if nr > (8 if spec != 'Shaman-Elemental' else 40) else 'in reach, walks' if walk > 4 else 'in reach, stands'
        sm[cause] += len(xs); pl, b_ = o[xs[0]]; sm[cause, pl] += len(xs)
        rows.append((len(xs), f'{s.name} {a:6.1f} {z - a:4.1f}s {pl[:12]:12} {BINS[b_][0]}+ walk {walk:3.0f} near {nr:4.1f} n8 {sum(x < 8 for x in near)}/{len(near)} tank {math.dist(m[:2], tk[:2]):3.0f} | ' + ' ; '.join(f'{v}x {e}' for e, v in ev.most_common(5))))
n = len(ours(db)); print({k: round(v / n, 1) for k, v in sm.items() if isinstance(k, str)}); print({' / '.join(k): round(v / n, 1) for k, v in sm.most_common() if isinstance(k, tuple) and v / n > .7})
for r in sorted(rows, reverse=True)[:70]: print(r[0], r[1])
