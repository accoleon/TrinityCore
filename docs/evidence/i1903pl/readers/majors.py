"""majors.py: every major cooldown of the damage dealers in the eight keys: the creatures the party fights over its 20 s, and the best 20 s that began within 60 s after it, each second of the wait costing its share of the cooldown."""
import base as B, sqlite3, json, collections as C, statistics as S, bisect
D = f'file:{B.W}/raw/no.sqlite?mode=ro'; c = sqlite3.connect(D, uri=True); KEYS = 'aa ab ac ad ba bb bc bd'.split()
CD = {107574: ('Avatar', 60), 121471: ('Shadow Blades', 90), 114050: ('Ascendance', 120)}
st = {}
for t, p in c.execute("select t,payload from event where run_id=3 and subsystem='Group' and feature='run' and type='keystone' order by id"):
    p = json.loads(p)
    if p.get('result') == 'running': st.setdefault(p['group'], t)
NM = dict(c.execute('select guid,name from bot')); TRASHBOSS = {241812, 246404, 244100, 244759, 244889}
def lives(k, t0):
    """creature -> (first, last) second the party fights it"""
    g = [x for x, n in NM.items() if n.endswith(k)]; out = {}
    for t, p in c.execute(f"select t,payload from event where run_id=3 and subsystem='Combat' and feature='damage' and guid in ({','.join(map(str, g))}) and type in ('done','taken')"):
        p = json.loads(p); u = p.get('target_guid') or p.get('source_guid') or ''
        if not u.startswith(('Creature', 'Vehicle')): continue
        e = p.get('target_entry') or p.get('source_entry'); s = (t - t0) / 1000; a = out.setdefault(u, [s, s, e]); a[0] = min(a[0], s); a[1] = max(a[1], s)
    return out
if __name__ == '__main__':
    tot = C.defaultdict(list)
    for k, g in zip(KEYS, sorted(st)):
        t0 = st[g]; L = lives(k, t0); end = int(max(l[1] for l in L.values())) + 2; n = [0] * (end + 90); boss = [False] * (end + 90)
        for a, b, e in L.values():
            if b - a > 400: continue
            for s in range(max(0, int(a)), int(b) + 1): n[s] += 1; boss[s] |= e in TRASHBOSS
        w = [x ** .6 for x in n]; W = lambda s: sum(w[s:s + 20]) / 20
        for t, p, gu in c.execute("select t,payload,guid from event where run_id=3 and subsystem='Combat' and feature='cooldown' and type='cast' order by id"):
            p = json.loads(p)
            if p['spell'] not in CD or not NM[gu].endswith(k): continue
            s = int((t - t0) / 1000); 
            if s + 80 > end or any(boss[s:s + 60]): continue
            name, cd = CD[p['spell']]; best = max(range(s, s + 61), key=lambda q: W(q) * (1 - (q - s) / cd)); ng = lambda q: S.mean(n[q:q + 20])
            tot[k[0], name].append((ng(s), ng(best), W(s), W(best) * (1 - (best - s) / cd), best - s, k, s))
    for key, v in sorted(tot.items()):
        better = [x for x in v if x[3] > 1.25 * x[2]]
        print(*key, f'| casts beside no boss {len(v)} | creatures over its 20 s {S.mean(x[0] for x in v):.1f} | with the best start in 60 s {S.mean(x[1] for x in v):.1f} | worth now {S.mean(x[2] for x in v):.2f}, best {S.mean(x[3] for x in v):.2f} | a later start is worth 1.25 times and more: {len(better)}')
        for x in better: print('    ', x[5], x[6], f's: {x[0]:.1f} creatures, {x[1]:.1f} from {x[4]} s later, worth {x[2]:.2f} against {x[3]:.2f}')
