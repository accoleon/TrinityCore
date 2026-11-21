"""Item 1142 read of a slice bots-events.sqlite: python3 -I analyze.py <sqlite> <run_id> [window_s=600] [--pool-left N --pool-at EPOCH_MS] [--acceptance]

Per tank (the member whose name starts with Zitk of each party that entered map 34), over the window first map 34 entry + window_s:
the Combat.damage.taken table (damage before mitigation, armor mitigated, absorbed with the top absorbing auras by spell id, blocked, resisted,
staggered, health removed, avoided swings and spells by outcome) per fight (the tank's rotation engage .. fight_end) and for the whole window,
then the three acceptance checks:
  1 coverage    sum of the tank's Combat.damage.taken.health_removed over the run (map 34 entry .. the run's Combat.metrics.run row) vs the
                Combat.metrics.bot `taken` of that run (within 2%)
  2 arithmetic  per hit row (an avoided outcome is excluded): (a) damage_in = (after_armor - absorbed - blocked - resisted) x damage_mult, the
                hit after armor / crit / block that Unit::CalcAbsorbResist works on, less what it took, scaled by the attacker's damage
                multiplier for the victim (Unit::DealDamageMods, applied after the absorb); (a0) the same with damage_mult = 1; (b) health_removed + overkill = damage_in / health_mult (DealDamage
                removes damage / the victim's health multiplier for the attacker); (c) the literal sum health_removed + absorbed + blocked +
                resisted = before_mitigation - armor_mitigated, and (d) the same against after_armor. Breaks are counted by kind/spell/outcome.
  3 stagger     Brewmaster: sum of the rows' `staggered` = sum of the 124255 ticks (health_removed + absorbed) + sum of the stagger_cleared
                `amount` + the pool left at the end (--pool-left, read from `.bots aura <bot> 12427x` effect 1), within 2%."""
import sqlite3, json, sys, collections, re

args = [a for a in sys.argv[1:] if not a.startswith('--')]
POOL = None
if '--pool-left' in sys.argv:
    POOL = float(sys.argv[sys.argv.index('--pool-left') + 1]); args = [a for a in args if a != str(sys.argv[sys.argv.index('--pool-left') + 1])]
POOL_AT = None
if '--pool-at' in sys.argv:
    POOL_AT = int(sys.argv[sys.argv.index('--pool-at') + 1]); args = [a for a in args if a != str(POOL_AT)]
ACCEPT = '--acceptance' in sys.argv
db = sqlite3.connect(f'file:{args[0]}?mode=ro', uri=True); RUN = int(args[1])
WIN = int(args[2]) * 1000 if len(args) > 2 else 600000
SPEC = {'Zitkbrew': 'Brewmaster 268', 'Zitkwar': 'Protection Warrior 73', 'Zitkpal': 'Protection Paladin 66',
        'Zitkdru': 'Guardian 104', 'Zitkdk': 'Blood 250', 'Zitkdh': 'Vengeance 581'}
AVOIDED = {'miss', 'dodge', 'parry', 'immune', 'evade', 'resist', 'deflect', 'reflect', 'absorb'}

rows = db.execute("select e.t, b.name, e.feature, e.type, e.payload, e.map, e.id from event e left join bot b using(guid) "
                  "where run_id=? order by e.t, e.id", (RUN,)).fetchall()
_pc = {}
def P(r):
    if r[6] not in _pc: _pc[r[6]] = json.loads(r[4])
    return _pc[r[6]]

first_enter = {}; members = collections.defaultdict(set)
for r in rows:
    if r[2] == 'run' and r[3] == 'enter' and r[5] == 34 and P(r).get('group') and P(r).get('what') == 'member':
        g = P(r)['group']; first_enter.setdefault(g, r[0]); members[g].add(r[1])
tanks = {}   # tank -> the group of its first map 34 entry (a later queue re-forms parties once the bots are teleported out)
for g, mem in sorted(members.items(), key=lambda kv: first_enter[kv[0]]):
    t = next((m for m in sorted(mem) if m.startswith('Zitk')), None)
    if t and t not in tanks: tanks[t] = g
ORDER = [t for t in SPEC if t in tanks]
metrics_run = {}   # group -> (t, row)
metrics_bot = {}   # name -> (t, taken, taken_hits)
for r in rows:
    if r[2] == 'metrics' and r[3] == 'run': metrics_run[P(r)['group']] = r[0]
    if r[2] == 'metrics' and r[3] == 'bot': metrics_bot[r[1]] = (r[0], P(r)['taken'], P(r)['taken_hits'])

taken = collections.defaultdict(list)    # name -> [(t, payload)]
cleared = collections.defaultdict(list)
for r in rows:
    if r[2] == 'damage' and r[3] == 'taken': taken[r[1]].append((r[0], P(r)))
    elif r[2] == 'damage' and r[3] == 'stagger_cleared': cleared[r[1]].append((r[0], P(r)))

def parse_abs(s):
    out = []
    for part in s.split(',') if s else []:
        a, b = part.split(':'); out.append((int(a), int(b)))
    return out

def table(rs):
    """aggregate rows -> dict"""
    d = collections.Counter(); auras = collections.Counter(); avoid = collections.Counter()
    for t, p in rs:
        if p['outcome'] in AVOIDED:
            avoid[(p['kind'], p['outcome'])] += 1; continue
        d['hits'] += 1
        for k in ('before_mitigation', 'armor_mitigated', 'after_armor', 'absorbed', 'blocked', 'resisted', 'staggered', 'health_removed'):
            d[k] += p[k]
        for a, b in parse_abs(p['absorbs']): auras[a] += b
    return d, auras, avoid

def line(d, auras, avoid):
    top = ', '.join(f'{a}:{b}' for a, b in auras.most_common(4)) or '-'
    av = ', '.join(f'{k[0]} {k[1]} {v}' for k, v in sorted(avoid.items())) or '-'
    return (f'hits {d["hits"]:5d} before {d["before_mitigation"]:7d} armor {d["armor_mitigated"]:6d} after_armor {d["after_armor"]:7d} '
            f'absorbed {d["absorbed"]:6d} [{top}] blocked {d["blocked"]:6d} resisted {d["resisted"]:5d} staggered {d["staggered"]:6d} '
            f'health_removed {d["health_removed"]:6d} | avoided: {av}')

result = {}
if not ACCEPT:
    print(f'run_id {RUN}; window {WIN // 1000} s from each party first map 34 entry; table columns are over hit rows (an avoided outcome is counted at the end)')
    print('before = swing/spell before armor (0 rows excluded from nothing: a row the core does not keep it for counts 0); after_armor = the hit after armor, crit and block')
for tank in ORDER:
    g = tanks[tank]; t0 = first_enter[g]; t1 = t0 + WIN
    win = [(t, p) for t, p in taken[tank] if t0 <= t <= t1]
    fights = []; cur = None
    for r in rows:
        if r[1] != tank or r[5] != 34 or r[0] < t0 or r[0] > t1: continue
        if r[2] == 'rotation' and r[3] == 'engage' and cur is None: cur = {'t0': r[0]}
        elif cur is not None and r[2] == 'rotation' and r[3] == 'fight_end':
            cur.update(t1=r[0], result=P(r).get('result')); fights.append(cur); cur = None
    if cur is not None: cur.update(t1=t1, result='open'); fights.append(cur)
    if not ACCEPT:
        print(f'\n== {tank} ({SPEC[tank]}) {g} window {t0}..{t1}; {len(win)} damage.taken rows; {len(fights)} fights')
        inf = set()
        for i, f in enumerate(fights, 1):
            fr = [(t, p) for t, p in win if f['t0'] <= t <= f['t1']]
            for t, p in fr: inf.add(id(p))
            d, a, av = table(fr)
            print(f'  fight {i:2d} {(f["t0"] - t0) / 1000:6.1f}-{(f["t1"] - t0) / 1000:6.1f}s {f.get("result")}: ' + line(d, a, av))
        out = [(t, p) for t, p in win if id(p) not in inf]
        d, a, av = table(out)
        print(f'  outside fights: ' + line(d, a, av))
        d, a, av = table(win)
        print(f'  WINDOW: ' + line(d, a, av))
        # the sources
        src = collections.Counter();
        for t, p in win:
            if p['outcome'] not in AVOIDED: src[(p['source_entry'], p['spell'], p['kind'])] += p['health_removed']
        print('  top sources by health removed (entry, spell, kind): ' + ', '.join(f'{k}:{v}' for k, v in src.most_common(6)))

# ---- checks
print('\n==== check 1: coverage (health_removed rows vs Combat.metrics taken)')
c1 = True
for tank in ORDER:
    g = tanks[tank]; t0 = first_enter[g]; tend = metrics_run.get(g, t0 + WIN)
    rs = [p for t, p in taken[tank] if t0 <= t <= tend]
    s = sum(p['health_removed'] for p in rs)
    m = metrics_bot.get(tank)
    inwin = sum(p['health_removed'] for t, p in taken[tank] if t0 <= t <= t0 + WIN)
    if not m: print(f'  {tank}: no Combat.metrics.bot row'); c1 = False; continue
    gap = abs(s - m[1]) / max(m[1], 1) * 100
    ok = gap <= 2.0; c1 &= ok
    print(f'  {tank:9s} ({SPEC[tank]}): rows {s} ({len(rs)} rows, run end {(tend - t0) / 1000:.0f}s after entry) vs Combat.metrics taken {m[1]} ({m[2]} hits): gap {gap:.2f}% {"PASS" if ok else "FAIL"}; rows in the {WIN // 1000} s window {inwin}')
print(f'  check 1: {"PASS" if c1 else "FAIL"}')

print('\n==== check 2: row arithmetic over hit rows (an avoided outcome excluded), all six tanks')
cnt = collections.Counter(); br = {k: collections.Counter() for k in ('a', 'a0', 'b', 'c', 'd')}; tot = 0
ex = {k: {} for k in ('a', 'a0', 'b', 'c', 'd')}
for tank in ORDER:
    g = tanks[tank]; t0 = first_enter[g]; tend = metrics_run.get(g, t0 + WIN)
    for t, p in taken[tank]:
        if not (t0 <= t <= tend) or p['outcome'] in AVOIDED: continue
        tot += 1; cls = (p['kind'], p['spell'], p['outcome'] + (' killed' if p['killed'] else '') + (' absorbed' if p['absorbed'] else ''))
        dm = p.get('damage_mult') or 1.0
        if abs(p['damage_in'] - (p['after_armor'] - p['absorbed'] - p['blocked'] - p['resisted']) * dm) > 1.5: br['a'][cls] += 1; ex['a'].setdefault(cls, p)
        if abs(p['damage_in'] + p['absorbed'] + p['blocked'] + p['resisted'] - p['after_armor']) > 1: br['a0'][cls] += 1; ex['a0'].setdefault(cls, p)
        if p['health_mult'] and abs(p['health_removed'] + p['overkill'] - p['damage_in'] / p['health_mult']) > 1.01: br['b'][cls] += 1; ex['b'].setdefault(cls, p)
        if p['before_mitigation'] and abs(p['health_removed'] + p['absorbed'] + p['blocked'] + p['resisted'] - (p['before_mitigation'] - p['armor_mitigated'])) > 1:
            br['c'][cls] += 1; ex['c'].setdefault(cls, p)
        if abs(p['health_removed'] + p['absorbed'] + p['blocked'] + p['resisted'] - p['after_armor']) > 1: br['d'][cls] += 1; ex['d'].setdefault(cls, p)
print(f'  hit rows checked: {tot}')
NAMES = {'a': 'damage_in = (after_armor - absorbed - blocked - resisted) x damage_mult (+-1.5)', 'a0': 'damage_in + absorbed + blocked + resisted = after_armor (damage_mult left out)', 'b': 'health_removed + overkill = damage_in / health_mult (+-1)',
         'c': 'health_removed + absorbed + blocked + resisted = before_mitigation - armor_mitigated (rows with before_mitigation known)',
         'd': 'health_removed + absorbed + blocked + resisted = after_armor (the literal sum)'}
for k in ('a', 'a0', 'b', 'c', 'd'):
    print(f'  ({k}) {NAMES[k]}: {sum(br[k].values())} rows break it')
    for cls, n in br[k].most_common(12):
        p = ex[k][cls]
        print(f'      {cls}: {n}  e.g. before {p["before_mitigation"]} armor {p["armor_mitigated"]} after_armor {p["after_armor"]} damage_in {p["damage_in"]} dmg_mult {p.get("damage_mult", 0):.3f} hp_mult {p["health_mult"]:.3f} '
              f'health_removed {p["health_removed"]} overkill {p["overkill"]} absorbed {p["absorbed"]} [{p["absorbs"]}] blocked {p["blocked"]} resisted {p["resisted"]}')
# absorbs text adds up
bad = 0
for tank in ORDER:
    for t, p in taken[tank]:
        if sum(b for a, b in parse_abs(p['absorbs'])) != p['absorbed']: bad += 1
print(f'  rows whose absorbs text does not add up to absorbed: {bad}')
print(f'  check 2: arithmetic (a) {"PASS" if not br["a"] else "FAIL"}, (b) {"PASS" if not br["b"] else "FAIL"} (classes above); (c)/(d) are reported, not pass/fail')

print('\n==== check 3: Stagger conservation (Brewmaster)')
if 'Zitkbrew' in tanks:
    tank = 'Zitkbrew'; g = tanks[tank]; t0 = first_enter[g]
    tend = POOL_AT if POOL_AT else metrics_run.get(g, t0 + WIN)
    rs = [p for t, p in taken[tank] if t0 <= t <= tend]
    staggered = sum(p['staggered'] for p in rs)
    ticks = [p for p in rs if p['spell'] == 124255]
    tick_hr = sum(p['health_removed'] for p in ticks); tick_abs = sum(p['absorbed'] for p in ticks)
    tick_pre = sum(p['before_mitigation'] for p in ticks); tick_armor = sum(p['armor_mitigated'] for p in ticks)
    cl = [p for t, p in cleared[tank] if t0 <= t <= tend]
    by = collections.Counter(); n = collections.Counter()
    for p in cl: by[p['spell']] += p['amount']; n[p['spell']] += 1
    cleared_sum = sum(by.values())
    pool = POOL if POOL is not None else 0.0
    print(f'  rows counted: map 34 entry .. {"the pool sample" if POOL_AT else "the run end"} ({(tend - t0) / 1000:.0f} s after entry)')
    print(f'  staggered (sum of rows.staggered, the 115069 parts): {staggered} over {sum(1 for p in rs if p["staggered"])} rows')
    print(f'  124255 ticks: {len(ticks)} rows, health_removed {tick_hr} + absorbed {tick_abs} = {tick_hr + tick_abs}; armor_mitigated {tick_armor}; before_mitigation {tick_pre}; '
          f'source {dict(collections.Counter(p["source"] for p in ticks))}; health_mult {dict(collections.Counter(round(p["health_mult"], 3) for p in ticks))}')
    print(f'  stagger_cleared: {sum(n.values())} rows, amount {cleared_sum} ' + ', '.join(f'spell {k}: {n[k]} rows {by[k]}' for k in by))
    print(f'  pool left at the end (--pool-left, .bots aura effect 1): {pool}')
    lit = tick_hr + tick_abs + cleared_sum + pool
    gap = abs(staggered - lit) / max(staggered, 1) * 100
    print(f'  (literal) ticks health_removed + absorbed + cleared + pool left = {lit:.0f}; gap {gap:.2f}% {"PASS" if gap <= 2.0 else "FAIL"}')
    cor = tick_pre + cleared_sum + pool
    gap2 = abs(staggered - cor) / max(staggered, 1) * 100
    print(f'  (the tick as the pool drains it, before the armor the core takes off a physical tick) ticks before_mitigation + cleared + pool left = {cor:.0f}; gap {gap2:.2f}% {"PASS" if gap2 <= 2.0 else "FAIL"}')
