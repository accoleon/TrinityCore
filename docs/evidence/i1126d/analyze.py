"""Item 1126 read of a slice bots-events.sqlite: analyze.py <sqlite> [run_id] .
Seven all-bot Stockade parties (tank Zbmt*, one healer spec each, three Arcane mages ... five members). Per party, its FIRST run
(group guid + instance_id of the first Group.run.enter on map 34): Group.run.end, Group.pull.kill rows with the boss kills' t from run
enter, Combat.death.died, Group.wipe rows, Combat.metrics.bot (dealt, taken, deaths) -> damage per second over the run seconds and over the
party's in-combat seconds (the tank's Combat.rotation.engage -> fight_end spans on map 34), the healer's mana (end/low as in the i1126
analyze.py: power_before of its verified casts) and Combat.heal.done effective healing per second and overheal %.
Also the hall Done-when over the first 600 s from the first map 34 entry: no wipe detected, healer above 20 % mana."""
import sqlite3, json, sys, collections, statistics

db = sqlite3.connect(sys.argv[1]); RUN = int(sys.argv[2]) if len(sys.argv) > 2 else 2
HEALERS = {'Zhpala': 'Holy Paladin', 'Zhpria': 'Holy Priest', 'Zdpria': 'Discipline Priest', 'Zmwmka': 'Mistweaver Monk',
           'Zpevoa': 'Preservation Evoker', 'Zrdrua': 'Restoration Druid', 'Zrsha': 'Restoration Shaman'}
BOSSES = {'Hogger': None, 'Lord Overheat': None, 'Randolph Moloch': None}
rows = [(t, i, n, f, ty, json.loads(p), m) for t, i, n, f, ty, p, m in db.execute(
    "select e.t, e.id, b.name, e.feature, e.type, e.payload, e.map from event e left join bot b using(guid) where run_id=? order by e.id", (RUN,))]

KEPT = {}                       # group -> {bot: finder role (2 tank, 4 healer, 8 damage)} from the Group.finder.queue 'kept' rows
for t, i, n, f, ty, p, m in rows:
    if f == 'finder' and ty == 'queue' and p.get('result') == 'kept' and p.get('group'):
        KEPT.setdefault(p['group'], {})[n] = p['roles']
SPEC = {'Zhpala': 'Holy Paladin', 'Zhpria': 'Holy Priest', 'Zdpria': 'Discipline Priest', 'Zmwmka': 'Mistweaver Monk', 'Zpevoa': 'Preservation Evoker',
        'Zrdrua': 'Restoration Druid', 'Zrsha': 'Restoration Shaman'}
first = {}                      # group -> (t, instance)
members = collections.defaultdict(set)
for t, i, n, f, ty, p, m in rows:
    if f == 'run' and ty == 'enter' and p.get('map') == 34 and p.get('group'):
        first.setdefault(p['group'], (t, p['instance_id']))
        if p.get('what') == 'member' and first[p['group']][1] == p['instance_id']:
            members[p['group']].add(n)
def LAB(h, t): return f"{SPEC.get(h, 'Brewmaster Monk' if h and h.startswith('Zbmt') else h)} healer / {SPEC.get(t, 'Brewmaster Monk' if t and t.startswith('Zbmt') else t)} tank" 
def fmt(v, d=0): return '-' if v is None else f'{v:.{d}f}'
def med(v): return statistics.median(v) if v else None

res = []
T0 = min(v[0] for v in first.values())
for g, (t0, inst) in sorted(first.items(), key=lambda kv: kv[1][0]):
    if t0 - T0 > 120000: continue     # a re-queued party of a later run: ignored
    mem = members[g]
    kr = KEPT.get(g, {}); healer = next((m for m in mem if kr.get(m) == 4), None); tank = next((m for m in mem if kr.get(m) == 2), None)
    R = dict(g=g, inst=inst, healer=healer, tank=tank, mem=sorted(mem), t0=t0)
    end = next((r for r in rows if r[3] == 'run' and r[4] == 'end' and r[5].get('group') == g and r[5].get('instance_id') == inst), None)
    R['end'] = end[5] if end else None
    tend = end[0] if end else rows[-1][0]
    R['t_end'] = tend
    R['seconds'] = end[5].get('seconds') if end else (tend - t0) / 1000
    span = [r for r in rows if t0 <= r[0] <= tend]
    R['kills'] = [(r[0], r[5].get('name'), r[5].get('entry')) for r in span if r[3] == 'pull' and r[4] == 'kill' and r[5].get('group') == g and r[5].get('instance_id') == inst]
    R['bosskills'] = [((t - t0) / 1000, n) for t, n, e in R['kills'] if n in BOSSES]
    R['wipes'] = [(r[0], r[5].get('result')) for r in span if r[3] == 'wipe' and r[4] == 'wipe' and r[5].get('group') == g]
    R['recover'] = [(r[0], r[5].get('result'), r[5].get('why')) for r in span if r[3] == 'wipe' and r[4] == 'recover' and r[5].get('group') == g]
    R['deaths'] = [(r[0], r[2], r[5].get('killer_name'), r[5].get('attackers'), r[5].get('hp_before')) for r in span if r[3] == 'death' and r[4] == 'died' and r[2] in mem and r[5].get('map') == 34]
    # fights of the tank
    fights = []; cur = None
    for r in span:
        if r[2] != tank or r[6] != 34: continue
        if r[3] == 'rotation' and r[4] == 'engage' and cur is None: cur = r[0]
        elif cur is not None and r[3] == 'rotation' and r[4] == 'fight_end': fights.append((cur, r[0])); cur = None
    if cur is not None: fights.append((cur, tend))
    iv = []
    for a, b in sorted(fights):
        if iv and a <= iv[-1][1]: iv[-1] = (iv[-1][0], max(iv[-1][1], b))
        else: iv.append((a, b))
    R['combat_s'] = sum(b - a for a, b in iv) / 1000
    in_fight = lambda t: any(a <= t <= b for a, b in iv)
    # hall Done-when
    h600 = t0 + 600000
    R['hall_wipes'] = sum(1 for t, _ in R['wipes'] if t <= h600)
    # metrics: the run row of this group, then its bot rows (consecutive ids)
    mrun = next((k for k, r in enumerate(rows) if r[3] == 'metrics' and r[4] == 'run' and r[5].get('group') == g and r[0] >= tend - 60000), None)
    R['metrics'] = {}
    if mrun is not None:
        R['mrun'] = rows[mrun][5]
        for r in rows[mrun + 1:mrun + 1 + 400]:
            if r[3] == 'metrics' and r[4] == 'bot': R['metrics'][r[5]['name']] = r[5]
            elif r[3] == 'metrics' and r[4] == 'run': break
            elif r[3] == 'metrics' and r[4] in ('split',): continue
            elif r[3] == 'metrics' and r[4] == 'threat': break
    # healer mana
    casts = [r for r in span if r[2] == healer and r[4] in ('cast_verified', 'cast_unverified') and r[5].get('power_before') is not None]
    mx = max((r[5]['power_before'] for r in rows if r[2] == healer and r[4] in ('cast_verified', 'cast_unverified') and r[5].get('power_before') is not None), default=0)
    mana = [(r[0], r[5]['power_before']) for r in casts]
    R['mana_end'] = round(100 * mana[-1][1] / mx) if mana and mx else None
    R['mana_low'] = round(100 * min(m for _, m in mana) / mx) if mana and mx else None
    h6 = [m for t, m in mana if t <= h600]
    R['mana_low600'] = round(100 * min(h6) / mx) if h6 and mx else None
    done = [r for r in span if r[2] == healer and r[3] == 'heal' and r[4] == 'done']
    R['eff'] = sum(r[5]['effective'] for r in done); amt = sum(r[5]['amount'] for r in done); R['over'] = 100 * sum(r[5]['overheal'] for r in done) / amt if amt else None
    R['eff_c'] = sum(r[5]['effective'] for r in done if in_fight(r[0]))
    R['heal_n'] = len(done)
    res.append(R)

print('== per party (first run)')
for R in res:
    e = R['end']
    print(f"\n-- {R['healer']} ({LAB(R['healer'], R['tank'])}) {R['g']} instance {R['inst']} tank {R['tank']} members {R['mem']}")
    print(f"   run.end: " + (f"ended_by={e['ended_by']} seconds={e['seconds']} done/total={e['done']}/{e['total']} killed={e['killed']} deaths={e['deaths']} wipes={e['wipes']} pulls={e['pulls']}" if e else 'NO run.end row (still running at the read)'))
    print(f"   kills: {len(R['kills'])} Group.pull.kill rows; boss kills (s from run enter): {R['bosskills']}")
    print(f"   deaths: {[(round((t - R['t0']) / 1000), n, k, a, None if h is None else round(h)) for t, n, k, a, h in R['deaths']]}")
    print(f"   wipes: {[(round((t - R['t0']) / 1000), x) for t, x in R['wipes']]}; recover: {[(round((t - R['t0']) / 1000), x, w) for t, x, w in R['recover']]}")
    print(f"   in-combat seconds (tank engage->fight_end, map 34): {R['combat_s']:.0f}; run seconds {R['seconds']}")
    print(f"   healer mana end {R['mana_end']}%, lowest {R['mana_low']}% (lowest in the first 600 s {R['mana_low600']}%); hall wipes in 600 s: {R['hall_wipes']}")
    print(f"   healer Combat.heal.done: {R['heal_n']} rows, effective {R['eff']} ({R['eff'] / R['seconds']:.0f}/run s, {R['eff_c'] / R['combat_s'] if R['combat_s'] else 0:.0f}/combat s), overheal {fmt(R['over'])}%")
    if not R['metrics']: print('   Combat.metrics.bot: NO ROWS')
    else:
        print(f"   Combat.metrics.run: {R.get('mrun')}")
        for n, m in R['metrics'].items():
            print(f"     {n:8} {m['strategy'][:18]:18} dealt {m['dealt']:7} ({m['dealt'] / R['seconds']:6.1f}/run s, {m['dealt'] / R['combat_s'] if R['combat_s'] else 0:6.1f}/combat s) taken {m['taken']:7} ({m['taken'] / R['seconds']:6.1f}/run s) deaths {m['deaths']}")

# the table
def row(R):
    M = R['metrics']; e = R['end'] or {}; s = R['seconds']; c = R['combat_s']
    def role(pref): return [m for n, m in M.items() if n.startswith(pref)]
    t = [m for n, m in M.items() if n == R['tank']]; h = [m for n, m in M.items() if n == R['healer']]; g = role('Zmag')
    dealt = sum(m['dealt'] for m in M.values())
    out = dict(healer=LAB(R['healer'], R['tank']), ended=e.get('ended_by', 'running'), bosses=f"{e.get('done', '?')}/{e.get('total', '?')}", kills=len(R['kills']),
               run=s, combat=c, deaths=len(R['deaths']), wipes=len([1 for _, x in R['wipes'] if x == 'detected']),
               gdps=dealt / s if M else None, gdps_c=dealt / c if M and c else None,
               tdps=t[0]['dealt'] / s if t else None, hdps=h[0]['dealt'] / s if h else None, mdps=statistics.mean(m['dealt'] for m in g) / s if g else None,
               tt=t[0]['taken'] if t else None, ot=sum(m['taken'] for n, m in M.items() if n != R['tank']) if M else None,
               mend=R['mana_end'], mlow=R['mana_low'], hps=R['eff'] / s, hps_c=R['eff_c'] / c if c else None, over=R['over'])
    return out
T = [row(R) for R in res]
print('\n== table')
print('healer | ended_by | bosses | kills | run s | combat s | deaths | wipes | group DPS run/combat | tank/healer/mage DPS | taken tank/others | healer mana end/low | heal eff/s run/combat | overheal %')
for o in T:
    print(f"{o['healer']} | {o['ended']} | {o['bosses']} | {o['kills']} | {o['run']} | {o['combat']:.0f} | {o['deaths']} | {o['wipes']} | {fmt(o['gdps'], 1)}/{fmt(o['gdps_c'], 1)} | "
          f"{fmt(o['tdps'], 1)}/{fmt(o['hdps'], 1)}/{fmt(o['mdps'], 1)} | {fmt(o['tt'])}/{fmt(o['ot'])} | {o['mend']}%/{o['mlow']}% | {fmt(o['hps'], 1)}/{fmt(o['hps_c'], 1)} | {fmt(o['over'])}")
print('\n== pooled (median, worst)')
for k, w, lab in (('run', max, 'run seconds'), ('combat', max, 'combat seconds'), ('deaths', max, 'deaths'), ('wipes', max, 'wipes'), ('gdps', min, 'group DPS (run s)'),
                  ('gdps_c', min, 'group DPS (combat s)'), ('tdps', min, 'tank DPS'), ('hdps', min, 'healer DPS'), ('mdps', min, 'mage DPS'), ('tt', max, 'tank taken'),
                  ('ot', max, 'others taken'), ('mend', min, 'mana end'), ('mlow', min, 'mana low'), ('hps', min, 'healing/s'), ('over', max, 'overheal %')):
    v = [o[k] for o in T if o[k] is not None]
    if v: print(f"  {lab}: median {statistics.median(v):.1f} worst {w(v):.1f}")
print('  finished:', sum(1 for o in T if o['ended'] == 'finished'), 'of', len(T), '; hall (600 s) wipes:', [R['hall_wipes'] for R in res], '; mana low in first 600 s:', [R['mana_low600'] for R in res])
