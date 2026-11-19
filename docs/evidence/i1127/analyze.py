"""Item 1127 read of a slice bots-events.sqlite: analyze.py <sqlite> <run_id> <first_event_id>."""
import sqlite3, json, sys, collections, statistics
db = sqlite3.connect(sys.argv[1]); RUN = int(sys.argv[2]); T0 = int(sys.argv[3]) if len(sys.argv) > 3 else 0
rows = db.execute("select e.t, b.name, e.feature, e.type, e.payload, e.map from event e join bot b using(guid) where run_id=? and e.t>=? order by e.t, e.id", (RUN, T0)).fetchall()
P = lambda r: json.loads(r[4])
TANKS = {'Twary': 'Protection Warrior 73', 'Tpaly': 'Protection Paladin 66', 'Tdemy': 'Vengeance Demon Hunter 581',
         'Tdruy': 'Guardian Druid 104', 'Tdeay': 'Blood Death Knight 250', 'Tmony': 'Brewmaster Monk 268'}
PRIESTS = [f'Hpry{c}' for c in 'abcdef']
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
    v = [res[t][k] for t in TANKS]; print(f'  POOLED {k}: sum {sum(v)} median {statistics.median(v)} worst {max(v) if k != "kills" else min(v)}')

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
