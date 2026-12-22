"""Replay of Spell Reflection rules over our archives' Arms Warriors: at each second in combat the loss still to come within 3 s
(all damage, the gate's `projected_loss_pct(3000)`, taken here as the damage that really came) decides a press; the cooldown is
23 s and the aura covers 5 s. Prints presses a minute, the share of all magic damage covered, and the share of Feasts covered."""
import json, sqlite3, sys
from collections import defaultdict, Counter
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import zstcache
from pathlib import Path
RT = Path('/home/accoleon/wowmidnight-runtime'); CD, DUR = 23000, 5000
W = []
for spec in sys.argv[1:]:
    a, runs = spec.split(':')
    db = sqlite3.connect(f"file:{zstcache.materialize(RT/'evidence'/a/'bots-events-final.sqlite.zst', RT)}?mode=ro&immutable=1", uri=True)
    names = dict(db.execute('select guid,name from bot'))
    for run in runs.split(','):
        by = defaultdict(list)
        for t, g, p in db.execute(f"select t,guid,payload from event where run_id={run} and feature='damage' and type='taken'"):
            d = json.loads(p)
            if (d.get('source_guid') or '').startswith('Creature') and d.get('max_hp'):
                by[g].append((t, (d['damage'] + (d.get('absorbed') or 0)) / d['max_hp'] * 100, d['school'] > 1 and d['kind'] != 'melee', d['spell'], d['source']))
        inst = {}
        for g in by:
            if names[g].startswith('Tret'):
                suf = names[g][len('Tretrarrei'):]
                mates = [x for x in by if x != g and names[x].endswith(suf) and names[x][:4] in ('Saed', 'Tufl', 'Kuko')]
                W.append((sorted(by[g]), [sorted(by[m]) for m in mates]))
def ahead(ev, t, ms, magic=False): return sum(x[1] for x in ev if t < x[0] <= t + ms and (x[2] or not magic))
rules = {'on cooldown (i1903dr)': lambda e, m, t: True,
         'loss>=15 and 2 members>=20 (i1903dy)': lambda e, m, t: ahead(e, t, 3000) >= 15 and (ahead(e, t, 4000) >= 20) + sum(ahead(x, t, 4000) >= 20 for x in m) >= 2,
         'loss>=15': lambda e, m, t: ahead(e, t, 3000) >= 15, 'loss>=20': lambda e, m, t: ahead(e, t, 3000) >= 20,
         'loss>=25': lambda e, m, t: ahead(e, t, 3000) >= 25}
rules['magic>=10'] = lambda e, m, t: ahead(e, t, 3000, True) >= 10
rules['magic>=15'] = lambda e, m, t: ahead(e, t, 3000, True) >= 15
rules['magic>=20'] = lambda e, m, t: ahead(e, t, 3000, True) >= 20
for name, f in rules.items():
    press = cov = tot = feast = fc = mins = 0; on = Counter()
    for e, m in W:
        secs = sorted({x[0] // 1000 for x in e}); mins += len(secs) / 60; rdy = 0; wins = []
        for s in range(secs[0] - 3, secs[-1] + 1):
            t = s * 1000
            if t < rdy or not any(abs(x - s) <= 6 for x in (secs if len(secs) < 40 else [y for y in secs if s - 6 <= y <= s + 6])): continue
            if f(e, m, t):
                wins.append(t); rdy = t + CD; press += 1
                h = Counter()
                for x in e:
                    if t < x[0] <= t + DUR and x[2]: h[x[3]] += x[1]
                on[h.most_common(1)[0][0] if h else 0] += 1
        for x in e:
            if x[2]:
                c = any(w < x[0] <= w + DUR for w in wins); tot += x[1]; cov += x[1] * c
                if x[3] == 1238725: feast += 1; fc += c
    print(f'{name:40s} presses {press} covered magic {cov / tot:.2f} per press {cov / max(1,press):.0f}% of max health; Feast ticks covered {fc}/{feast} = {fc / max(1, feast):.2f}; on {on.most_common(6)}')
