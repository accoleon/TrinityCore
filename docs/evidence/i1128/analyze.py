"""Item 1128 acceptance read of a slice bots-events.sqlite: analyze.py <sqlite> <run_id> <min_guid_hex_int>."""
import sqlite3, json, sys, collections, statistics
db = sqlite3.connect(sys.argv[1]); RUN = int(sys.argv[2]); MING = int(sys.argv[3]); MINT = int(sys.argv[4]); HALL_X = 120.0; MAXMANA = 2250.0
rows = db.execute("select e.t, b.name, e.feature, e.type, e.payload, e.map, e.guid, e.x from event e join bot b using(guid) where run_id=? and e.guid>=? and e.t>=? order by e.t, e.id", (RUN, MING, MINT)).fetchall()
P = lambda r: json.loads(r[4])
TANKS = {'Tkmonk': ('Brewmaster 268', 'Hldpriesta'), 'Tkwarr': ('Protection Warrior 73', 'Hldpriestb'), 'Tkpala': ('Protection Paladin 66', 'Hldpriestc'),
         'Tkdk': ('Blood DK 250', 'Hldpriestd'), 'Tkdruid': ('Guardian Druid 104', 'Hldprieste'), 'Tkdh': ('Vengeance DH 581', 'Hldpriestf')}
HEAL = {17, 2061, 194509, 139, 2060, 2050}
ATON = {17, 2061, 194509}
DMG = {585, 589, 8092, 14914, 20271, 32379, 15407, 129250, 204197}
NAME = {17: 'PW:Shield', 2061: 'Flash Heal', 47540: 'Penance', 194509: 'PW:Radiance', 585: 'Smite', 589: 'SW:Pain', 8092: 'Mind Blast', 32379: 'SW:Death',
        1231411: 'ally-aura-spell?', 21562: 'PW:Fortitude', 33206: 'Pain Supp', 139: 'Renew', 15407: 'Mind Flay', 132157: 'Holy Nova'}
party_of = {}; 
for r in rows:
    if r[2] == 'run' and r[3] == 'enter' and P(r).get('group'): party_of.setdefault(r[1], set()).add(P(r)['group'])
members = collections.defaultdict(set)
for n, gs in party_of.items():
    for g in gs: members[g].add(n)
print('== parties'); 
for g in sorted(members): print(' ', g, sorted(members[g]))
pooled = collections.Counter(); agg = collections.defaultdict(list)
for tank, (spec, prn) in TANKS.items():
    gs = set(party_of.get(tank, [])); mem = set().union(*[members[g] for g in gs]) if gs else set()
    print(f'\n=== {tank} ({spec}) + {prn} groups {sorted(gs)}')
    c = collections.Counter()
    for r in rows:
        if r[2] == 'pull' and r[3] == 'kill' and P(r).get('group') in gs: c['kills'] += 1
        if r[2] == 'death' and r[3] == 'died' and r[1] in mem and r[5] == 34: c['deaths'] += 1
        if r[2] == 'wipe' and r[3] == 'wipe' and P(r).get('group') in gs and P(r).get('result') == 'detected': c['wipes_detected'] += 1
    print('  (a) kills/deaths/wipes:', dict(c)); pooled.update(c)
    for r in rows:
        if r[2] == 'wipe' and r[3] == 'wipe' and P(r).get('group') in gs and P(r).get('result') == 'detected':
            ds = [d for d in rows if d[2] == 'death' and d[3] == 'died' and d[1] in mem and r[0]-30000 <= d[0] <= r[0]]
            print(f'    wipe t={r[0]} n={P(r).get("wipe_n")}: ' + ', '.join(f'{d[1]}(att {P(d).get("attackers")}, by {P(d).get("killer_name")}, mana {round(P(d).get("mana_before",-1))})' for d in ds))
    pr = [r for r in rows if r[1] == prn and r[5] == 34]
    casts = [r for r in pr if r[2] == 'rotation' and r[3] in ('cast_verified', 'cast_unverified')]
    hp_pen = {r[0]: P(r) for r in pr if r[2] == 'heal' and r[3] == 'cast' and P(r).get('spell') == 47540}
    def ally(r):
        if P(r).get('spell') != 47540: return P(r).get('target') in mem
        return any(abs(r[0]-t) <= 60 for t in hp_pen)
    def ptarget(r):
        for t, p in hp_pen.items():
            if abs(r[0]-t) <= 60: return p['target']
        return P(r).get('target')
    cnt_h = collections.Counter(); cnt_d = collections.Counter()
    for r in casts:
        s = P(r)['spell']
        if s == 47540: (cnt_h if ally(r) else cnt_d)[s] += 1
        elif s in HEAL: cnt_h[s] += 1
        elif s in DMG: cnt_d[s] += 1
    nm = lambda cn: {NAME.get(k, k): v for k, v in cn.most_common()}
    print(f'  (b) heal casts {sum(cnt_h.values())}: {nm(cnt_h)}\n      damage casts {sum(cnt_d.values())}: {nm(cnt_d)}')
    # heal events for last pct per target
    last = {}; bad = 0; none = 0; tankcov = 0; othercov = 0; nodmg = 0
    src = []  # (t, target) Atonement sources
    for r in pr:
        if r[2] == 'heal' and r[3] == 'cast': last[P(r)['target']] = (r[0], P(r)['now_pct'])
        if r[2] == 'rotation' and r[3] in ('cast_verified', 'cast_unverified'):
            p = P(r); s = p['spell']
            if s in ATON or (s == 47540 and ally(r)):
                if True: src.append((r[0], ptarget(r)))
            if s in DMG or (s == 47540 and not ally(r)):
                nodmg += 1
                if any(pct < 70 and r[0]-tt < 3000 for tt, pct in last.values()): bad += 1
                rec = [x for x in src if r[0]-15000 <= x[0] <= r[0]]
                if not rec: none += 1
                elif any(x[1] == tank for x in rec): tankcov += 1
                else: othercov += 1
    print(f'  (c) damage casts within 3 s of a heal on a member <70%: {bad}/{nodmg}')
    print(f'  (d) damage casts with no Atonement source in prior 15 s: {none}; covered by a source on the tank: {tankcov}; on others only: {othercov}')
    pen = [r for r in casts if P(r)['spell'] == 47540 and ally(r)]
    ref = [r for r in pr if r[3] == 'cast_refused' and str(P(r).get('spell')) == '47540']
    rises = 0; checked = 0
    for t, p in hp_pen.items():
        nxt = [P(x) for x in pr if x[2] == 'heal' and x[3] == 'cast' and P(x).get('target') == p['target'] and t < x[0] <= t+8000]
        if nxt:
            checked += 1
            if nxt[0]['now_pct'] > p['now_pct']: rises += 1
    print(f'  (e) ally Penance: heal.cast decisions {len(hp_pen)}, rotation casts {len(pen)} ({dict(collections.Counter(r[3] for r in pen))}), target-hp-rose at next read within 8 s {rises}/{checked}; cast_refused(47540, any target) {len(ref)} {dict(collections.Counter(P(r).get("result") for r in ref))}; targets {dict(collections.Counter(p["target"] for p in hp_pen.values()))}')
    print(f'      17 on tank: ' + str(sum(1 for r in casts if P(r)['spell'] == 17 and P(r).get('target') == tank)) + ' (aura true: ' + str(sum(1 for r in casts if P(r)['spell'] == 17 and P(r).get('target') == tank and P(r).get('aura'))) + ')')
    # tank dmg/heal rate from the priest's own heal-cast reads on the tank
    tr = [P(r) for r in pr if r[2] == 'heal' and r[3] == 'cast' and P(r).get('target') == tank]
    if tr:
        dr = statistics.mean(x.get('damage_rate_pct_per_sec', 0) for x in tr); hr = statistics.mean(x.get('heal_rate_pct_per_sec', 0) for x in tr)
        print(f'  (f) priest reads on tank at {len(tr)} heal casts: mean damage rate {dr:.2f} %hp/s, mean heal rate {hr:.2f} %hp/s')
    healed = sum(P(r)['hp_to']-P(r)['hp_from'] for r in casts if P(r)['spell'] in HEAL | {47540} and ally(r) and P(r).get('target') == tank and r[3] == 'cast_verified' and 'hp_to' in P(r))
    print(f'      hp rise summed over verified heal casts on the tank: {healed}')
    mana = [(r[0], P(r)['power_before']) for r in casts if P(r).get('power_before') is not None]
    t0 = min((r[0] for r in rows if r[1] == tank and r[2] == 'run' and r[3] == 'enter'), default=None)
    hall = [r[0] for r in rows if r[1] == tank and r[5] == 34 and r[7] is not None and r[7] >= HALL_X]
    tend = hall[0] if hall else None
    wipes_in_hall = sum(1 for r in rows if r[2] == 'wipe' and r[3] == 'wipe' and P(r).get('group') in gs and P(r).get('result') == 'detected' and (tend is None or r[0] <= tend))
    if mana:
        inh = [m for t, m in mana if tend is None or t <= tend]
        endm = inh[-1] if inh else None
        print(f'  (g) mana (of {MAXMANA:.0f}): start {mana[0][1]} ({100*mana[0][1]/MAXMANA:.0f}%), lowest in hall {min(inh)} ({100*min(inh)/MAXMANA:.0f}%), at hall end {endm} ({100*endm/MAXMANA:.0f}%); hall end = tank first event at x >= {HALL_X} ' + (f'at +{(tend-t0)/1000:.0f}s' if tend else 'NOT REACHED in window (mana is at last cast)') + f'; last cast overall {mana[-1][1]} ({100*mana[-1][1]/MAXMANA:.0f}%)')
        ok = wipes_in_hall == 0 and tend is not None and endm/MAXMANA > 0.20 and mana[0][1] >= MAXMANA
        print(f'  (h) VERDICT: wipes in hall {wipes_in_hall}, start full {mana[0][1] >= MAXMANA}, hall reached {tend is not None}, end mana >20% {endm/MAXMANA > 0.20} -> ' + ('PASS' if ok else 'FAIL'))
    refc = collections.Counter(P(r).get('result') for r in pr if r[3] == 'cast_refused')
    print(f'      cast_refused by result (all spells): {dict(refc)}')
    died = [round(P(r)['mana_before']) for r in pr if r[3] == 'died']
    print(f'      priest deaths {len(died)}')
    agg['bad'].append(bad); agg['dmg'].append(nodmg); agg['none'].append(none)
print('\nPOOLED', dict(pooled), 'dmg casts', sum(agg['dmg']), '<70% within 3 s', sum(agg['bad']), 'no source', sum(agg['none']))
