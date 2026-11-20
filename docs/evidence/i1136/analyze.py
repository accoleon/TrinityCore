"""Item 1136 read of a slice bots-events.sqlite: analyze.py <sqlite> <run_id> [hall_seconds=600] [healer_prefix=Qpevo] [tank_prefix=Qt].
Per party (the group the Preservation Evoker healer entered map 34 with), over the window first map 34 entry + hall_seconds:
(1) Group.wipe detected rows, deaths, and per fatal fight the attackers on the tank within 15 s of the pull;
(2) healer mana at the end of the window and lowest; (3) Reversion 366155 on the tank (uptime from its periodic ticks and from
the casts, ticks on the tank and on others, the Echo copy 367364); (4) per spell from Combat.heal.done: rows, effective healing,
overheal %, crit %, and the Echo consumptions (Combat.heal.echo) with the healing of their copies; (5) Dream Breath 355936 casts by
release rank, its heal 355941 direct and periodic, its targets (players / creatures) and ticks per target per cast; (6) Living
Flame 361469: heal casts, damage casts (361500 Combat.damage.done rows), heals on the healer itself while above 90 %; (7) Essence
Burst 369299: consumed by free Echo casts (estimated from the mana read at the next cast); (8) damage casts while a member was at or
below 90 %. Fights are the tank's Combat.rotation.engage -> fight_end spans in map 34."""
import sqlite3, json, sys, collections, statistics

db = sqlite3.connect(sys.argv[1]); RUN = int(sys.argv[2])
HALL = int(sys.argv[3]) * 1000 if len(sys.argv) > 3 else 600000
HPRE = sys.argv[4] if len(sys.argv) > 4 else 'Qpevo'
TPRE = sys.argv[5] if len(sys.argv) > 5 else 'Qt'
rows = db.execute("select e.t, b.name, e.feature, e.type, e.payload, e.map, e.id from event e join bot b using(guid) "
                  "where run_id=? order by e.t, e.id", (RUN,)).fetchall()
_pc = {}
def P(r):
    k = r[6]
    if k not in _pc: _pc[k] = json.loads(r[4])
    return _pc[k]
SPELL = {0: 'melee', 361469: 'Living Flame', 361509: 'Living Flame heal', 361500: 'Living Flame damage', 364343: 'Echo',
         366155: 'Reversion', 367364: 'Reversion (Echo copy)', 355936: 'Dream Breath', 355941: 'Dream Breath heal',
         376788: 'Dream Breath (Echo copy)', 360995: 'Verdant Embrace', 361195: 'Verdant Embrace heal', 355913: 'Emerald Blossom',
         355916: 'Emerald Blossom heal', 356995: 'Disintegrate', 362969: 'Azure Strike', 357208: 'Fire Breath', 357209: 'Fire Breath dot',
         363534: 'Rewind', 367226: 'Spiritbloom', 1266301: 'Healing item/aura 1266301'}
DMG = {361469, 356995, 362969, 357208}    # cast ids the rotation uses for damage (361469 counts when its target is an enemy)
CAST = ('cast_verified', 'cast_unverified')
REV_MS = 12000
ECHO_COST_MANA = 42                        # SpellPower 364343 OrderIndex 1: 1.9 % of base mana at level 22 (cast samples: 2250 -> 2208)
BASE = {'wipes': 1, 'deaths': 6, 'end': 78, 'low': 2, 'lf_casts': 155, 'lf_over': 46, 'rev_ticks': 18, 'rev_tank_ticks': 0,
        'db_eff': 312, 've_eff': 14194, 'echo_casts': 40}   # slice-i1126 run_id 2 party Zpevoa (trinitycore/docs/evidence/i1126/analysis.txt)
def natt(v):
    if isinstance(v, (int, float)): return int(v)
    v = str(v).strip()
    return int(v) if v.isdigit() else v.count(';') + (0 if v.endswith(';') or not v else 1)
def fmt(v, d=0): return '-' if v is None else f'{v:.{d}f}'
def union_len(iv, a, b):
    tot = 0; cur = None
    for s, e in sorted((max(s, a), min(e, b)) for s, e in iv if e > a and s < b):
        if cur and s <= cur[1]: cur[1] = max(cur[1], e)
        else:
            if cur: tot += cur[1] - cur[0]
            cur = [s, e]
    if cur: tot += cur[1] - cur[0]
    return tot

first_enter = {}; members = collections.defaultdict(set); group_of = {}
for r in rows:
    if r[2] == 'run' and r[3] == 'enter' and P(r).get('group') and r[5] == 34:
        g = P(r)['group']; first_enter.setdefault(g, r[0])
        if P(r).get('what') == 'member':
            members[g].add(r[1]); group_of.setdefault(r[1], g)
HEALERS = sorted(n for n in group_of if n.startswith(HPRE))
tank_of = {h: next((m for m in sorted(members[group_of[h]]) if m.startswith(TPRE)), None) for h in HEALERS}
spec_of = {}
for r in rows:
    if r[2] == 'spec' and r[3] == 'spec_set': spec_of[r[1]] = P(r).get('to')

print('== parties (healer, group, tank and its spec, members, first map 34 entry t)')
for h in HEALERS:
    g = group_of[h]
    print(f'  {h} (spec {spec_of.get(h)}) {g} tank {tank_of[h]} (spec {spec_of.get(tank_of[h])}) {sorted(members[g])} {first_enter[g]}')

def hp_track(win, mem):
    ev = []
    for r in win:
        if r[5] != 34: continue
        if r[2] == 'heal' and r[3] == 'done' and P(r).get('target') in mem and P(r).get('target_entry') == 0:
            ev.append((r[0], P(r)['target'], P(r)['target_hp_pct']))
        elif r[3] == 'died' and r[1] in mem:
            ev.append((r[0], r[1], 0.0))
    return ev

pooled = []
for h in HEALERS:
    g = group_of[h]; mem = members[g]; tank = tank_of[h]; t0 = first_enter[g]; t1 = t0 + HALL
    win = [r for r in rows if t0 <= r[0] <= t1]
    print(f'\n== party of {h} {g} tank {tank} (spec {spec_of.get(tank)}) (window {HALL // 1000} s from the first map 34 entry)')
    fights = []; cur = None
    for r in win:
        if r[1] != tank or r[5] != 34: continue
        if r[2] == 'rotation' and r[3] == 'engage' and cur is None: cur = {'t0': r[0]}
        elif cur is not None and r[2] == 'rotation' and r[3] == 'fight_end':
            p = P(r); cur.update(t1=r[0], result=p.get('result'), hp_from=p.get('hp_from'), hp_to=p.get('hp_to'))
            fights.append(cur); cur = None
    if cur is not None: cur.update(t1=min(t1, rows[-1][0]), result='open', hp_from=None, hp_to=None); fights.append(cur)
    fight_iv = [(f['t0'], f['t1']) for f in fights]
    fight_s = sum(b - a for a, b in fight_iv) / 1000
    def in_fight(t): return any(a <= t <= b for a, b in fight_iv)
    # (1)
    wipes = [r for r in win if r[2] == 'wipe' and r[3] == 'wipe' and P(r).get('group') == g and P(r).get('result') == 'detected']
    deaths = [r for r in win if r[3] == 'died' and r[1] in mem and r[5] == 34]
    print(f'  (1) Group.wipe detected: {len(wipes)}; deaths: {len(deaths)} ({", ".join(f"{d[1]}@{(d[0]-t0)/1000:.0f}s" for d in deaths)}); '
          f'tank fights: {len(fights)} ({sum(1 for f in fights if f["result"] == "won")} won), fight time {fight_s:.0f} s')
    print('      fights: ' + '; '.join(f'{(f["t0"]-t0)/1000:.0f}-{(f["t1"]-t0)/1000:.0f}s {f["result"]}' for f in fights))
    fatal_att = []
    for f in fights:
        fd = [d for d in deaths if f['t0'] <= d[0] <= f['t1'] + 2000]
        if not fd: continue
        att = [natt(P(r).get('attackers')) for r in win if r[1] == tank and f['t0'] <= r[0] <= f['t0'] + 15000
               and ((r[2] == 'spacing' and r[3] == 'posture') or r[3] == 'died') and P(r).get('attackers') is not None]
        datt = [natt(P(d).get('attackers', 0)) for d in fd]
        fatal_att.append(max(att) if att else None)
        print(f'      fatal fight {(f["t0"]-t0)/1000:.0f}-{(f["t1"]-t0)/1000:.0f}s ({f["result"]}): attackers on the tank within 15 s of the pull '
              f'{max(att) if att else "-"}; deaths ' + ', '.join(f'{d[1]} (attackers {P(d).get("attackers")}, by {P(d).get("killer_name")})' for d in fd)
              + (' -> pull size (item 1078)' if max(datt + att + [0]) >= 10 else ''))
    # (2) mana
    casts = [r for r in win if r[1] == h and r[3] in CAST and r[5] == 34]
    mx = max((P(r)['power_before'] for r in rows if r[1] == h and r[3] in CAST and P(r).get('power_before') is not None), default=0)
    mana = [(r[0], P(r)['power_before']) for r in casts if P(r).get('power_before') is not None]
    pc = lambda v: round(100 * v / mx) if mx else None
    end = pc(mana[-1][1]) if mana else None; low = pc(min(m for _, m in mana)) if mana else None
    print(f'  (2) healer mana: end of window {mana[-1][1] if mana else "-"}/{mx} ({end}%), lowest {min(m for _, m in mana) if mana else "-"} ({low}%)')
    # (3) Reversion on the tank
    done = [r for r in win if r[1] == h and r[2] == 'heal' and r[3] == 'done' and r[5] == 34]
    rev_ticks = [r for r in done if P(r)['spell'] == 366155 and P(r)['periodic']]
    rev_tank = [r for r in rev_ticks if P(r)['target'] == tank]
    copy_ticks = [r for r in done if P(r)['spell'] == 367364 and P(r)['periodic']]
    ticks_iv = [(r[0] - 2000, r[0]) for r in rev_tank]
    cs_iv = [(r[0], r[0] + REV_MS) for r in casts if P(r).get('spell') == 366155 and P(r).get('target') == tank and r[3] == 'cast_verified']
    tu = sum(union_len(ticks_iv, a, b) for a, b in fight_iv); cu = sum(union_len(cs_iv, a, b) for a, b in fight_iv)
    rev_up = 100 * tu / 1000 / fight_s if fight_s else None
    rev_targets = collections.Counter(P(r)['target'] for r in rev_ticks)
    print(f'  (3) Reversion: casts {sum(1 for r in casts if P(r).get("spell") == 366155)} (on the tank {len(cs_iv)}), ticks {len(rev_ticks)} '
          f'(on the tank {len(rev_tank)}), effective {sum(P(r)["effective"] for r in rev_ticks)}; uptime on the tank in fights '
          f'(ticks / casts) {fmt(rev_up)}% / {fmt(100 * cu / 1000 / fight_s if fight_s else None)}%; ticks by target {dict(rev_targets)}; '
          f'Echo copy 367364 ticks {len(copy_ticks)} effective {sum(P(r)["effective"] for r in copy_ticks)}')
    # (4) per spell + Echo
    per = collections.defaultdict(collections.Counter)
    for r in done:
        p = P(r); k = (p['spell'], 'tick' if p['periodic'] else 'direct')
        per[k]['n'] += 1; per[k]['amount'] += p['amount']; per[k]['eff'] += p['effective']; per[k]['over'] += p['overheal']; per[k]['crit'] += p['crit']
    ncast = collections.Counter(P(r).get('spell') for r in casts)
    print(f'  (4) casts by the healer: ' + ', '.join(f'{SPELL.get(s, s)} {n}' for s, n in ncast.most_common()))
    print('      Combat.heal.done by the healer (spell, kind, rows, effective, overheal %, crit %):')
    for k, c in sorted(per.items(), key=lambda kv: -kv[1]['eff']):
        print(f'      {SPELL.get(k[0], k[0])} {k[0]} {k[1]}: {c["n"]}, effective {c["eff"]}, overheal {100 * c["over"] / c["amount"] if c["amount"] else 0:.0f}%, crit {100 * c["crit"] / c["n"]:.0f}%')
    echo = [r for r in win if r[1] == h and r[2] == 'heal' and r[3] == 'echo']
    copy_eff = collections.Counter(); copy_n = collections.Counter()
    for e in echo:
        pe = P(e); sp = pe['copy']; tg = pe['target']
        if sp in (367364, 376788):
            continue
        same = [r for r in done if P(r)['spell'] == sp and P(r)['target'] == tg]
        at = [r for r in same if r[0] == e[0] and r[6] < e[6]]
        pick = at[-1] if len(at) >= 2 else next((r for r in same if r[6] > e[6] and r[0] <= e[0] + 1500), None)
        if pick: copy_eff[sp] += P(pick)['effective']; copy_n[sp] += 1
    for sp in (367364, 376788):
        copy_eff[sp] = sum(P(r)['effective'] for r in done if P(r)['spell'] == sp); copy_n[sp] = sum(1 for r in done if P(r)['spell'] == sp)
    ec = collections.Counter(P(e)['spell'] for e in echo)
    pcts = collections.Counter(P(e)['pct'] for e in echo)
    print(f'      Echo consumed {len(echo)} ({", ".join(f"by {SPELL.get(s, s)} {n}" for s, n in ec.most_common())}; pct {dict(pcts)}); '
          f'copy healing: ' + ', '.join(f'{SPELL.get(s, s)} {copy_n[s]} rows {copy_eff[s]} effective' for s in (361509, 361195, 367364, 376788)))
    eff_f = sum(P(r)['effective'] for r in done if in_fight(r[0]))
    amt_f = sum(P(r)['amount'] for r in done if in_fight(r[0])); over_f = sum(P(r)['overheal'] for r in done if in_fight(r[0]))
    tank_in = [r for r in win if r[2] == 'heal' and r[3] == 'done' and P(r).get('target') == tank and in_fight(r[0]) and r[5] == 34]
    tmax = max((P(r)['target_max_hp'] for r in tank_in), default=None)
    lost = sum((f['hp_from'] - f['hp_to']) / 100 * tmax for f in fights if f.get('hp_from') is not None and tmax)
    tank_eff = sum(P(r)['effective'] for r in tank_in)
    hps = eff_f / fight_s if fight_s else None
    print(f'      in fights: healer effective {eff_f} = {fmt(hps)} HP/s, overheal {100 * over_f / amt_f if amt_f else 0:.0f}%; tank (max hp {tmax}) '
          f'healing received {fmt(tank_eff / fight_s if fight_s else None)} HP/s vs damage taken {fmt((tank_eff + lost) / fight_s if fight_s else None)} HP/s')
    # (5) Dream Breath
    emp = [r for r in win if r[1] == h and r[2] == 'rotation' and r[3] == 'empower' and P(r).get('spell') == 355936 and P(r).get('what') == 'release']
    ranks = collections.Counter(P(r).get('rank') for r in emp)
    dbd = [r for r in done if P(r)['spell'] == 355941 and not P(r)['periodic']]
    dbt = [r for r in done if P(r)['spell'] == 355941 and P(r)['periodic']]
    players = sum(1 for r in dbd if P(r)['target_entry'] == 0); creatures = len(dbd) - players
    per_cast = []
    for r in emp:
        tg = [x for x in dbd if r[0] - 50 <= x[0] <= r[0] + 300]
        if not tg: continue
        names = {P(x)['target'] for x in tg}
        tk = [x for x in dbt if P(x)['target'] in names and r[0] < x[0] <= r[0] + 17000]
        per_cast.append((len(names), len(tk) / len(names), sum(1 for n in names if n in mem)))
    print(f'  (5) Dream Breath casts {len(emp)} (release rank {dict(ranks)}); 355941 direct {len(dbd)} rows ({players} on players, {creatures} on creatures) '
          f'effective {sum(P(r)["effective"] for r in dbd)}, periodic {len(dbt)} rows effective {sum(P(r)["effective"] for r in dbt)}; per cast: targets '
          f'{[c[0] for c in per_cast]}, party members hit {[c[2] for c in per_cast]}, ticks per target {[round(c[1], 1) for c in per_cast]}')
    # (6) Living Flame
    lf = [r for r in casts if P(r).get('spell') == 361469]
    lfh = [r for r in done if P(r)['spell'] == 361509 and not P(r)['periodic']]
    dd = [r for r in win if r[1] == h and r[2] == 'damage' and r[3] == 'done' and r[5] == 34]
    lfd = [r for r in dd if P(r)['spell'] == 361500]
    self_hi = [r for r in lfh if P(r)['target'] == h and (P(r)['target_hp'] - P(r)['effective']) * 100 / P(r)['target_max_hp'] > 90]
    lf_over = 100 * sum(P(r)['overheal'] for r in lfh) / max(1, sum(P(r)['amount'] for r in lfh))
    print(f'  (6) Living Flame casts {len(lf)}: heal rows {len(lfh)} (overheal {lf_over:.0f}%, on the healer itself above 90% {len(self_hi)}), '
          f'damage rows 361500 {len(lfd)} ({sum(P(r)["amount"] for r in lfd)} damage); healer damage by spell: '
          + ', '.join(f'{SPELL.get(k, k)} {v}' for k, v in collections.Counter({s: sum(P(r)['amount'] for r in dd if P(r)['spell'] == s) for s in {P(r)['spell'] for r in dd}}).most_common(5)))
    # (7) Essence Burst consumed: an Echo whose next cast reads no Echo-sized mana drop
    free = paid = 0
    for a, b in zip(casts, casts[1:]):
        if P(a).get('spell') != 364343 or P(a).get('power_before') is None or P(b).get('power_before') is None or b[0] - a[0] > 4000: continue
        if P(b)['power_before'] - P(a)['power_before'] > -ECHO_COST_MANA / 2: free += 1
        else: paid += 1
    dis = sum(1 for r in casts if P(r).get('spell') == 356995)
    print(f'  (7) Essence Burst 369299 (estimated): Echo casts read free {free}, paid {paid} (next cast within 4 s); Disintegrate casts {dis}')
    # (8) damage casts while hurt
    track = hp_track(win, mem); per_m = collections.defaultdict(list)
    for tt, n, pct in track: per_m[n].append((tt, pct))
    bad = 0; dmgc = 0
    for r in casts:
        sp = P(r).get('spell')
        if sp not in DMG or (sp == 361469 and P(r).get('target_entry', 1) == 0) or (sp == 361469 and r[3] != 'cast_verified'): continue
        if sp == 361469 and not P(r).get('target_entry'): continue
        dmgc += 1; td = r[0] - int(P(r).get('read_ms') or 0)
        if any(prior and td - prior[-1][0] <= 3000 and 0 < prior[-1][1] <= 90 for prior in ([(tt, pct) for tt, pct in lst if tt <= td + 100] for lst in per_m.values())):
            bad += 1
    print(f'  (8) damage casts (verified on an enemy) {dmgc}, with a member seen at or below 90% within 3 s before: {bad}')
    pooled.append(dict(h=h, tank=tank, spec=spec_of.get(tank), wipes=len(wipes), deaths=len(deaths), end=end, low=low, rev_up=rev_up,
                       rev_ticks=len(rev_ticks), rev_tank=len(rev_tank), hps=hps, fights=len(fights), won=sum(1 for f in fights if f['result'] == 'won'),
                       fatal=fatal_att, lf=len(lf), lf_over=lf_over, lfd=len(lfd), self_hi=len(self_hi), echo=len(echo),
                       echo_casts=ncast.get(364343, 0), db_eff=sum(P(r)['effective'] for r in dbd + dbt), db_creatures=creatures,
                       ve_eff=sum(P(r)['effective'] for r in done if P(r)['spell'] == 361195), free=free, bad=bad))

print('\n== per party (Done when: no Group.wipe detected row, healer mana at the end above 20%, lowest above 10%)')
print('  healer  tank(spec)    wipes deaths fights(won) fatal-fight attackers  mana end/low  pass  Rev up/ticks/tank  LF casts/overheal/dmg/self>90  Echo casts/consumed  DB eff  VE eff')
for p in pooled:
    ok = p['wipes'] == 0 and (p['end'] or 0) > 20 and (p['low'] or 0) > 10
    print(f'  {p["h"]:7} {p["tank"]}({p["spec"]}) {p["wipes"]:5} {p["deaths"]:6} {p["fights"]:4}({p["won"]})   {str(p["fatal"]):22} {fmt(p["end"])}%/{fmt(p["low"])}%   '
          f'{"PASS" if ok else "FAIL"}  {fmt(p["rev_up"])}%/{p["rev_ticks"]}/{p["rev_tank"]}   {p["lf"]}/{p["lf_over"]:.0f}%/{p["lfd"]}/{p["self_hi"]}   '
          f'{p["echo_casts"]}/{p["echo"]}   {p["db_eff"]}  {p["ve_eff"]}')
print('\n== pooled (median, worst) vs baseline slice-i1126 run 2 party Zpevoa')
for k, worst, base in (('wipes', max, 'wipes'), ('deaths', max, 'deaths'), ('end', min, 'end'), ('low', min, 'low'), ('rev_up', min, None),
                       ('rev_ticks', min, 'rev_ticks'), ('rev_tank', min, 'rev_tank_ticks'), ('lf', max, 'lf_casts'), ('lf_over', max, 'lf_over'),
                       ('self_hi', max, None), ('echo_casts', min, 'echo_casts'), ('db_eff', min, 'db_eff'), ('ve_eff', min, 've_eff'), ('hps', min, None), ('bad', max, None)):
    v = [p[k] for p in pooled if p[k] is not None]
    if v: print(f'  {k}: {[round(x) for x in v]} median {statistics.median(v):.0f} worst {worst(v):.0f}' + (f' (baseline {BASE[base]})' if base else ''))
