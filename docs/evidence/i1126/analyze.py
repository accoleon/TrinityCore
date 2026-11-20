"""Item 1126 read of a slice bots-events.sqlite: analyze.py <sqlite> <run_id> [hall_seconds=600].
Seven all-bot Stockade parties, each tanked by a Brewmaster Monk (prefix Zbmt), a different healer per party (names in HEALERS),
three Arcane Mages. Per party (the group the healer entered map 34 with), over the window first map 34 entry + hall_seconds:
(1) Group.wipe detected rows, deaths, and per fatal fight the attackers on the tank within 15 s of the pull; (2) healer mana at the
end of the window and lowest, and the healer's spec_set rows (spec held); (3) the Restoration Druid's Lifebloom / Rejuvenation uptime;
(4) per spell from Combat.heal.done: rows, effective healing, overheal %, healing per fight second, tank healing received vs damage
taken per fight second; (5) the healer's damage casts while a member was at or below 90 % (a damage spell = one that appears in the
healer's Combat.damage.done rows). Fights are the tank's Combat.rotation.engage -> fight_end spans in map 34."""
import sqlite3, json, sys, collections, statistics

db = sqlite3.connect(sys.argv[1]); RUN = int(sys.argv[2])
HALL = int(sys.argv[3]) * 1000 if len(sys.argv) > 3 else 600000
HEALER_NAMES = ['Zhpala', 'Zhpria', 'Zdpria', 'Zmwmka', 'Zpevoa', 'Zrdrua', 'Zrsha']
TPRE = 'Zbmt'
rows = db.execute("select e.t, b.name, e.feature, e.type, e.payload, e.map from event e join bot b using(guid) "
                  "where run_id=? order by e.t, e.id", (RUN,)).fetchall()
_pc = {}
def P(r):
    k = id(r)
    if k not in _pc: _pc[k] = json.loads(r[4])
    return _pc[k]
SPELL = {0: 'melee', 774: 'Rejuvenation', 33763: 'Lifebloom', 33778: 'Lifebloom bloom', 8936: 'Regrowth', 18562: 'Swiftmend', 48438: 'Wild Growth',
         5176: 'Wrath', 8921: 'Moonfire', 164812: 'Moonfire dot', 93402: 'Sunfire', 164815: 'Sunfire dot', 102342: 'Ironbark',
         22812: 'Barkskin', 740: 'Tranquility', 157982: 'Tranquility heal', 1126: 'Mark of the Wild', 106839: 'Skull Bash',
         1079: 'Rip', 22568: 'Ferocious Bite', 106830: 'Thrash', 106785: 'Swipe', 1822: 'Rake', 5221: 'Shred', 197626: 'Starsurge',
         197628: 'Starfire', 1266301: 'Healing item/aura 1266301'}
SPELL.setdefault(19750, 'Flash of Light')
SPELL.setdefault(25914, 'Holy Shock')
SPELL.setdefault(85673, 'Word of Glory')
SPELL.setdefault(53563, 'Beacon of Light')
SPELL.setdefault(403460, 'Lightforged Blessing')
SPELL.setdefault(82326, 'Holy Light')
SPELL.setdefault(407467, 'Lightforged Blessing')
SPELL.setdefault(275773, 'Judgment')
SPELL.setdefault(415091, 'Shield of the Righteous')
SPELL.setdefault(25912, 'Holy Shock')
SPELL.setdefault(81297, 'Consecration')
SPELL.setdefault(2061, 'Flash Heal')
SPELL.setdefault(33110, 'Prayer of Mending')
SPELL.setdefault(2050, 'Holy Word: Serenity')
SPELL.setdefault(585, 'Smite')
SPELL.setdefault(14914, 'Holy Fire')
SPELL.setdefault(88625, 'Holy Word: Chastise')
SPELL.setdefault(47750, 'Penance')
SPELL.setdefault(47666, 'Penance')
SPELL.setdefault(589, 'Shadow Word: Pain')
SPELL.setdefault(8092, 'Mind Blast')
SPELL.setdefault(116670, 'Vivify')
SPELL.setdefault(124682, 'Enveloping Mist')
SPELL.setdefault(107270, 'Spinning Crane Kick')
SPELL.setdefault(185099, 'Rising Sun Kick')
SPELL.setdefault(100780, 'Tiger Palm')
SPELL.setdefault(361509, 'Living Flame')
SPELL.setdefault(361195, 'Verdant Embrace')
SPELL.setdefault(364343, 'Echo')
SPELL.setdefault(355941, 'Dream Breath')
SPELL.setdefault(366155, 'Reversion')
SPELL.setdefault(61295, 'Riptide')
SPELL.setdefault(77472, 'Healing Wave')
SPELL.setdefault(188196, 'Lightning Bolt')
SPELL.setdefault(285452, 'Lava Burst')
SPELL.setdefault(188389, 'Flame Shock')
DMG_FALLBACK = {5176, 8921, 93402, 197626, 197628, 1079, 22568, 106830, 106785, 1822, 5221}
CAST = ('cast_verified', 'cast_unverified')
HOT = {774: (12000, 3000), 33763: (15000, 1000)}   # duration, tick period (ms)
WRATH_COST_PCT = 0.2                                 # SpellPower 5176 PowerCostPct (of base mana)
DMG = set()
def natt(v):
    """An attackers field: a number, or the posture row's text list ('name' entry (x, y) ...; one entry per attacker)."""
    if isinstance(v, (int, float)): return int(v)
    v = str(v).strip()
    return int(v) if v.isdigit() else v.count(';') + (0 if v.endswith(';') or not v else 1)
def fmt(v, d=0): return '-' if v is None else f'{v:.{d}f}'
def union_len(iv, a, b):
    """Length of the union of intervals iv clipped to [a, b]."""
    tot = 0; cur = None
    for s, e in sorted((max(s, a), min(e, b)) for s, e in iv if e > a and s < b):
        if cur and s <= cur[1]: cur[1] = max(cur[1], e)
        else:
            if cur: tot += cur[1] - cur[0]
            cur = [s, e]
    if cur: tot += cur[1] - cur[0]
    return tot

DMG = {json.loads(r[4])['spell'] for r in rows if r[2] == 'damage' and r[3] == 'done' and r[1] in HEALER_NAMES} - {0}
first_enter = {}; members = collections.defaultdict(set); group_of = {}
for r in rows:
    if r[2] == 'run' and r[3] == 'enter' and P(r).get('group') and r[5] == 34:
        g = P(r)['group']; first_enter.setdefault(g, r[0])
        if P(r).get('what') == 'member':
            members[g].add(r[1]); group_of.setdefault(r[1], g)
HEALERS = [n for n in HEALER_NAMES if n in group_of]
tank_of = {h: next((m for m in sorted(members[group_of[h]]) if m.startswith(TPRE)), None) for h in HEALERS}
spec_of = {}; spec_hist = collections.defaultdict(list)
for r in rows:
    if r[2] == 'spec' and r[3] == 'spec_set':
        spec_of[r[1]] = P(r).get('to'); spec_hist[r[1]].append((r[0], P(r).get('from'), P(r).get('to'), P(r).get('by')))

print('== parties (healer, group, tank and its spec, members, first map 34 entry t)')
for h in HEALERS:
    g = group_of[h]
    print(f'  {h} (spec {spec_of.get(h)}) {g} tank {tank_of[h]} (spec {spec_of.get(tank_of[h])}) {sorted(members[g])} {first_enter[g]}')

# last-known health percent per member (any Combat.heal.done target_hp_pct, Combat.heal.cast now_pct, a death = 0)
def hp_track(mem, t0, t1):
    ev = []
    for r in rows:
        if not (t0 - 5000 <= r[0] <= t1) or r[5] != 34: continue
        if r[2] == 'heal' and r[3] == 'done' and P(r).get('target') in mem and P(r).get('target_entry') == 0:
            ev.append((r[0], P(r)['target'], P(r)['target_hp_pct']))
        elif r[2] == 'heal' and r[3] == 'cast' and P(r).get('target') in mem:
            ev.append((r[0], P(r)['target'], P(r)['now_pct']))
        elif r[3] == 'died' and r[1] in mem:
            ev.append((r[0], r[1], 0.0))
    return ev

pooled = []
for h in HEALERS:
    g = group_of[h]; mem = members[g]; tank = tank_of[h]; t0 = first_enter[g]; t1 = t0 + HALL
    win = [r for r in rows if t0 <= r[0] <= t1]
    print(f'\n== party of {h} {g} tank {tank} (window {HALL // 1000} s from the first map 34 entry)')
    # fights of the tank
    fights = []; cur = None
    for r in win:
        if r[1] != tank or r[5] != 34: continue
        if r[2] == 'rotation' and r[3] == 'engage' and cur is None: cur = {'t0': r[0], 'att': 0}
        elif cur is not None and r[2] == 'rotation' and r[3] == 'fight_end':
            p = P(r); cur.update(t1=r[0], result=p.get('result'), hp_from=p.get('hp_from'), hp_to=p.get('hp_to'), kills=p.get('kills'))
            fights.append(cur); cur = None
    if cur is not None: cur.update(t1=min(t1, rows[-1][0]), result='open', hp_from=None, hp_to=None, kills=None); fights.append(cur)
    fight_iv = [(f['t0'], f['t1']) for f in fights]
    fight_s = sum(b - a for a, b in fight_iv) / 1000
    def in_fight(t): return any(a <= t <= b for a, b in fight_iv)
    # (1) wipes, deaths, fatal fights
    wipes = [r for r in win if r[2] == 'wipe' and r[3] == 'wipe' and P(r).get('group') == g and P(r).get('result') == 'detected']
    deaths = [r for r in win if r[3] == 'died' and r[1] in mem and r[5] == 34]
    print(f'  (1) Group.wipe detected: {len(wipes)}; deaths: {len(deaths)} ({", ".join(f"{d[1]}@{(d[0]-t0)/1000:.0f}s" for d in deaths)}); '
          f'tank fights: {len(fights)} ({sum(1 for f in fights if f["result"] == "won")} won), fight time {fight_s:.0f} s')
    print('      fights: ' + '; '.join(f'{(f["t0"]-t0)/1000:.0f}-{(f["t1"]-t0)/1000:.0f}s {f["result"]}' for f in fights))
    for f in fights:
        fd = [d for d in deaths if f['t0'] <= d[0] <= f['t1'] + 2000]
        if not fd: continue
        att = [natt(P(r).get('attackers')) for r in win if r[1] == tank and f['t0'] <= r[0] <= f['t0'] + 15000
               and ((r[2] == 'spacing' and r[3] == 'posture') or r[3] == 'died') and P(r).get('attackers') is not None]
        datt = [natt(P(d).get('attackers', 0)) for d in fd]
        print(f'      fatal fight {(f["t0"]-t0)/1000:.0f}-{(f["t1"]-t0)/1000:.0f}s ({f["result"]}): attackers on the tank within 15 s of the pull '
              f'{max(att) if att else "-"}; deaths ' + ', '.join(f'{d[1]} (attackers {P(d).get("attackers")}, by {P(d).get("killer_name")}, '
              f'healer mana {fmt(P(d).get("mana_before"))}%)' if d[1] == h else f'{d[1]} (attackers {P(d).get("attackers")}, by {P(d).get("killer_name")})' for d in fd)
              + (f' -> pull size (item 1078)' if max(datt + att + [0]) >= 8 else ''))
    # (2) mana
    casts = [r for r in win if r[1] == h and r[3] in CAST and r[5] == 34]
    mx = max((P(r)['power_before'] for r in rows if r[1] == h and r[3] in CAST and P(r).get('power_before') is not None), default=0)
    mana = [(r[0], P(r)['power_before']) for r in casts if P(r).get('power_before') is not None]
    pc = lambda v: round(100 * v / mx) if mx else None
    end = pc(mana[-1][1]) if mana else None; low = pc(min(m for _, m in mana)) if mana else None
    print(f'      healer spec_set rows (t, from, to, by): {spec_hist.get(h)}')
    print(f'  (2) healer mana: end of window {mana[-1][1] if mana else "-"}/{mx} ({end}%), lowest {min(m for _, m in mana) if mana else "-"} ({low}%)')
    # (3) HoT uptime on the tank in fights
    done = [r for r in win if r[1] == h and r[2] == 'heal' and r[3] == 'done' and r[5] == 34]
    up = {}
    for sp, (dur, per) in HOT.items():
        ticks = [(r[0] - per, r[0]) for r in done if P(r)['spell'] == sp and P(r)['periodic'] and P(r)['target'] == tank]
        cs = [(r[0], r[0] + dur) for r in casts if P(r).get('spell') == sp and P(r).get('target') == tank and r[3] == 'cast_verified']
        tu = sum(union_len(ticks, a, b) for a, b in fight_iv)
        cu = sum(union_len(cs, a, b) for a, b in fight_iv)
        up[sp] = (100 * tu / 1000 / fight_s if fight_s else None, 100 * cu / 1000 / fight_s if fight_s else None)
    spread = []
    for a, b in fight_iv:
        spread.append(len({P(r)['target'] for r in done if P(r)['spell'] == 774 and P(r)['periodic'] and a <= r[0] <= b + 3000}))
    rejt = {P(r)['target'] for r in done if P(r)['spell'] == 774}
    sw = sum(1 for r in casts if P(r).get('spell') == 18562 and r[3] == 'cast_verified' and in_fight(r[0]))
    wg = sum(1 for r in casts if P(r).get('spell') == 48438 and r[3] == 'cast_verified' and in_fight(r[0]))
    fm = fight_s / 60 if fight_s else None
    print(f'  (3) uptime on the tank in fights (ticks / casts): Lifebloom {fmt(up[33763][0])}% / {fmt(up[33763][1])}%, '
          f'Rejuvenation {fmt(up[774][0])}% / {fmt(up[774][1])}%; Rejuvenation spread: members with a tick per fight '
          f'median {statistics.median(spread) if spread else "-"} max {max(spread) if spread else "-"}, distinct in window {len(rejt)} {sorted(rejt)}; '
          f'Swiftmend {sw} ({fmt(sw / fm if fm else None, 1)}/fight min), Wild Growth {wg} ({fmt(wg / fm if fm else None, 1)}/fight min)')
    # (4) per spell
    per = collections.defaultdict(lambda: collections.Counter())
    for r in done:
        p = P(r); k = (p['spell'], 'tick' if p['periodic'] else 'direct')
        per[k]['n'] += 1; per[k]['amount'] += p['amount']; per[k]['eff'] += p['effective']; per[k]['over'] += p['overheal']; per[k]['abs'] += p['absorbed']
        per[k]['crit'] += p['crit']
    print('  (4) Combat.heal.done by the healer (spell, kind, rows, effective, overheal %, crit %):')
    for k, c in sorted(per.items(), key=lambda kv: -kv[1]['eff']):
        print(f'      {SPELL.get(k[0], k[0])} {k[0]} {k[1]}: {c["n"]}, effective {c["eff"]}, overheal {100 * c["over"] / c["amount"] if c["amount"] else 0:.0f}%, crit {100 * c["crit"] / c["n"]:.0f}%')
    eff_f = sum(P(r)['effective'] for r in done if in_fight(r[0]))
    over_f = sum(P(r)['overheal'] for r in done if in_fight(r[0])); amt_f = sum(P(r)['amount'] for r in done if in_fight(r[0]))
    tank_in = [r for r in win if r[2] == 'heal' and r[3] == 'done' and P(r).get('target') == tank and in_fight(r[0]) and r[5] == 34]
    tank_eff_all = sum(P(r)['effective'] for r in tank_in); tank_eff_h = sum(P(r)['effective'] for r in tank_in if r[1] == h)
    tmax = max((P(r)['target_max_hp'] for r in win if r[2] == 'heal' and r[3] == 'done' and P(r).get('target') == tank), default=None)
    lost = sum((f['hp_from'] - f['hp_to']) / 100 * tmax for f in fights if f.get('hp_from') is not None and tmax)
    dtaken = tank_eff_all + lost
    hps = eff_f / fight_s if fight_s else None
    print(f'      in fights: healer effective {eff_f} = {fmt(hps)} HP/s, overheal {100 * over_f / amt_f if amt_f else 0:.0f}%; '
          f'tank (max hp {tmax}) healing received {fmt(tank_eff_all / fight_s if fight_s else None)} HP/s (from the healer '
          f'{fmt(tank_eff_h / fight_s if fight_s else None)}) vs damage taken {fmt(dtaken / fight_s if fight_s else None)} HP/s '
          f'(effective healing received + health lost from fight start to end)')
    # (5) damage casts while a member was at or below 90 %
    # the rotation picked the cast at its start: the verification row's t minus read_ms (cast time + the verifier's delay)
    track = hp_track(mem, t0, t1); per_m = collections.defaultdict(list)
    for tt, n, pct in track: per_m[n].append((tt, pct))
    bad = 0; bad_ex = []; dmgc = 0; wr_free = 0; wr = 0
    for r in casts:
        sp = P(r).get('spell')
        if sp not in DMG: continue
        dmgc += 1; td = r[0] - int(P(r).get('read_ms') or 0); hurt = []
        for n, lst in per_m.items():
            prior = [(tt, pct) for tt, pct in lst if tt <= td + 100]   # a heal landing in the same update as the decision
            if prior and td - prior[-1][0] <= 3000 and 0 < prior[-1][1] <= 90: hurt.append((n, prior[-1]))
        if hurt:
            bad += 1
            if len(bad_ex) < 3: bad_ex.append(f'{(td-t0)/1000:.1f}s {SPELL.get(sp, sp)}: ' + ', '.join(f'{n} {pct:.0f}% {(td-tt)/1000:.1f}s before' for n, (tt, pct) in hurt))
        if sp == 5176:
            wr += 1
            if not hurt: wr_free += 1
    net = []
    for a, b in zip(casts, casts[1:]):
        if P(a).get('spell') == 5176 and b[0] - a[0] <= 4000 and P(a).get('power_before') is not None and P(b).get('power_before') is not None:
            net.append(P(b)['power_before'] - P(a)['power_before'])
    dd = [r for r in win if r[1] == h and r[2] == 'damage' and r[3] == 'done' and r[5] == 34]
    dsum = collections.Counter();
    for r in dd: dsum[P(r)['spell']] += P(r)['amount']
    print(f'  (5) damage casts {dmgc}, with a member seen at or below 90% within 3 s before the cast started: {bad}; Wrath casts {wr}, in free time {wr_free}; '
          f'mana from a Wrath cast to the next cast within 4 s: n {len(net)} mean {fmt(statistics.mean(net) if net else None)}; '
          f'Combat.damage.done by the healer: {len(dd)} rows, ' + ', '.join(f'{SPELL.get(k, k)} {v}' for k, v in dsum.most_common(5)))
    for x in bad_ex: print(f'      e.g. {x}')
    pooled.append(dict(h=h, tank=tank, spec=spec_of.get(tank), wipes=len(wipes), deaths=len(deaths), end=end, low=low,
                       lb=up[33763][0], rj=up[774][0], hps=hps, tin=tank_eff_all / fight_s if fight_s else None,
                       tdt=dtaken / fight_s if fight_s else None, bad=bad, fights=len(fights),
                       won=sum(1 for f in fights if f['result'] == 'won'), rows=len(done), fight_s=fight_s))

print('\n== per party')
print('  healer  tank(spec)        wipes deaths fights(won) mana end/low  LB up  RJ up  heal HP/s  tank in/taken HP/s  dmg<=90  heal.done rows/min')
for p in pooled:
    print(f'  {p["h"]:7} {p["tank"]}({p["spec"]}){"":{max(0, 9 - len(str(p["spec"])) - len(p["tank"]) + 6)}} {p["wipes"]:5} {p["deaths"]:6} '
          f'{p["fights"]:3}({p["won"]})    {fmt(p["end"])}%/{fmt(p["low"])}%   {fmt(p["lb"])}%  {fmt(p["rj"])}%  {fmt(p["hps"]):>8}  '
          f'{fmt(p["tin"])}/{fmt(p["tdt"])}  {p["bad"]:7}  {p["rows"] / (HALL / 60000):.0f}')
print('\n== pooled (median, worst)')
for k, worst in (('wipes', max), ('deaths', max), ('end', min), ('low', min), ('lb', min), ('rj', min), ('hps', min), ('tin', min), ('tdt', max), ('bad', max)):
    v = [p[k] for p in pooled if p[k] is not None]
    if v: print(f'  {k}: {[round(x) for x in v]} median {statistics.median(v):.0f} worst {worst(v):.0f}')
