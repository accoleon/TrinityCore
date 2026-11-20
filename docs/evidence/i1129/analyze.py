"""Item 1129 read of a slice bots-events.sqlite: analyze.py <sqlite> <run_id> [hall_seconds=600] [first_event_t=0].
Per party (the group the Qpal healer entered map 34 with): healer spec rows, mana over the hall window (first map 34 entry + hall_seconds),
wipes and their first death, casts by spell with net mana, damage casts while a member was last seen below 70%."""
import sqlite3, json, sys, collections, statistics
db = sqlite3.connect(sys.argv[1]); RUN = int(sys.argv[2]); HALL = int(sys.argv[3]) * 1000 if len(sys.argv) > 3 else 600000
T0 = int(sys.argv[4]) if len(sys.argv) > 4 else 0
rows = db.execute("select e.t, b.name, e.feature, e.type, e.payload, e.map from event e join bot b using(guid) where run_id=? and e.t>=? order by e.t, e.id", (RUN, T0)).fetchall()
P = lambda r: json.loads(r[4])
SPELL = {82326: 'Holy Light', 19750: 'Flash of Light', 20473: 'Holy Shock', 85673: 'Word of Glory', 156322: 'Eternal Flame', 85222: 'Light of Dawn',
         275773: 'Judgment', 415091: 'Shield of the Righteous', 53600: 'Shield of the Righteous', 26573: 'Consecration', 24275: 'Hammer of Wrath',
         53563: 'Beacon of Light', 633: 'Lay on Hands', 6940: 'Blessing of Sacrifice', 498: 'Divine Protection', 96231: 'Rebuke'}
DMG = {275773, 415091, 53600, 26573, 24275}   # Holy Shock counts as damage only when its target is not a party member
CAST = ('cast_verified', 'cast_unverified')
first_enter = {}; group_members = collections.defaultdict(set); group_of = {}
for r in rows:
    if r[2] == 'run' and r[3] == 'enter' and P(r).get('group'):
        g = P(r)['group']; group_members[g].add(r[1]); group_of.setdefault(r[1], g); first_enter.setdefault(g, r[0])
HEALERS = sorted({n for n in group_of if n.startswith('Qpal')})
res = []
print('== parties (healer -> group, members, entry t)')
for h in HEALERS:
    g = group_of[h]; print(' ', h, g, sorted(group_members[g]), first_enter[g])
print('\n== (1) spec_set rows of the healers (the spec at the finder queue)')
for r in rows:
    if r[1] in HEALERS and r[2] == 'spec' and r[3] == 'spec_set': print(' ', r[1], r[0], r[4][:150])
tot = {}
for h in HEALERS:
    g = group_of[h]; mem = group_members[g]; t0 = first_enter[g]; t1 = t0 + HALL
    inwin = lambda r: t0 <= r[0] <= t1
    casts = [r for r in rows if r[1] == h and r[3] in CAST and r[5] == 34 and inwin(r) and P(r).get('power_before') is not None]
    mx = max((P(r)['power_before'] for r in rows if r[1] == h and r[3] in CAST and P(r).get('power_before') is not None), default=0)
    mana = [(r[0], P(r)['power_before']) for r in casts]
    pc = lambda v: round(100 * v / mx) if mx else None
    print(f'\n== party of {h} {g} (window {HALL // 1000} s from entry; max mana seen {mx})')
    if mana:
        print(f'  mana at the last cast of the window {mana[-1][1]} ({pc(mana[-1][1])}%), lowest {min(m for _, m in mana)} ({pc(min(m for _, m in mana))}%)')
    wipes = [r for r in rows if r[2] == 'wipe' and r[3] == 'wipe' and P(r).get('group') == g and P(r).get('result') == 'detected' and inwin(r)]
    deaths = [r for r in rows if r[3] == 'died' and r[1] in mem and r[5] == 34 and inwin(r)]
    print(f'  Group.wipe detected in window: {len(wipes)}; deaths in window: {len(deaths)}')
    for w in wipes:
        before = [d for d in deaths if d[0] <= w[0]]
        d0 = before[0] if before else None
        if d0:
            pulls = [r for r in rows if r[2] == 'pull' and r[3] == 'pull' and P(r).get('group') == g and r[0] <= d0[0]]
            pt = pulls[-1][0] if pulls else None
            att = max((P(d).get('attackers', 0) for d in deaths if d[0] <= w[0] and d[0] - d0[0] <= 15000), default=None)
            hm = [m for t, m in mana if t <= d0[0]]
            print(f'    wipe t={w[0]}: first death {d0[1]} {(d0[0]-t0)/1000:.0f}s after entry ({(d0[0]-pt)/1000:.0f}s after the pull)' if pt else f'    wipe t={w[0]}: first death {d0[1]}',
                  f'killer {P(d0).get("killer_name")}, attackers at the deaths (max within 15 s) {att}, healer mana before {hm[-1] if hm else None} ({pc(hm[-1]) if hm and mx else None}%)')
    c = collections.Counter(P(r)['spell'] for r in casts)
    net = collections.defaultdict(list)
    for a, b in zip(casts, casts[1:]):
        if b[0] - a[0] <= 4000: net[P(a)['spell']].append(P(b)['power_before'] - P(a)['power_before'])
    print('  casts by spell (count, mean net mana to the next cast within 4 s, sum):')
    for k, v in c.most_common():
        n = net.get(k, [])
        print(f'    {SPELL.get(k, k)} {k}: {v}, net {statistics.mean(n):.0f}, sum {sum(n)}' if n else f'    {SPELL.get(k, k)} {k}: {v}')
    last = {}; dm = bad = 0
    for r in rows:
        if r[1] != h or r[5] != 34 or not inwin(r): continue
        if r[2] == 'heal' and r[3] == 'cast': last[P(r)['target']] = (r[0], P(r)['now_pct'])
        if r[3] in CAST:
            p = P(r); sp = p.get('spell')
            if sp in DMG or (sp == 20473 and p.get('target') not in mem):
                dm += 1
                if [x for x, (tt, pct) in last.items() if pct < 70 and r[0] - tt < 3000]: bad += 1
    print(f'  damage casts {dm}, with a member seen below 70% within 3 s: {bad}')
    tot[h] = dict(end=pc(mana[-1][1]) if mana else None, low=pc(min(m for _, m in mana)) if mana else None, wipes=len(wipes), dmg_low=bad, casts=c)
print('\n== pooled')
for k in ('end', 'low', 'wipes', 'dmg_low'):
    v = [t[k] for t in tot.values() if t[k] is not None]
    if v: print(f'  {k}: values {v} median {statistics.median(v)} worst {max(v) if k in ("wipes", "dmg_low") else min(v)}')
pc_ = collections.Counter()
for t in tot.values(): pc_.update(t['casts'])
print('  pooled casts:', ', '.join(f'{SPELL.get(k, k)} {v}' for k, v in pc_.most_common()))

print('\n== heal amounts: cast_verified hp_to - hp_from on a party member, uncapped (hp_to below 90% of the highest hp_to seen on that target), map 34')
tmax = collections.defaultdict(int)
for r in rows:
    if r[3] == 'cast_verified' and r[1] in HEALERS and P(r).get('spell') in (82326, 19750, 20473, 85673):
        tmax[P(r)['target']] = max(tmax[P(r)['target']], P(r)['hp_to'])
amt = collections.defaultdict(list)
for r in rows:
    if r[3] == 'cast_verified' and r[1] in HEALERS and r[5] == 34:
        p = P(r)
        if p.get('spell') in (82326, 19750, 20473, 85673) and p.get('target_entry') == 0 and p['hp_to'] < 0.9 * tmax[p['target']] and p['hp_from'] >= 0:
            amt[p['spell']].append(p['hp_to'] - p['hp_from'])
for k, v in amt.items():
    v.sort(); print(f'  {SPELL[k]} {k}: n {len(v)} median {statistics.median(v):.0f} p25 {v[len(v)//4]} p75 {v[3*len(v)//4]} max {v[-1]}')
