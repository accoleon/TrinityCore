"""Devastating Power 1310414 stacks gained per minute by our Brewmasters (and every bot with the Twisted Horror's Tendril,
read from its white rows): the rise of the 1310414 amount between consecutive auto attack rows over 70 rating a stack, in
the window from the first stand -3 s to +29 s, and over every white row of the run (gaps over 5 s not counted).
usage: dprate.py DB RUN [--skip SFX,...] [--stack N]"""
import sqlite3, json, sys, collections
db, run = sys.argv[1], int(sys.argv[2])
args = sys.argv[3:]
skip = set(args[args.index('--skip') + 1].split(',')) if '--skip' in args else set()
per = float(args[args.index('--stack') + 1]) if '--stack' in args else 70.0
c = sqlite3.connect(db)
out = collections.defaultdict(lambda: [0.0, 0.0, 0.0, 0.0, []])
stand = {}
for g, name in c.execute("select guid,name from bot where class=10").fetchall():
    stand[name[-2:]] = c.execute("select min(t) from event where guid=? and run_id=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand'", (g, run)).fetchone()[0]
for g, name, cls in c.execute("select guid,name,class from bot").fetchall():
    if name[-2:] in skip or name[-2:] not in stand:
        continue
    st = stand[name[-2:]]
    prev = None
    for t, p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='white' order by t", (run, g)):
        d = json.loads(p)
        if 'crit_rating' not in d:
            continue
        dp = sum(float(a) for s, a in (x.split(':') for x in (d.get('auras') or '').split(',') if ':' in x) if s == '1310414')
        if prev and t - prev[0] <= 5000:
            o = out[cls]
            gain = max(0.0, dp - prev[1]) / per
            o[0] += gain; o[1] += (t - prev[0]) / 1000
            if st and st - 3000 <= t <= st + 29000:
                o[2] += gain; o[3] += (t - prev[0]) / 1000; o[4].append(dp / per)
        prev = (t, dp)
for cls, (g, s, gs, ss, stk) in sorted(out.items()):
    if not g:
        continue
    stk.sort()
    print(f"class {cls}: run {g / s * 60:.1f} stacks/min over {s:.0f} s; stand window {gs / max(ss, 1) * 60:.1f} stacks/min over {ss:.0f} s, stacks median {stk[len(stk) // 2] if stk else 0:.0f}")
