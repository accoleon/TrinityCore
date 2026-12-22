"""first_gather.py DB RUN [RUN ...]: each party's first gather from its first damage to its first death: the creatures chosen and met, killed, the party's damage and healing
a second and what the tank and the others lose a second, beside the decision's `proj_damage` (the projected damage a second at the full pack)."""
import sqlite3, sys, json, collections
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); n = dict(c.execute("select guid,name from bot"))
for R in map(int, sys.argv[2:]):
    K = {}; dec = {}; D = collections.defaultdict(list)
    for t, g, ty, p in c.execute("select t,guid,type,payload from event where run_id=? and ((feature='run' and type='keystone') or (feature='pull' and type='capacity') or (feature='death' and type='died')) order by t", (R,)):
        if g not in n: continue
        s = n[g][-2:]; d = json.loads(p)
        if ty == 'keystone':
            if d.get('result') == 'running': K.setdefault(s, t)
        elif s in K and ty == 'died': D[s].append((t, n[g][:-2], d.get('killer_name')))
        elif s in K and ty == 'capacity' and d['result'] == 'decide' and s not in dec: dec[s] = (t, d)
    for s in sorted(dec):
        t0, d = dec[s]; q = [x for x in D[s] if t0 < x[0] < t0 + 200e3]; t1 = q[0][0] if q else t0 + 120e3
        dm = heal = tank = oth = kills = 0; first = None; met = set()
        for t, g, ty, f, p in c.execute("select t,guid,type,feature,payload from event where run_id=? and t between ? and ? and ((feature='damage' and type in ('done','taken')) or (feature='heal' and type='done'))", (R, t0 - 2000, t1)):
            if n.get(g, '??')[-2:] != s: continue
            x = json.loads(p)
            if f == 'heal': heal += x.get('effective', 0)
            elif ty == 'done': first = first or t; dm += x['amount']; kills += bool(x.get('killed')); met.add(x.get('target_guid'))
            else:
                met.add(x.get('source_guid'))
                if n[g].startswith('Viad'): tank += x.get('health_removed', 0)
                else: oth += x.get('health_removed', 0)
        L = max(1, (t1 - (first or t0)) / 1000)
        print(f"run {R} {s} chosen {d['chosen']}, met {len(met)}, killed {kills}; first death", f"{q[0][1]} after {L:.0f} s by {q[0][2]}" if q else 'none in 120 s', '| damage %.2fM/s (projected %.2fM/s), healing %.0fk/s, lost by the tank %.0fk/s, by the others %.0fk/s' % (dm / L / 1e6, d['proj_damage'] / 1e6, heal / L / 1e3, tank / L / 1e3, oth / L / 1e3))
