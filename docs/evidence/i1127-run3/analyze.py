"""Item 1127 read of a slice bots-events.sqlite: analyze.py <sqlite> <run_id> <first_event_id>."""
import sqlite3, json, sys, collections, statistics
db = sqlite3.connect(sys.argv[1]); RUN = int(sys.argv[2]); T0 = int(sys.argv[3]) if len(sys.argv) > 3 else 0
rows = db.execute("select e.t, b.name, e.feature, e.type, e.payload, e.map from event e join bot b using(guid) where run_id=? and e.t>=? order by e.t, e.id", (RUN, T0)).fetchall()
P = lambda r: json.loads(r[4])
TANKS = {'Twarw': 'Protection Warrior 73', 'Tpalw': 'Protection Paladin 66 (A)', 'Tpalv': 'Protection Paladin 66 (B)', 'Tdemw': 'Vengeance Demon Hunter 581',
         'Tdruw': 'Guardian Druid 104', 'Tdeaw': 'Blood Death Knight 250', 'Tmonw': 'Brewmaster Monk 268 (A)', 'Tmonv': 'Brewmaster Monk 268 (B)'}
PRIESTS = [f'Hprw{c}' for c in 'abcdef'] + ['Hprva', 'Hprvb']
SPELL = {2050: 'Holy Word: Serenity', 34861: 'Holy Word: Sanctify', 88625: 'Chastise', 33076: 'Prayer of Mending', 2061: 'Flash Heal',
         596: 'Prayer of Healing', 204883: 'Circle of Healing', 47788: 'Guardian Spirit', 64843: 'Divine Hymn', 14914: 'Holy Fire',
         132157: 'Holy Nova', 585: 'Smite', 589: 'Shadow Word: Pain', 139: 'Renew', 2060: 'Heal', 19236: 'Desperate Prayer', 15487: 'Silence',
         47540: 'Penance', 17: 'PW: Shield', 8092: 'Mind Blast', 33206: 'Pain Suppression'}
DMG = {14914, 88625, 589, 132157, 585, 8092, 47540}
party_of = collections.defaultdict(set); members = collections.defaultdict(set)
for r in rows:
    if r[2] == 'run' and r[3] == 'enter':
        g = P(r).get('group')
        if g: party_of[r[1]].add(g); members[g].add(r[1])
tank_of_group = {}
for t in TANKS:
    for g in party_of.get(t, []): tank_of_group[g] = t
priest_of = {}
for g, m in members.items():
    t = tank_of_group.get(g)
    for p in PRIESTS:
        if p in m and t: priest_of.setdefault(t, set()).add(p)
print('== parties (group -> tank spec, members)')
for g in sorted(members): print(' ', g, TANKS.get(tank_of_group.get(g), '?'), sorted(members[g]))

print('\n== (1) every spec_set row of the priests (this run window)')
for r in rows:
    if r[1] in PRIESTS and r[2] == 'spec' and r[3] == 'spec_set': print(' ', r[1], r[0], r[4][:140])
print('  lfg_role moves of a priest:', sum(1 for r in rows if r[1] in PRIESTS and r[3] == 'spec_set' and P(r).get('why') == 'lfg_role'))

print('\n== (3) priest casts by spell in map 34 (cast_verified + cast_unverified), refusals by reason')
for t, tn in TANKS.items():
    for pr in sorted(priest_of.get(t, [])):
        c = collections.Counter(P(r)['spell'] for r in rows if r[1] == pr and r[3] in ('cast_verified', 'cast_unverified') and r[5] == 34)
        print(f'  [{tn}] {pr}: ' + ', '.join(f'{SPELL.get(k, k)} {v}' for k, v in c.most_common()))
        ref = collections.Counter((P(r).get('spell'), P(r).get('reason') or P(r).get('why')) for r in rows if r[1] == pr and r[3] == 'cast_refused')
        print('     refused: ' + ', '.join(f'{SPELL.get(k[0], k[0])}/{k[1]} x{v}' for k, v in ref.most_common(8)))

print('\n== (6) kills / deaths / wipes per party (all groups of the tank)')
res = {}
for t, tn in TANKS.items():
    gs = {g for g, x in tank_of_group.items() if x == t}; mem = set().union(*[members[g] for g in gs]) if gs else set()
    c = collections.Counter()
    for r in rows:
        if r[2] == 'pull' and r[3] == 'kill' and P(r).get('group') in gs: c['kills'] += 1
        if r[2] == 'death' and r[3] == 'died' and r[1] in mem and r[5] == 34: c['deaths'] += 1
        if r[2] == 'wipe' and r[3] == 'wipe' and P(r).get('group') in gs and P(r).get('result') == 'detected': c['wipes_detected'] += 1
    res[t] = c; print(f'  [{tn}] groups {sorted(gs)}: {dict(c)}')
for k in ('kills', 'deaths', 'wipes_detected'):
    v = [res[t][k] for t in TANKS]; print(f'  POOLED {k}: sum {sum(v)} median {statistics.median(v)} worst {max(v) if k != 'kills' else min(v)}')

print('\n== (4)/(5) per priest: damage casts while a member was last seen below 80% (heal-cast now_pct within 3 s), mana')
tot = []
for t, tn in TANKS.items():
    for pr in sorted(priest_of.get(t, [])):
        last = {}; bad = 0; dm = 0
        for r in rows:
            if r[5] != 34 or r[1] != pr: continue
            if r[2] == 'heal' and r[3] == 'cast': last[P(r)['target']] = (r[0], P(r)['now_pct'])
            if r[3] in ('cast_verified', 'cast_unverified') and P(r).get('spell') in DMG:
                dm += 1
                if [x for x, (tt, pct) in last.items() if pct < 80 and r[0] - tt < 3000]: bad += 1
        mana = [(r[0], P(r)['power_before']) for r in rows if r[1] == pr and r[3] in ('cast_verified', 'cast_unverified') and r[5] == 34 and P(r).get('power_before') is not None]
        mx = max((m for _, m in mana), default=0)
        died = [round(P(r)['mana_before']) for r in rows if r[1] == pr and r[3] == 'died' and r[5] == 34]
        pc = lambda v: round(100 * v / mx) if mx else None
        print(f'  [{tn}] {pr}: damage casts {dm}, with a member seen <80% within 3 s: {bad}; mana last {mana[-1][1] if mana else None}/{mx} ({pc(mana[-1][1]) if mana else None}%), lowest {min((m for _, m in mana), default=None)} ({pc(min((m for _, m in mana), default=0))}%); mana_before at its deaths {died}')
        tot.append((tn, dm, bad))
print('  POOLED damage casts', sum(x[1] for x in tot), 'under a <80% member', sum(x[2] for x in tot))

print('\n== (7) Holy Word: Serenity 2050 casts, gaps between casts (s) and Flash Heal 2061 casts between them')
for t, tn in TANKS.items():
    for pr in sorted(priest_of.get(t, [])):
        ev = [(r[0], P(r)['spell']) for r in rows if r[1] == pr and r[3] in ('cast_verified', 'cast_unverified') and P(r).get('spell') in (2050, 2061, 2060)]
        s = [e for e in ev if e[1] == 2050]
        gaps = []
        for a, b in zip(s, s[1:]):
            fh = sum(1 for e in ev if e[1] in (2061,) and a[0] < e[0] < b[0]); gaps.append((round((b[0] - a[0]) / 1000, 1), fh))
        print(f'  [{tn}] {pr}: {len(s)} Serenity casts; (gap_s, flash_heals between): {gaps}')

print('\n== (8) tank HP loss/s vs healing received/s (heal cast rows on the tank under damage, map 34)')
maxhp = {r[1]: P(r)['bot_max_hp'] for r in rows if r[2] == 'death' and r[3] == 'died'}
for t, tn in TANKS.items():
    hp = maxhp.get(t, 0)
    d = [P(r) for r in rows if r[2] == 'heal' and r[3] == 'cast' and r[5] == 34 and P(r).get('target') == t and P(r).get('damage_rate_pct_per_sec', 0) > 0]
    if d:
        dmg = [p['damage_rate_pct_per_sec'] for p in d]; hl = [p['heal_rate_pct_per_sec'] for p in d]
        print(f'  [{tn}] {len(d)} heal casts under damage; HP loss %/s median {statistics.median(dmg):.1f} p90 {sorted(dmg)[int(len(dmg)*.9)]:.1f}; healing received %/s median {statistics.median(hl):.1f}')
    else: print(f'  [{tn}] no heal cast rows with a damage rate')

print('\n== (9) damage casts vs heal casts per priest; damage casts while the tank lost health in the previous 3 s')
print('  method: tank "lost health" = a heal-cast row on the tank (any priest/healer of the party) with damage_rate_pct_per_sec > 0 or now_pct < 100 within the previous 3 s, from the priest\'s own heal rows (the only HP reads the events carry for the tank). Blind spots: a heal row exists only when the priest evaluated the tank (casts it chose), so tank damage while it cast something else, or after its last heal, is not seen; the tank at 100% with damage under it is missed.')
for t, tn in TANKS.items():
    for pr in sorted(priest_of.get(t, [])):
        heals = sum(1 for r in rows if r[1] == pr and r[3] in ('cast_verified', 'cast_unverified') and r[5] == 34 and P(r).get('spell') in (2061, 33076, 2050, 34861, 596, 47788))
        last = None; dm = 0; hurt = 0
        for r in rows:
            if r[5] != 34 or r[1] != pr: continue
            if r[2] == 'heal' and r[3] == 'cast' and P(r).get('target') == t:
                p = P(r); last = (r[0], p.get('now_pct', 100) < 100 or p.get('damage_rate_pct_per_sec', 0) > 0)
            if r[3] in ('cast_verified', 'cast_unverified') and P(r).get('spell') in DMG:
                dm += 1
                if last and last[1] and r[0] - last[0] <= 3000: hurt += 1
        print(f'  [{tn}] {pr}: heal-spell casts {heals}, damage casts {dm}, of them within 3 s of a tank-hurt heal row: {hurt}')

print('\n== (10) cast_distance of Holy Nova 132157 and Holy Fire 14914; priest lowest HP and deaths')
for t, tn in TANKS.items():
    for pr in sorted(priest_of.get(t, [])):
        out = []
        for sp in (132157, 14914):
            d = [P(r)['cast_distance'] for r in rows if r[1] == pr and r[3] == 'cast_verified' and P(r).get('spell') == sp and 'cast_distance' in P(r)]
            out.append(f'{SPELL[sp]} n={len(d)} median {statistics.median(d):.1f} min {min(d):.1f}' if d else f'{SPELL[sp]} n=0')
        hp = [P(r)['now_pct'] for r in rows if r[2] == 'heal' and r[3] == 'cast' and P(r).get('target') == pr]
        dd = [(r[0], P(r).get('cause')) for r in rows if r[1] == pr and r[3] == 'died' and r[5] == 34]
        print(f'  [{tn}] {pr}: ' + '; '.join(out) + f'; own HP lowest seen at a heal row {min(hp) if hp else None}%; deaths {dd}')

print('\n== first death of each wipe and the 20 s before the first death (priest casts, tank HP rows)')
for t, tn in TANKS.items():
    gs = {g for g, x in tank_of_group.items() if x == t}; mem = set().union(*[members[g] for g in gs]) if gs else set()
    deaths = [r for r in rows if r[3] == 'died' and r[1] in mem and r[5] == 34]
    if not deaths: continue
    d0 = deaths[0]; w = d0[0]
    print(f'  [{tn}] first death {d0[1]} t={w} killer {P(d0).get("killer_name")}; all deaths: ' + ', '.join(f'{d[1]}@{(d[0]-w)/1000:.0f}s({P(d)["cause"]},{P(d).get("killer_name")})' for d in deaths))
    for pr in priest_of.get(t, []):
        for r in rows:
            if r[1] == pr and w - 20000 <= r[0] <= w and r[3] in ('cast_verified', 'cast_unverified', 'cast_refused'):
                p = P(r); print(f'     {(r[0]-w)/1000:6.1f}s {pr} {r[3]} {SPELL.get(p.get("spell"), p.get("spell"))} {p.get("target","")} {p.get("reason") or p.get("why") or ""}')
            if r[1] == pr and w - 20000 <= r[0] <= w and r[2] == 'heal' and r[3] == 'cast' and P(r).get('target') == t:
                p = P(r); print(f'     {(r[0]-w)/1000:6.1f}s heal row on tank now {p["now_pct"]:.0f}% proj {p["projected_pct"]:.0f}% dmg/s {p.get("damage_rate_pct_per_sec",0):.1f}')
print('\n note: a priest "died" row with cause unknown about 15-20 s after the tank is Spirit of Redemption 20711 expiring.')

print('\n== (2) Holy Nova 132157 casts and whether hazard_escaping held (inside a Combat.avoid.hazard interval: a non-clear row until the next clear row)')
tot_in = tot_out = 0
for t, tn in TANKS.items():
    for pr in sorted(priest_of.get(t, [])):
        iv = []; start = None
        for r in rows:
            if r[1] == pr and r[2] == 'avoid' and r[3] == 'hazard':
                w = P(r).get('what')
                if w == 'clear':
                    if start is not None: iv.append((start, r[0])); start = None
                elif start is None: start = r[0]
        if start is not None: iv.append((start, 10**15))
        casts = [r[0] for r in rows if r[1] == pr and r[3] in ('cast_verified', 'cast_unverified') and P(r).get('spell') == 132157]
        n_in = sum(1 for c in casts if any(a - 500 <= c <= b + 500 for a, b in iv))
        tot_in += n_in; tot_out += len(casts) - n_in
        print(f'  [{tn}] {pr}: Holy Nova {len(casts)} casts, inside a hazard escape {n_in}, outside {len(casts)-n_in}; hazard intervals {len(iv)}')
print(f'  POOLED Holy Nova inside {tot_in} outside {tot_out}')

print('\n== (3) healer_spot tank_yd distribution, healer_spot_none rows, priest distance to target (ranged rows)')
allyd = []
for t, tn in TANKS.items():
    for pr in sorted(priest_of.get(t, [])):
        yd = [P(r)['tank_yd'] for r in rows if r[1] == pr and r[2] == 'spacing' and r[3] == 'posture' and P(r).get('what') == 'healer_spot' and 'tank_yd' in P(r)]
        none = sum(1 for r in rows if r[1] == pr and r[2] == 'spacing' and r[3] == 'posture' and P(r).get('what') == 'healer_spot_none')
        rd = [P(r)['distance'] for r in rows if r[1] == pr and r[2] == 'spacing' and r[3] == 'posture' and P(r).get('what') == 'ranged' and 'distance' in P(r)]
        allyd += yd
        print(f'  [{tn}] {pr}: healer_spot n={len(yd)} tank_yd median {statistics.median(yd) if yd else None} min {min(yd) if yd else None} max {max(yd) if yd else None} (in 13-17: {sum(1 for y in yd if 13<=y<=17)}); none rows {none}; ranged n={len(rd)} median {statistics.median(rd) if rd else None}')
print(f'  POOLED healer_spot n={len(allyd)} median {statistics.median(allyd) if allyd else None}, within 13-17 yd {sum(1 for y in allyd if 13<=y<=17)}')

print('\n== (7) engine refusals with gate hazard_escape for the priests')
for pr in PRIESTS:
    n = [P(r) for r in rows if r[1] == pr and r[2] == 'rotation' and r[3] == 'cast' and P(r).get('what') == 'not_cast' and 'hazard' in str(P(r).get('gate', ''))]
    c = collections.Counter((p.get('gate'), p.get('spell')) for p in n)
    print(f'  {pr}: {sum(c.values())} {dict(c)}')

print('\n== (6b) every tank death: attackers at death and attacker timeline of the fight in 5 s buckets (tank melee posture rows, max attackers per bucket, 40 s before death)')
for t, tn in TANKS.items():
    for d in [r for r in rows if r[1] == t and r[3] == 'died' and r[5] == 34]:
        w = d[0]; bk = collections.defaultdict(int)
        for r in rows:
            if r[1] == t and r[2] == 'spacing' and r[3] == 'posture' and P(r).get('what') == 'melee' and w - 40000 <= r[0] <= w:
                bk[int((r[0] - (w - 40000)) // 5000)] = max(bk[int((r[0] - (w - 40000)) // 5000)], int(P(r).get('attackers', 0)))
        line = ' '.join(f'{(i*5-40):+d}s:{bk.get(i,"-")}' for i in range(8))
        hp = [(round((r[0]-w)/1000), round(P(r)['now_pct']), round(P(r).get('damage_rate_pct_per_sec', 0), 1)) for r in rows if r[2] == 'heal' and r[3] == 'cast' and P(r).get('target') == t and w - 20000 <= r[0] <= w]
        print(f'  [{tn}] death t={w} attackers_at_death {P(d).get("attackers")} killer {P(d).get("killer_name")}; max-attackers per 5 s: {line}')
        print(f'      priest heal-decision rows on tank (s_before_death, tank_hp%, dmg%/s): {hp}')
