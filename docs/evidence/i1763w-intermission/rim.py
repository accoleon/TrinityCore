"""Soulcoil Well rim trap: per encounter, Intermission only (crossing .. Stage Two from the Server.log lines), the bots that the
Soulcoil Well's hazard avoidance stepped back out (avoid/hazard source Soulcoil Well), the count and the span first..last."""
import sqlite3, json, sys, collections, re
db, log = sys.argv[1], sys.argv[2]
R = re.compile(r'\[3470 t=([\d.]+)s i(\d+)\] .*stage (Stage One -> Intermission|Intermission -> Stage Two)')
st = collections.defaultdict(dict)
for line in open(log, errors='replace'):
    m = R.search(line)
    if m: st[m.group(2)][m.group(3)[:5]] = float(m.group(1))
c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
for enc, inst, o in c.execute('select id, instance_id, opened_ms from encounter where encounter_id=3470').fetchall():
    s = st.get(str(inst), {})
    a, b = s.get('Stage'), s.get('Inter')
    if a is None or b is None: continue
    per = collections.defaultdict(list)
    for t, name in c.execute("select t, b.name from event e join bot b on b.guid=e.guid where t between ? and ? and feature='avoid' and type='hazard' and payload like '%Soulcoil Well%' and e.guid in (select guid from encounter_player where encounter=?)", (o + a * 1000, o + b * 1000, enc)):
        per[name].append((t - o) / 1000)
    tot = sum(len(v) for v in per.values())
    span = sum(max(v) - min(v) for v in per.values())
    print(f"enc {enc} (i{inst}) Intermission {a:.1f}-{b:.1f}: {len(per)} bots stepped out of the Soulcoil Well {tot} times; summed first-last span {span:.0f} s")
    for k, v in sorted(per.items(), key=lambda kv: -len(kv[1])):
        print(f"    {k:14s} {len(v):3d}x  {min(v):6.1f}-{max(v):6.1f}")
