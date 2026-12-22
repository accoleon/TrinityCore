"""Outlaw hits before mitigation over attack power, in ranked Den of Nalorakk runs by date: was the specialization tuned after the reference run?"""
import datetime, json, statistics as st, sys
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib'); sys.path.insert(0, '/home/accoleon/wowmidnight/tools')
import wcl
w = wcl.Wcl(sys.argv[1])     # the directory of the response cache
seen = []
for page in (1, 2, 3):
    r = w.query('{ worldData { encounter(id: 12825) { characterRankings(metric: dps, className: "Rogue", specName: "Outlaw", page: %d) } } }' % page)["worldData"]["encounter"]["characterRankings"].get("rankings") or []
    seen += r
print(len(seen), sorted(seen[0]) if seen else '')
rows = sorted(((x['report']['startTime'] or x['startTime'], x['report']['code'], x['report']['fightID'], x['name'], x.get('hardModeLevel') or x.get('bracketData')) for x in seen))
d = lambda t: datetime.datetime.fromtimestamp(t / 1000, datetime.UTC).strftime('%Y-%m-%d')
print(d(rows[0][0]), d(rows[-1][0]))
pick = []
for lo, hi in (('2026-11-10', '2026-11-20'), ('2026-11-20', '2026-12-01'), ('2026-12-01', '2026-12-09'), ('2026-12-09', '2026-12-16'), ('2026-12-16', '2026-12-31')):
    v = [r for r in rows if lo <= d(r[0]) < hi]; pick += v[::max(1, len(v) // 6)][:6]
G = {}
for t, code, fid, name, key in pick:
    a = lambda n, i: '%s: events(fightIDs: [%d], dataType: DamageDone, abilityID: %d, limit: 900) { data }' % (n, fid, i)
    q = '{ reportData { report(code: "%s") { %s %s %s ci: events(fightIDs: [%d], dataType: CombatantInfo) { data } masterData { actors(type: "Player") { id name subType } } } } }' % (code, a('mg', 86392), a('ss', 193315), a('aa', 1), fid)
    x = w.query(q)["reportData"]["report"]; me = {e['sourceID'] for e in x['mg']['data']}
    ci = next((e for e in x['ci']['data'] if e['sourceID'] in me), None)
    if not ci: continue
    vs = 1 + ci.get('versatilityDamageDone', 0) / 5400
    h = lambda k: [e['unmitigatedAmount'] / ci['agility'] / vs for e in x[k]['data'] if e['sourceID'] in me and e.get('hitType') == 1 and e.get('unmitigatedAmount')]
    aa = sorted(h('aa')); main = [z for z in aa if z > 2 * aa[len(aa) // 10]] if len(aa) > 20 else []
    r = [round(st.median(z), 2) if len(z) > 8 else None for z in (h('mg'), h('ss'), main)]
    wk = next(lo for lo in ('2026-12-16', '2026-12-09', '2026-12-01', '2026-11-20', '2026-11-10') if d(t) >= lo); G.setdefault(wk, []).append(r)
    print(d(t), code, 'key', key, 'agility', ci['agility'], 'weapon', ci['gear'][15].get('itemLevel'), 'Main Gauche, Sinister Strike, main hand swing before mitigation over agility x versatility', r)
for k, v in sorted(G.items()): print('from', k, 'runs', len(v), 'median', [round(st.median([r[i] for r in v if r[i]]), 2) if any(r[i] for r in v) else None for i in range(3)])
