"""Item 1137 (from item 1126 trace; prefixes Zbmt, Zrsh, Zhpa) read of a slice bots-events.sqlite: analyze.py <sqlite> <run_id> [hall_seconds=600].
Five identical all-bot Stockade parties (finder dungeon 12, map 34): a Brewmaster Monk tank (prefix Ybmt), a Restoration
Shaman healer (prefix Yrsh), three Arcane Mages; a sixth control party (tank Ybmtf, Holy Paladin Yhpala) queued after them. Per party, over the window first map 34 entry + hall_seconds:
(1) tank fights (Combat.rotation.engage -> fight_end), HP lost per fight (hp_from - hp_to, % of max), wipes, deaths, kills;
(2) healer effective healing, overheal, mana end/lowest (power_before of its casts);
(3) tank casts (Purifying Brew 119582, Leg Sweep 119381, Spinning Crane Kick 322729, Expel Harm 322101, Celestial Brew 322507);
(4) Stagger ticks on the tank (Combat.metrics.spellhit spell 124255 periodic, victim = tank) and enemy spell hits on the tank;
(5) threat blocks (Combat.metrics.threat): blocks, share whose holder is the tank, distinct enemies and entries;
(6) posture rows (Combat.spacing.posture what=geometry): attacker samples in reach, split in front / behind the tank;
(7) the run's own combatmetrics bot / split rows (written at the run's end, whole run, not the window): taken, taken_hits,
    attackers, and the per-attacker split for the tank."""
import sqlite3, json, sys, collections, statistics, re

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True); RUN = int(sys.argv[2])
HALL = int(sys.argv[3]) * 1000 if len(sys.argv) > 3 else 600000
TPRE, HPRE = 'Zbmt', ('Zrsh', 'Zhpa')   # Yhpala: the control party (Holy Paladin 65), queued after the five
rows = db.execute("select e.t, b.name, e.feature, e.type, e.payload, e.map from event e left join bot b using(guid) "
                  "where run_id=? order by e.t, e.id", (RUN,)).fetchall()
_pc = {}
def P(r):
    k = id(r)
    if k not in _pc: _pc[k] = json.loads(r[4])
    return _pc[k]
def fmt(v, d=0): return '-' if v is None else f'{v:.{d}f}'
TANK_SPELLS = {119582: 'Purifying Brew', 119381: 'Leg Sweep', 322729: 'Spinning Crane Kick', 322101: 'Expel Harm',
               322507: 'Celestial Brew', 115203: 'Fortifying Brew', 121253: 'Keg Smash', 205523: 'Blackout Kick',
               100780: 'Tiger Palm', 115181: 'Breath of Fire', 115546: 'Provoke'}
CAST = ('cast_verified', 'cast_unverified')

first_enter = {}; members = collections.defaultdict(set); group_of = {}; inst = {}
for r in rows:
    if r[2] == 'run' and r[3] == 'enter' and r[5] == 34 and P(r).get('group'):
        g = P(r)['group']; first_enter.setdefault(g, r[0])
        if P(r).get('instance_id'): inst.setdefault(g, P(r)['instance_id'])
        if P(r).get('what') == 'member' and r[1]:
            members[g].add(r[1]); group_of.setdefault(r[1], g)
groups = sorted(first_enter, key=lambda g: g)
tank_of = {g: next((m for m in sorted(members[g]) if m.startswith(TPRE)), None) for g in groups}
heal_of = {g: next((m for m in sorted(members[g]) if m.startswith(HPRE)), None) for g in groups}

print('== parties (group, instance, tank, healer, members, first map 34 entry t)')
for g in groups:
    print(f'  {g} instance {inst.get(g)} tank {tank_of[g]} healer {heal_of[g]} {sorted(members[g])} {first_enter[g]}')

# the run's own combatmetrics rows (whole run)
mbot = {}; msplit = collections.defaultdict(list); mrun = []
for r in rows:
    if r[2] == 'metrics' and r[3] == 'bot': mbot[P(r)['name']] = P(r)
    elif r[2] == 'metrics' and r[3] == 'split': msplit[(P(r)['bot'], P(r)['direction'])].append(P(r))
    elif r[2] == 'metrics' and r[3] == 'run': mrun.append((r[0], P(r)))

table = []
for g in groups:
    tank, h, mem = tank_of[g], heal_of[g], members[g]; t0 = first_enter[g]; t1 = t0 + HALL
    win = [r for r in rows if t0 <= r[0] <= t1]
    print(f'\n== {g} (instance {inst.get(g)}) tank {tank} healer {h} (window {HALL // 1000} s)')
    fights = []; cur = None
    for r in win:
        if r[1] != tank or r[5] != 34: continue
        if r[2] == 'rotation' and r[3] == 'engage' and cur is None: cur = {'t0': r[0]}
        elif cur is not None and r[2] == 'rotation' and r[3] == 'fight_end':
            p = P(r); cur.update(t1=r[0], result=p.get('result'), hp_from=p.get('hp_from'), hp_to=p.get('hp_to'), kills=p.get('kills'))
            fights.append(cur); cur = None
    if cur is not None: cur.update(t1=t1, result='open', hp_from=None, hp_to=None, kills=None); fights.append(cur)
    fight_s = sum(f['t1'] - f['t0'] for f in fights) / 1000
    def in_fight(t): return any(f['t0'] <= t <= f['t1'] for f in fights)
    wipes = [r for r in win if r[2] == 'wipe' and r[3] == 'wipe' and P(r).get('group') == g and P(r).get('result') == 'detected']
    deaths = [r for r in win if r[3] == 'died' and r[1] in mem and r[5] == 34]
    kills = [r for r in win if r[2] == 'pull' and r[3] == 'kill' and P(r).get('group') == g]
    kent = collections.Counter(P(r)['name'] for r in kills)
    tmax = max((P(r)['target_max_hp'] for r in rows if r[2] == 'heal' and r[3] == 'done' and P(r).get('target') == tank), default=None)
    drops = [f['hp_from'] - f['hp_to'] for f in fights if f.get('hp_from') is not None]
    lowest_end = min((f['hp_to'] for f in fights if f.get('hp_to') is not None), default=None)
    print(f'  (1) fights {len(fights)} ({sum(1 for f in fights if f["result"] == "won")} won), fight time {fight_s:.0f} s; kills {len(kills)} '
          f'{dict(kent)}; wipes {len(wipes)}; deaths {len(deaths)} ({", ".join(f"{d[1]}@{(d[0]-t0)/1000:.0f}s" for d in deaths)})')
    print('      fights (s from entry, result, hp_from>hp_to): ' + '; '.join(
        f'{(f["t0"]-t0)/1000:.0f}-{(f["t1"]-t0)/1000:.0f} {f["result"]} {f["hp_from"]}>{f["hp_to"]}' for f in fights))
    # (2) healer
    hcasts = [r for r in win if r[1] == h and r[3] in CAST and r[5] == 34]
    mx = max((P(r)['power_before'] for r in rows if r[1] == h and r[3] in CAST and P(r).get('power_before') is not None), default=0)
    mana = [P(r)['power_before'] for r in hcasts if P(r).get('power_before') is not None]
    done = [r for r in win if r[1] == h and r[2] == 'heal' and r[3] == 'done' and r[5] == 34]
    eff = sum(P(r)['effective'] for r in done); amt = sum(P(r)['amount'] for r in done)
    eff_tank = sum(P(r)['effective'] for r in done if P(r).get('target') == tank)
    hspell = collections.Counter(P(r).get('spell') for r in hcasts if r[3] == 'cast_verified')
    print(f'  (2) healer effective {eff} ({eff_tank} on the tank), overheal {100 * (amt - eff) / amt if amt else 0:.0f}%, '
          f'mana end {mana[-1] if mana else "-"}/{mx} lowest {min(mana) if mana else "-"}; verified casts {dict(hspell.most_common(8))}')
    # (3) tank casts
    tc = collections.Counter(P(r).get('spell') for r in win if r[1] == tank and r[3] == 'cast_verified' and r[5] == 34)
    print('  (3) tank verified casts: ' + ', '.join(f'{TANK_SPELLS.get(s, s)} {n}' for s, n in tc.most_common()))
    # (4) Stagger ticks and enemy spell hits on the tank
    sh = [r for r in win if r[2] == 'metrics' and r[3] == 'spellhit' and P(r).get('victim') == tank]
    stag = [P(r) for r in sh if P(r)['spell'] == 124255]
    enemy = [P(r) for r in sh if P(r).get('caster_entry')]
    print(f'  (4) Stagger ticks on the tank {len(stag)}, damage {sum(p["amount"] for p in stag)}; enemy spell hits on the tank '
          f'{len(enemy)}, damage {sum(p["amount"] for p in enemy)} {dict(collections.Counter((p["caster"], p["spell"]) for p in enemy).most_common(5))}')
    # (5) threat blocks
    th = [P(r) for r in win if r[2] == 'metrics' and r[3] == 'threat' and r[5] == 34 and
          any(f"'{m}'" in P(r).get('totals', '') for m in mem)]
    held = sum(1 for p in th if p['holder'] == tank)
    other = collections.Counter(p['holder'] for p in th if p['holder'] != tank)
    ents = collections.Counter(p['enemy'] for p in th)
    print(f'  (5) threat blocks {len(th)}, holder = tank {held} ({100 * held / len(th) if th else 0:.0f}%), other holders {dict(other)}; '
          f'enemy rows by name {dict(ents)}')
    # (6) posture geometry: attackers in reach in front / behind
    front = behind = out = 0; samples = 0
    for r in win:
        if r[1] == tank and r[2] == 'spacing' and r[3] == 'posture' and P(r).get('what') == 'geometry':
            a = P(r).get('attackers') or ''
            samples += 1
            front += len(re.findall(r'in reach, in front', a)); behind += len(re.findall(r'in reach, behind', a))
            out += len(re.findall(r'out of reach', a))
    print(f'  (6) posture geometry samples {samples}: attacker-samples in reach in front {front}, in reach behind {behind} '
          f'({100 * behind / (front + behind) if front + behind else 0:.0f}% behind), out of reach {out}')
    # (7) combatmetrics (whole run)
    mb = mbot.get(tank)
    if mb:
        print(f'  (7) combatmetrics bot {tank}: taken {mb["taken"]} in {mb["taken_hits"]} hits from {mb["attackers"]} attackers; '
              f'dealt {mb["dealt"]}; deaths {mb["deaths"]}')
        for p in msplit.get((tank, 'took from'), []):
            print(f'      took from {p.get("counterpart")} ({p.get("entry")}): {p.get("damage")} in {p.get("hits")} hits' if 'counterpart' in p
                  else f'      ... {p.get("more_counterparts")} more counterparts')
        hb = mbot.get(h)
        if hb: print(f'      healer {h}: taken {hb["taken"]} in {hb["taken_hits"]} hits, dealt {hb["dealt"]}')
    else:
        print('  (7) no combatmetrics bot row for the tank (the run did not end in this store)')
    table.append(dict(g=g, inst=inst.get(g), tank=tank, h=h, fights=len(fights), fs=fight_s, kills=len(kills), wipes=len(wipes),
                      deaths=len(deaths), drop=sum(drops), maxdrop=max(drops, default=0), low=lowest_end, eff=eff, efft=eff_tank,
                      pb=tc.get(119582, 0), ls=tc.get(119381, 0), stag=sum(p['amount'] for p in stag), nst=len(stag),
                      held=f'{held}/{len(th)}', beh=100 * behind / (front + behind) if front + behind else None,
                      taken=mb['taken'] if mb else None, hits=mb['taken_hits'] if mb else None,
                      mlow=min(mana) if mana else None, mend=mana[-1] if mana else None, mx=mx))

print('\n== per party (window); taken/hits = combatmetrics whole run')
print('  tank   healer inst fights fight_s kills wipes deaths sum_hp_drop% max_drop% lowest_end% heal_eff(tank) mana end/low/max  PB  LS  stagger(n)  held  behind%  taken/hits')
for p in table:
    print(f'  {p["tank"]:6} {p["h"]:6} {p["inst"]!s:4} {p["fights"]:6} {p["fs"]:7.0f} {p["kills"]:5} {p["wipes"]:5} {p["deaths"]:6} {p["drop"]:12} '
          f'{p["maxdrop"]:9} {fmt(p["low"]):>11} {p["eff"]:7}({p["efft"]}) {p["mend"]}/{p["mlow"]}/{p["mx"]} {p["pb"]:3} {p["ls"]:3} '
          f'{p["stag"]:7}({p["nst"]}) {p["held"]:>7} {fmt(p["beh"]):>7}  {p["taken"]}/{p["hits"]}')
for t, p in mrun:
    print(f'  combatmetrics run {p["group"]}: pulls {p["pulls"]} kills {p["kills"]} deaths {p["deaths"]} seconds {p["seconds"]} why: {p["why"][:120]}')
