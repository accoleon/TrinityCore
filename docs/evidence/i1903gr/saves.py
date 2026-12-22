"""What the three packs the shorter route leaves out took of the +20 parties of party run 1 (party-run-1.sqlite, run_id 50, read-only).

For each pack a party fought: `alone` = seconds in which nothing else took damage from the party (saved for certain); `share` = the sum over all
seconds of the pack's part of the party's damage (saved only if every point of it, area damage included, would have gone to something else as well).
The seconds lie between the two. usage: python3 saves.py DB"""
import collections, json, sqlite3, statistics as st, sys
c = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro&immutable=1', uri=True); R = 50
PACKS = {'16: Gatherer': (12195014,), '18: 3 Frostfangs': (12195047, 12195048, 12195049), '20: 2 Maulers': (12195091, 12195092)}
names = dict(c.execute('select guid,name from bot')); K = {}
for t, g, p in c.execute("select t,guid,payload from event where run_id=? and feature='run' and type='keystone' order by t", (R,)):
    d = json.loads(p)
    if d['result'] == 'running': K.setdefault(names[g][-2:], (t, d['instance_id']))
print('| party | pack | first hit s | dead s | damage M | alone s | share s | others alive beside, mean |\n|' + '---|' * 8); tot = collections.defaultdict(lambda: [0, 0, 0])
for s, (t0, inst) in sorted(K.items()):
    if s[0] != 't': continue
    mem = [g for g, n in names.items() if n[-2:] == s]; q = ','.join(map(str, mem)); spawn = {}
    for p, in c.execute(f"select payload from event where run_id=? and feature='pull' and type='kill' and guid in ({q})", (R,)):
        d = json.loads(p); spawn[d['guid']] = d.get('spawn_id', 0)
    by = collections.defaultdict(lambda: collections.Counter())
    for t, x, am in c.execute(f"select t,json_extract(payload,'$.target_guid'),json_extract(payload,'$.amount') from event where run_id=? and feature='damage' and type='done' and guid in ({q}) and t>=?", (R, t0)):
        if x and str(x).startswith(('Creature', 'Vehicle')): by[(t - t0) // 1000][x] += am or 0
    for name, ids in PACKS.items():
        gs = {g for g, i in spawn.items() if i in ids}; sec = [k for k in sorted(by) if any(by[k][g] > 0 for g in gs)]
        if not sec: print(f'| {s} | {name} | - | - | - | - | - | - |'); continue
        dmg = sum(by[k][g] for k in sec for g in gs); alone = sum(all(x in gs for x, v in by[k].items() if v > 0) for k in sec); share = sum(sum(by[k][g] for g in gs) / max(1, sum(by[k].values())) for k in sec)
        print(f"| {s} | {name} | {sec[0]} | {sec[-1]}{'' if len(gs) == len(ids) else f' ({len(gs)} of {len(ids)} killed)'} | {dmg / 1e6:.0f} | {alone} | {share:.0f} | {st.mean(sum(x not in gs for x, v in by[k].items() if v > 0) for k in sec):.1f} |")
        T = tot[s]; T[0] += alone; T[1] += share; T[2] += len(gs)
full = {s: t for s, t in tot.items() if t[2] == 6}; print('\nparties that killed all six:', ', '.join(f'{s} {a:.0f}-{b:.0f} s' for s, (a, b, n) in full.items()))
for f, l in ((1, '+20'), (1.1 ** 4, '+24 (health 1.46 times, the same damage)')):
    if full: print(f"{l}: at least {f * st.median(t[0] for t in full.values()):.0f} s, at most {f * st.median(t[1] for t in full.values()):.0f} s (medians of {len(full)}; parties {f * min(t[0] for t in full.values()):.0f} to {f * max(t[1] for t in full.values()):.0f} s)")
