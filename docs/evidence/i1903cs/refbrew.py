"""The reference Brewmaster's four defensive sources, per cast/tick, from the Warcraft Logs cache (mplus-compare's reader).
usage: refbrew.py [REF] [lo_s hi_s]"""
import sys, statistics, collections
from importlib.machinery import SourceFileLoader
from importlib.util import spec_from_loader, module_from_spec
P = '/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare'
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
spec = spec_from_loader('mpc', SourceFileLoader('mpc', P)); mpc = module_from_spec(spec); spec.loader.exec_module(mpc)
sel = sys.argv[1] if len(sys.argv) > 1 else '26582959'
lo = float(sys.argv[2]) if len(sys.argv) > 2 else None
hi = float(sys.argv[3]) if len(sys.argv) > 3 else None
wc = mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs')
ref = mpc.resolve_ref(sel, wc)
pl = ref.players()
tank = [a for a, p in pl.items() if p['role'] == 'tank'][0]
print('tank', tank, pl[tank])
casts = [e for e in ref.events('Casts', 'Friendlies', lo, hi, check=False) if e.get('sourceID') == tank]
ap = [(e['timestamp'], e['attackPower']) for e in casts if e.get('attackPower')]
def ap_at(t):
    best = min(ap, key=lambda x: abs(x[0] - t)) if ap else (0, 0)
    return best[1]
buffs = ref.events('Buffs', 'Friendlies', lo, hi, check=False)
heal = ref.events('Healing', 'Friendlies', lo, hi, check=False)
_, ab = ref.master()
# Celestial Infusion: applybuff absorb size, and what it absorbed before it ended
print('\n== Celestial Infusion 1241059 (shield at apply, AP at the nearest cast)')
up = {}
for e in buffs:
    if e.get('abilityGameID') == 1241059 and e.get('targetID') == tank and e['type'] in ('applybuff', 'refreshbuff'):
        a = ap_at(e['timestamp'])
        print(f"  {ref.fs(e['timestamp']):7.1f}s {e['type']} absorb={e.get('absorb')} AP={a} x{(e.get('absorb') or 0)/a if a else 0:.1f}")
# absorbed per shield
spent = collections.Counter()
for e in heal:
    if e['type'] == 'absorbed' and e.get('abilityGameID') == 1241059 and e.get('targetID') == tank:
        spent[0] += e.get('amount', 0)
print('  absorbed total', spent[0])
# the tank's active buffs at each CI cast
active = {}
for e in buffs:
    if e.get('targetID') != tank: continue
    k = e.get('abilityGameID')
    if e['type'] in ('applybuff', 'refreshbuff', 'applybuffstack'): active[k] = e
    elif e['type'] == 'removebuff': active.pop(k, None)
    if k == 1241059 and e['type'] == 'applybuff':
        print('   buffs:', ', '.join(f"{ab.get(x, x)} {x}" for x in sorted(active) if x != 1241059))
# Refreshing Drink ticks
print('\n== Refreshing Drink 1265145 ticks on the tank (raw = amount+overheal+absorbed)')
rd = [(e['timestamp'], e.get('amount', 0) + e.get('overheal', 0) + e.get('absorbed', 0), e.get('hitType')) for e in heal
      if e.get('abilityGameID') == 1265145 and e.get('targetID') == tank and e['type'] == 'heal' and e.get('sourceID') == tank]
for t, v, h in rd[:40]:
    a = ap_at(t); print(f"  {ref.fs(t):7.1f}s raw={v} crit={h==2} AP={a} x{v/a if a else 0:.2f}")
print('  ticks', len(rd), 'crit share', sum(1 for x in rd if x[2] == 2) / max(1, len(rd)))
# Celestial Fortune: per heal landing on the tank, the share followed by a 216521 within 0.05 s
print('\n== Celestial Fortune 216521')
th = [e for e in heal if e.get('targetID') == tank and e['type'] == 'heal']
cf = [e for e in th if e.get('abilityGameID') == 216521]
other = [e for e in th if e.get('abilityGameID') != 216521]
bysp = collections.Counter(e.get('abilityGameID') for e in other)
print('  heals on the tank (not CF)', len(other), 'CF procs', len(cf), f"ratio {len(cf)/max(1,len(other)):.3f}")
for s, n in bysp.most_common(15): print('   ', s, ab.get(s), n)
cfi = sorted(cf, key=lambda e: e['timestamp'])
import bisect
ts = [e['timestamp'] for e in cfi]
pair = collections.Counter(); ratios = []
for e in other:
    i = bisect.bisect_left(ts, e['timestamp'])
    for j in (i, i + 1):
        if j < len(cfi) and 0 <= cfi[j]['timestamp'] - e['timestamp'] <= 30:
            pair[e.get('abilityGameID')] += 1
            base = e.get('amount', 0) + e.get('overheal', 0) + e.get('absorbed', 0)
            c = cfi[j].get('amount', 0) + cfi[j].get('overheal', 0) + cfi[j].get('absorbed', 0)
            if base: ratios.append(c / base)
            break
print('  CF paired per source / heals of source:')
for s, n in bysp.most_common(15): print(f"    {ab.get(s)} {s}: {pair[s]}/{n} = {pair[s]/n:.2f}")
if ratios: print('  CF / its heal median', statistics.median(ratios))
crit_ap = [e for e in casts if e.get('attackPower')]
# the tank's attack power over the fight, per 10 s
print('\n== reference attack power per 10 s (casts)')
bins = collections.defaultdict(list)
for t, a in ap: bins[int(ref.fs(t) // 10)].append(a)
print('  ' + ' '.join(f"{k*10}:{int(statistics.median(v))}" for k, v in sorted(bins.items())[:40]))
print('  all median', statistics.median(a for _, a in ap), 'min', min(a for _, a in ap), 'max', max(a for _, a in ap))
# other absorbs on the tank against its maximum health: Elixir of Determination 455179 (min 8% max health), Yu'lon's Grace 414143
print('\n== absorbs applied on the tank against max health (resource rows nearest in time)')
pos = ref.positions().get(f"{tank}.0") or []
import bisect as _b
def maxhp(t):
    s = ref.fs(t); i = _b.bisect_left(pos, [s])
    for j in (i, i - 1):
        if 0 <= j < len(pos) and pos[j][5]: return pos[j][5]
    return 0
for sid in (455179, 414143, 1241059):
    rows = [e for e in buffs if e.get('abilityGameID') == sid and e.get('targetID') == tank and e['type'] in ('applybuff', 'refreshbuff', 'applybuffstack') and e.get('absorb')]
    vals = [(e['absorb'], maxhp(e['timestamp'])) for e in rows]
    vals = [(a, m) for a, m in vals if m]
    if vals:
        r = sorted(a / m for a, m in vals)
        print(f"  {sid} {ab.get(sid)}: n={len(r)} absorb/maxhp min {r[0]:.4f} median {statistics.median(r):.4f} max {r[-1]:.4f}; first rows {vals[:6]}")
# the tank's own critical strike rate per ability (damage events on enemies), against the Celestial Fortune rate
print('\n== reference tank critical strike share per ability (hitType 2)')
dd = ref.events('DamageDone', 'Friendlies', lo, hi, check=False)
cnt = collections.Counter(); cr = collections.Counter()
for e in dd:
    if e.get('sourceID') != tank or e['type'] != 'damage': continue
    cnt[e.get('abilityGameID')] += 1; cr[e.get('abilityGameID')] += e.get('hitType') == 2
for s, n in cnt.most_common(10): print(f"  {ab.get(s)} {s}: {cr[s]}/{n} = {cr[s]/n:.3f}")
tot = sum(cnt.values()); print(f"  all {sum(cr.values())}/{tot} = {sum(cr.values())/tot:.3f}")
# Celestial Fortune paired by amount: a 216521 heal of 0.7x the source heal's raw amount within 50 ms
print('\n== Celestial Fortune paired by amount (0.7x raw within 2%, 50 ms)')
def raw(e): return e.get('amount', 0) + e.get('overheal', 0) + e.get('absorbed', 0)
cfl = sorted(((e['timestamp'], raw(e)) for e in cf))
used = set(); n2 = collections.Counter(); h2 = collections.Counter()
for e in sorted(other, key=lambda e: e['timestamp']):
    s = e.get('abilityGameID'); n2[s] += 1
    want = raw(e) * 0.7; t = e['timestamp']
    i = _b.bisect_left(cfl, (t - 50, -1))
    while i < len(cfl) and cfl[i][0] <= t + 50:
        if i not in used and abs(cfl[i][1] - want) <= max(2, want * 0.02):
            used.add(i); h2[s] += 1; break
        i += 1
tn = sum(v for s, v in n2.items() if s != 143924); th = sum(v for s, v in h2.items() if s != 143924)
print(f"  non-Leech heals {tn}, paired {th} = {th/tn:.3f}; CF rows unpaired {len(cfl)-len(used)}")
for s, v in n2.most_common(16): print(f"    {ab.get(s)} {s}: {h2[s]}/{v} = {h2[s]/v:.2f}")
