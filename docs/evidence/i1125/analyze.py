"""Item 1125 acceptance read of a slice bots-events.sqlite: analyze.py <sqlite> <run_id>."""
import sqlite3, json, sys, collections, statistics
db = sqlite3.connect(sys.argv[1]); RUN = int(sys.argv[2])
rows = db.execute("select e.t, b.name, e.feature, e.type, e.payload, e.map from event e join bot b using(guid) where run_id=? order by e.t, e.id", (RUN,)).fetchall()
P = lambda r: json.loads(r[4])
NAMES = {1068: 0}
MONKS = ['Bmtanka', 'Bmtankb', 'Bmtankc', 'Bmtankd', 'Bmtanke']
HEALERS = {'Bmtanka': 'Hlrshaman', 'Bmtankb': 'Hlhpriest', 'Bmtankc': 'Hldpriest', 'Bmtankd': 'Hlhpala', 'Bmtanke': 'Hlrdruid'}
SPELLNAME = {121253: 'Keg Smash', 205523: 'Blackout Kick', 100780: 'Tiger Palm', 322729: 'Spinning Crane Kick', 322101: 'Expel Harm',
             119582: 'Purifying Brew', 115181: 'Breath of Fire', 325153: 'Exploding Keg', 123986: 'Chi Burst', 119381: 'Leg Sweep',
             115546: 'Provoke', 116705: 'Spear Hand Strike', 322109: 'Touch of Death'}
# membership from run enter
party_of = {}
for r in rows:
    if r[2] == 'run' and r[3] == 'enter':
        g = P(r).get('group')
        if g: party_of.setdefault(r[1], set()).add(g)
members = collections.defaultdict(set)
for n, gs in party_of.items():
    for g in gs: members[g].add(n)
tank_party = {m: sorted(party_of.get(m, [])) for m in MONKS}
print('== parties (group -> members)')
for g in sorted(members): print(' ', g, sorted(members[g]))

print('\n== (a) kills / deaths / wipes per party (all groups of the tank)')
pooled = collections.Counter()
for m in MONKS:
    gs = set(tank_party[m]); mem = set().union(*[members[g] for g in gs]) if gs else set()
    c = collections.Counter()
    for r in rows:
        if r[2] == 'pull' and r[3] == 'kill' and P(r).get('group') in gs: c['kills'] += 1
        if r[2] == 'death' and r[3] == 'died' and r[1] in mem and r[5] == 34: c['deaths'] += 1
        if r[2] == 'wipe' and r[3] == 'wipe' and P(r).get('group') in gs and P(r).get('result') == 'detected': c['wipes_detected'] += 1
    pooled.update(c)
    print(f'  {m} + {HEALERS[m]} {sorted(gs)}: {dict(c)}')
print('  POOLED', dict(pooled))

print('\n== first death of each wipe (who, attackers)')
for r in rows:
    if r[2] == 'wipe' and r[3] == 'wipe' and P(r).get('result') == 'detected':
        g = P(r)['group']; mem = members[g]
        ds = [d for d in rows if d[2] == 'death' and d[3] == 'died' and d[1] in mem and r[0] - 30000 <= d[0] <= r[0]]
        print(f'  {g} t={r[0]} wipe_n={P(r).get("wipe_n")}: ' + ', '.join(f'{d[1]}(att {P(d)["attackers"]}, by {P(d)["killer_name"]})' for d in ds))

print('\n== (b) monk casts per fight with 5+ attackers (cast_verified + cast_unverified)')
for m in MONKS:
    mr = [r for r in rows if r[1] == m and r[5] == 34]
    fights = []; cur = None
    for r in mr:
        if r[2] == 'rotation' and r[3] == 'engage': cur = {'t0': r[0], 'att': 0, 'casts': collections.Counter(), 'energy': []}
        elif cur is not None and r[2] == 'spacing' and r[3] == 'posture' and P(r).get('what') == 'melee':
            cur['att'] = max(cur['att'], int(P(r).get('attackers', 0)))
        elif cur is not None and r[2] == 'rotation' and r[3] in ('cast_verified', 'cast_unverified'):
            p = P(r); cur['casts'][p['spell']] += 1
            if p['spell'] == 121253: cur['energy'].append(p.get('power_before'))
        elif cur is not None and r[2] == 'rotation' and r[3] == 'fight_end':
            cur['t1'] = r[0]; cur['result'] = P(r).get('result'); fights.append(cur); cur = None
    if cur is not None: cur['t1'] = mr[-1][0] if mr else cur['t0']; cur['result'] = 'open'; fights.append(cur)
    big = [f for f in fights if f['att'] >= 5]
    print(f'  {m}: {len(fights)} fights in map 34, {len(big)} with 5+ attackers, Keg Smash > 0 in {sum(1 for f in big if f["casts"][121253] > 0)} of them')
    for f in big:
        s = ', '.join(f'{SPELLNAME.get(k, k)} {v}' for k, v in f['casts'].most_common())
        print(f'    t={f["t0"]} {(f["t1"]-f["t0"])/1000:.0f}s att={f["att"]} {f["result"]}: {s}; Keg Smash energy_before {f["energy"]}')

print('\n== (c) Purifying Brew verification')
for m in MONKS:
    v = [P(r) for r in rows if r[1] == m and r[3] in ('cast_verified', 'cast_unverified') and P(r).get('spell') == 119582]
    ok = [p for p in v if 'pool_from' in p and p.get('why', '') == '']
    print(f'  {m}: {len(v)} casts, verified {len(ok)}; samples ' + '; '.join(f'{p.get("pool_from")}->{p.get("pool_to")}' for p in v[:6]))

print('\n== (d) monk HP loss and healing received per second (heal cast rows on the monk, map 34, in combat)')
maxhp = {}
for r in rows:
    if r[2] == 'death' and r[3] == 'died': maxhp[r[1]] = P(r)['bot_max_hp']
for m in MONKS:
    hp = maxhp.get(m, 7854)
    d = [P(r) for r in rows if r[2] == 'heal' and r[3] == 'cast' and r[5] == 34 and P(r).get('target') == m and 'damage_rate_pct_per_sec' in P(r)]
    dmg = [p['damage_rate_pct_per_sec'] * hp / 100 for p in d if p['damage_rate_pct_per_sec'] > 0]
    hl = [p['heal_rate_pct_per_sec'] * hp / 100 for p in d if p['damage_rate_pct_per_sec'] > 0]
    if dmg: print(f'  {m} (max hp {hp}): {len(dmg)} heal casts under damage; HP loss/s median {statistics.median(dmg):.0f} p90 {sorted(dmg)[int(len(dmg)*.9)]:.0f}; healing received/s median {statistics.median(hl):.0f}')
    else: print(f'  {m}: no heal cast rows with a damage rate')

print('\n== (e) healers: heal casts, damage casts while a member was below 70%, mana at the end')
DMG = {470411, 51505, 188196, 188443, 585, 589, 8092, 14914, 47540, 20271, 35395, 5176, 8921, 93402, 375901}
for m in MONKS:
    h = HEALERS[m]; gs = set(tank_party[m]); mem = set().union(*[members[g] for g in gs]) if gs else set()
    heals = sum(1 for r in rows if r[1] == h and r[2] == 'heal' and r[3] == 'cast' and r[5] == 34)
    # member hp from the latest heal-cast now_pct per target and posture is not hp; use heal 'cast'/'nothing' and died rows: approximate with heal cast now_pct
    last_pct = {}
    bad = 0; dmgc = 0
    for r in rows:
        if r[5] != 34: continue
        if r[2] == 'heal' and r[3] == 'cast' and r[1] == h: last_pct[P(r)['target']] = (r[0], P(r)['now_pct'])
        if r[1] == h and r[3] in ('cast_verified', 'cast_unverified') and P(r).get('spell') in DMG:
            dmgc += 1
            low = [t for t, (tt, pct) in last_pct.items() if pct < 70 and r[0] - tt < 3000]
            if low: bad += 1
    mana = [P(r).get('power_before') for r in rows if r[1] == h and r[3] in ('cast_verified', 'cast_unverified') and r[5] == 34 and P(r).get('power_before') is not None]
    top = max(mana) if mana else 0
    spells = collections.Counter(P(r).get('spell') for r in rows if r[1] == h and r[3] in ('cast_verified', 'cast_unverified') and r[5] == 34)
    died = [round(P(r)['mana_before']) for r in rows if r[1] == h and r[3] == 'died' and r[5] == 34]
    print(f'  {h}: heal casts {heals}, damage casts {dmgc}, of them within 3 s of a heal on a member below 70%: {bad}; '
          f'mana at last cast {mana[-1] if mana else None}/{top} ({100*mana[-1]/top if top else 0:.0f}%), lowest {min(mana) if mana else None}; mana % at its deaths {died}')
    print(f'    casts by spell: {dict(spells.most_common(8))}')
