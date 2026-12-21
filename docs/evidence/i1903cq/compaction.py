"""Per second from the first stand: the pack's spread and how many stand within 8 yd of the tank (Group.pull.stand_pack), median over parties; then what holds the far creatures."""
import sqlite3, json, sys, statistics, collections
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
per = collections.defaultdict(list); far = collections.Counter(); farv = collections.Counter(); moving = collections.Counter(); n = 0
chains = {}
for g, p in c.execute("select guid,payload from event where run_id=? and type='stand_pack' order by t", (run,)):
    d = json.loads(p)
    ch = chains.setdefault(g, d['chain'])
    if d['chain'] != ch: continue
    s = int(round(d['s']))
    if s % 2: continue
    per[s].append((d['fighting'], d['near'], d['spread_yd'], d['far_yd'], d['tank_moving']))
    if s >= 6:
        n += 1
        for f in filter(None, d['far'].split(';')):
            entry, yd, spell, victim, state = f.split(':')
            far[entry] += 1; farv['casting' if spell != '0' else ('on tank' if victim == 'tank' else 'victim ' + ('none' if victim == 'none' else 'member'))] += 1; moving[state] += 1
print("s   parties fighting near(<=8yd) spread_yd far_yd tank_moving (medians)")
for s in sorted(per):
    v = per[s]
    print(f"+{s:<3} {len(v):3d} {statistics.median(x[0] for x in v):6.0f} {statistics.median(x[1] for x in v):6.0f} {statistics.median(x[2] for x in v):9.1f} {statistics.median(x[3] for x in v):6.1f} {sum(x[4] for x in v)}/{len(v)}")
print("far creatures from +6 s (rows", n, "):", far.most_common(8))
print("why:", farv.most_common(), "state:", moving.most_common())
