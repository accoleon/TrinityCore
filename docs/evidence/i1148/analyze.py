"""Item 1142 read of a slice bots-events.sqlite: python3 -I analyze.py <sqlite> <run_id> [window_s=600] [--pool-left N --pool-at EPOCH_MS] [--acceptance]

Per tank (the member whose name starts with Zitk of each party that entered map 34), over the window first map 34 entry + window_s:
the Combat.damage.taken table (original = the packet's original damage, the hit before this row's absorb, resist and block, armor already
taken - the packets carry no armor field; absorbed with the top absorbing auras by spell id; blocked; resisted; staggered; health removed;
avoided swings and spells by outcome) per fight (the tank's rotation engage .. fight_end) and for the whole window, then the checks:
  1 coverage    sum of the tank's health_removed rows over the run (map 34 entry .. the run's Combat.metrics.run row) vs the Combat.metrics.bot
                `taken` of that run (within 2%)
  2 arithmetic  per hit row (an avoided outcome is excluded): (a) damage = (original - absorbed - resisted [- blocked for a melee swing, whose
                original includes the block]) x damage_mult; (b) health_removed + overkill = damage / health_mult; (c) the literal sum
                health_removed + absorbed + blocked + resisted = original. Breaks are counted by kind/spell/outcome.
  3 stagger     Brewmaster: sum of the rows' `staggered` = sum of the 124255 ticks (health_removed + absorbed) + the stagger_cleared `amount` +
                the pool left (--pool-left, `.bots aura <bot> 12427x` effect 1 at --pool-at), within 2%."""

import sqlite3, json, sys, collections, re

args = [a for a in sys.argv[1:] if not a.startswith('--')]
# item 1148: --pool Name:LEFT:EPOCH_MS (repeatable) replaces --pool-left/--pool-at: one sample per Brewmaster
POOLS = {}
for i, a in enumerate(sys.argv):
    if a == '--pool':
        n, v, at = sys.argv[i + 1].split(':'); POOLS[n] = (float(v), int(at)); args = [x for x in args if x != sys.argv[i + 1]]
ACCEPT = '--acceptance' in sys.argv
db = sqlite3.connect(f'file:{args[0]}?mode=ro', uri=True); RUN = int(args[1])
WIN = int(args[2]) * 1000 if len(args) > 2 else 600000
SPEC = {'Zitkbrewa': 'Brewmaster 268', 'Zitkmista': 'Brewmaster 268'}  # item 1148: Zitkmista is a Brewmaster (guid order seats it as a tank)
BREW = list(SPEC)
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
    t = next((m for m in sorted(mem) if m in SPEC), None)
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
        for k in ('original', 'damage', 'absorbed', 'blocked', 'resisted', 'staggered', 'health_removed', 'overkill'):
            d[k] += p[k]
        for a, b in parse_abs(p['absorbs']): auras[a] += b
    return d, auras, avoid

def line(d, auras, avoid):
    top = ', '.join(f'{a}:{b}' for a, b in auras.most_common(4)) or '-'
    av = ', '.join(f'{k[0]} {k[1]} {v}' for k, v in sorted(avoid.items())) or '-'
    return (f'hits {d["hits"]:5d} original {d["original"]:7d} damage {d["damage"]:7d} '
            f'absorbed {d["absorbed"]:6d} [{top}] blocked {d["blocked"]:6d} resisted {d["resisted"]:5d} staggered {d["staggered"]:6d} '
            f'health_removed {d["health_removed"]:6d} overkill {d["overkill"]:5d} | avoided: {av}')

result = {}
if not ACCEPT:
    print(f'run_id {RUN}; window {WIN // 1000} s from each party first map 34 entry; table columns are over hit rows (an avoided outcome is counted at the end)')
    print('original = the packet original damage (the hit after armor, crit and, for a melee swing, block); the combat log packets carry no armor field')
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
KEYS = ('a', 'b', 'c')
br = {k: collections.Counter() for k in KEYS}; ex = {k: {} for k in KEYS}; tot = 0
for tank in ORDER:
    g = tanks[tank]; t0 = first_enter[g]; tend = metrics_run.get(g, t0 + WIN)
    for t, p in taken[tank]:
        if not (t0 <= t <= tend) or p['outcome'] in AVOIDED: continue
        tot += 1; cls = (p['kind'], p['spell'], p['outcome'] + (' killed' if p['killed'] else '') + (' absorbed' if p['absorbed'] else ''))
        pre = p['original'] - p['absorbed'] - p['resisted'] - (p['blocked'] if p['kind'] == 'melee' else 0)
        if abs(p['damage'] - pre * (p['damage_mult'] or 1.0)) > 1.5: br['a'][cls] += 1; ex['a'].setdefault(cls, p)
        if p['health_mult'] and abs(p['health_removed'] + p['overkill'] - p['damage'] / p['health_mult']) > 1.01: br['b'][cls] += 1; ex['b'].setdefault(cls, p)
        if abs(p['health_removed'] + p['absorbed'] + p['blocked'] + p['resisted'] - p['original']) > 1: br['c'][cls] += 1; ex['c'].setdefault(cls, p)
print(f'  hit rows checked: {tot}')
NAMES = {'a': 'damage = (original - absorbed - resisted [- blocked, melee]) x damage_mult (+-1.5)',
         'b': 'health_removed + overkill = damage / health_mult (+-1)',
         'c': 'health_removed + absorbed + blocked + resisted = original (the literal sum, health_removed after damage_mult and health_mult)'}
for k in KEYS:
    print(f'  ({k}) {NAMES[k]}: {sum(br[k].values())} rows break it')
    for cls, n in br[k].most_common(12):
        p = ex[k][cls]
        print(f'      {cls}: {n}  e.g. original {p["original"]} damage {p["damage"]} dmg_mult {p["damage_mult"]:.3f} hp_mult {p["health_mult"]:.3f} '
              f'health_removed {p["health_removed"]} overkill {p["overkill"]} absorbed {p["absorbed"]} [{p["absorbs"]}] blocked {p["blocked"]} resisted {p["resisted"]}')
# absorbs text adds up
bad = 0
for tank in ORDER:
    for t, p in taken[tank]:
        if sum(b for a, b in parse_abs(p['absorbs'])) != p['absorbed']: bad += 1
print(f'  rows whose absorbs text does not add up to absorbed: {bad}')
print(f'  check 2: (a) {sum(br["a"].values())} breaks, (b) {sum(br["b"].values())} breaks, (c) {sum(br["c"].values())} breaks (classes above)')

print('\n==== check 3: Stagger conservation (Brewmaster)')
for tank in BREW:
  if tank in tanks:
    g = tanks[tank]; t0 = first_enter[g]
    POOL, POOL_AT = POOLS.get(tank, (None, None))
    tend = POOL_AT if POOL_AT else metrics_run.get(g, t0 + WIN)
    rs = [p for t, p in taken[tank] if t0 <= t <= tend]
    staggered = sum(p['staggered'] for p in rs)
    ticks = [p for p in rs if p['spell'] == 124255]
    tick_hr = sum(p['health_removed'] for p in ticks); tick_abs = sum(p['absorbed'] for p in ticks)
    tick_pre = 0; tick_armor = 0
    cl = [p for t, p in cleared[tank] if t0 <= t <= tend]
    by = collections.Counter(); n = collections.Counter()
    for p in cl: by[p['spell']] += p['amount']; n[p['spell']] += 1
    cleared_sum = sum(by.values())
    pool = POOL if POOL is not None else 0.0
    print(f'  == {tank}')
    print(f'  rows counted: map 34 entry .. {"the pool sample" if POOL_AT else "the run end"} ({(tend - t0) / 1000:.0f} s after entry)')
    print(f'  staggered (sum of rows.staggered, the 115069 parts): {staggered} over {sum(1 for p in rs if p["staggered"])} rows')
    print(f'  124255 ticks: {len(ticks)} rows, health_removed {tick_hr} + absorbed {tick_abs} = {tick_hr + tick_abs}; original {sum(p['original'] for p in ticks)}; '
          f'source {dict(collections.Counter(p["source"] for p in ticks))}; health_mult {dict(collections.Counter(round(p["health_mult"], 3) for p in ticks))}')
    print(f'  stagger_cleared: {sum(n.values())} rows, amount {cleared_sum} ' + ', '.join(f'spell {k}: {n[k]} rows {by[k]}' for k in by))
    print(f'  pool left at the end (--pool-left, .bots aura effect 1): {pool}')
    lit = tick_hr + tick_abs + cleared_sum + pool
    gap = abs(staggered - lit) / max(staggered, 1) * 100
    print(f'  (literal) ticks health_removed + absorbed + cleared + pool left = {lit:.0f}; gap {gap:.2f}% {"PASS" if gap <= 2.0 else "FAIL"}')
    mean = (tick_hr + tick_abs) / max(len(ticks), 1)
    over = sum(1 for p in ticks if p['original'] > p['health_removed'] + p['absorbed'])
    print(f'  {tank}: 124255 tick rows {len(ticks)}, mean health_removed+absorbed {mean:.2f}, rows with original > health_removed+absorbed: {over}')
