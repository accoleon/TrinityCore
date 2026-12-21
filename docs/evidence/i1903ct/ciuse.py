"""Our Brewmasters' Celestial Infusion 1241059 shields at the first stand (stand -3 s to +29 s, cut at death): per shield its
life (tracked-aura apply -> remove), how it ended (remove_mode 4 spent by damage, 3 expired), the amount it absorbed (the
damage rows' `absorbs` 1241059 parts), and what absorbed ahead of it on the hits it took.
usage: ciuse.py DB RUN [--skip SFX,...]"""
import sqlite3, json, sys, collections, statistics
db, run = sys.argv[1], int(sys.argv[2])
skip = set(sys.argv[4].split(',')) if len(sys.argv) > 4 and sys.argv[3] == '--skip' else set()
c = sqlite3.connect(db)
shields, modes, ahead, alive = [], collections.Counter(), collections.Counter(), 0.0
for g, name in c.execute("select guid,name from bot where class=10"):
    if name[-2:] in skip:
        continue
    st = c.execute("select min(t) from event where run_id=? and guid=? and feature='pull' and type='chain' and json_extract(payload,'$.result')='stand'", (run, g)).fetchone()[0]
    if not st:
        continue
    lo, hi = st - 3000, st + 29000
    death = c.execute("select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t>=?", (run, g, lo)).fetchone()[0]
    end = min(hi, death) if death else hi
    alive += (end - lo) / 1000
    cur = None
    rows = c.execute("select t,feature,payload from event where run_id=? and guid=? and t between ? and ? and ((feature='metrics' and type='aura' and json_extract(payload,'$.spell')=1241059) or (feature='damage' and type='taken' and payload like '%1241059:%')) order by t", (run, g, lo - 16000, end)).fetchall()
    for t, f, p in rows:
        d = json.loads(p)
        if f == 'metrics':
            if d['what'] == 'apply':
                cur = {'t': t, 'abs': 0, 'in': t >= lo}
            elif cur:
                cur['life'] = (t - cur['t']) / 1000; cur['mode'] = d.get('remove_mode'); shields.append(cur); cur = None
        else:
            parts = [x.split(':') for x in d['absorbs'].split(',') if ':' in x]
            ids = [x[0] for x in parts]
            if cur is not None:
                cur['abs'] += sum(int(a) for s, a in parts if s == '1241059')
            if t >= lo:
                ahead[','.join(ids[:ids.index('1241059')]) or '-'] += 1
    if cur:
        cur['life'] = None; cur['mode'] = 'open'; shields.append(cur)
inw = [s for s in shields if s['in']]
print(f"shields cast in the window: {len(inw)} over {alive:.0f} tank-alive s ({len(inw) / alive * 30:.2f} per 30 s)")
print("absorbed per shield: median", int(statistics.median([s['abs'] for s in inw])) if inw else '-', "life median", statistics.median([s['life'] for s in inw if s['life']]) if inw else '-')
print("end:", dict(collections.Counter(s['mode'] for s in inw)))
print("absorbed in the window /s:", int(sum(s['abs'] for s in shields) / alive))
print("absorbs ahead of it on a hit:", ahead.most_common(6))
