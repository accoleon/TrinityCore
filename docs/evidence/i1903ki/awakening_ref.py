"""Which hits the shield of Awakening Spirit 1263631 takes, and Ox Stance's charge: logged hits.  usage: awakening_ref.py wcl-talents.json"""
import json, bisect, collections as C, statistics as st, sys
o = json.load(open(sys.argv[1])); q = lambda v: [round(x, 2) for x in st.quantiles(v, n=10)] if len(v) > 3 else v
R = C.defaultdict(lambda: [0, 0, []]); ox = C.defaultdict(list); th = C.defaultdict(lambda: [0, 0])
for r in o:
    e = r['ev']
    if 'hits' not in e: continue
    T = set(r['talents'])
    def bands(i):
        up, s = [], None
        for b in sorted((b for b in e['buffs'] if b['abilityGameID'] == i), key=lambda b: b['timestamp']):
            if b['type'] == 'applybuff': s = b['timestamp']
            elif b['type'] == 'removebuff' and s: up.append((s, b['timestamp'])); s = None
        return up
    if 1262628 in T:
        A = C.defaultdict(list); up = bands(1263631)
        for x in e['heal']:
            if x['abilityGameID'] == 1263631 and x['type'] == 'absorbed': A[x['extraAbilityGameID']].append((x['timestamp'], x['amount']))
        for x in e['hits']:
            t = x['timestamp']
            if not any(a < t < b - 60 for a, b in up) or x.get('hitType') in (7, 8, 0): continue
            k = 'Stagger tick' if x['abilityGameID'] == 124255 else 'swing' if x['abilityGameID'] == 1 else ('periodic ' if x.get('tick') else 'direct ') + 'spell'
            m = [a for t0, a in A[x['abilityGameID']] if abs(t0 - t) <= 5]; R[k][0] += 1; R[k][1] += bool(m)
            if m: R[k][2].append(m[0] / max(1, x['amount'] + m[0]))
    if 455068 in T:
        up = bands(455071); sp = [b['timestamp'] for b in e['buffs'] if b['abilityGameID'] == 455071 and b['type'] in ('removebuff', 'removebuffstack')]
        for x in e['hits']:
            t = x['timestamp']
            if x['abilityGameID'] == 124255 or not x.get('maxHitPoints') or not any(a < t < b + 40 for a, b in up): continue
            tot = x['amount'] + x.get('absorbed', 0); hp = x['hitPoints'] + x['amount']
            if tot <= 0 or hp <= 0: continue
            b = min(12, int(tot / hp * 10)); th[b][0] += 1; th[b][1] += any(abs(s - t) <= 40 for s in sp)
for k, v in R.items(): print('shield up:', k, 'hits', v[0], 'with an absorb', v[1], 'share of what was left', q(v[2]))
print('Ox Stance up, hit (after armor, before Stagger) over health before it, in tenths: hits, followed by a charge spent', {k / 10: tuple(v) for k, v in sorted(th.items())})
