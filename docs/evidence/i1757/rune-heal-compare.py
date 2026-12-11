# usage: rune-heal-compare.py <events.sqlite> <encounter id> [<group-order names...>]
# Rune heals (raw = amount, effective = amount - overheal) per minute, heal targets, Lingering damage per tick.
import json, sqlite3, sys, collections as C
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
enc = int(sys.argv[2])
o, e = db.execute('select opened_ms, ended_ms from encounter where id=?', (enc,)).fetchone()
dur = (e - o) / 60000
REF = {1263002: (188.9e3, 525e3), 1287665: (50.7e3, 180e3)}
names = {g: n for g, n in db.execute('select guid,name from encounter_player where encounter=?', (enc,))}
print('encounter', enc, '%.1f s' % (dur * 60))
ev = C.defaultdict(list)
for g, p in db.execute("select guid,payload from event where subsystem='Combat' and feature='heal' and type='done' and t between ? and ?", (o, e)):
    d = json.loads(p)
    if d['spell'] in REF: ev[d['spell']].append((g, d))
for spell, (reff, rraw) in REF.items():
    rows = ev[spell]
    raw = sum(d['amount'] for _, d in rows); eff = sum(d['effective'] for _, d in rows)
    print(f'heal {spell}: effective {eff/dur:,.0f}/min (ref {reff:,.0f}, x{eff/dur/reff:.2f})  raw {raw/dur:,.0f}/min (ref {rraw:,.0f}, x{raw/dur/rraw:.2f})  overheal {100*(raw-eff)/max(raw,1):.0f}%  heals {len(rows)}')
    tg = C.Counter(d['target'] for _, d in rows)
    print('  targets:', ', '.join(f'{t} {n} ({100*n/len(rows):.0f}%)' for t, n in tg.most_common(8)), '| distinct', len(tg))
    cs = C.defaultdict(lambda: [0, 0, 0])
    for g, d in rows:
        c = cs[names.get(g, str(g))]; c[0] += d['amount']; c[1] += d['effective']; c[2] += 1
    for n, (a, f, k) in sorted(cs.items()):
        print(f'  carrier {n:12} raw {a/dur:>9,.0f}/min eff {f/dur:>9,.0f}/min overheal {100*(a-f)/max(a,1):.0f}% n {k}')
print('Lingering damage 1287663 per carrier (ticks, mean per tick, ref total 191k/min):')
cs = C.defaultdict(lambda: [0, 0])
for g, p in db.execute("select guid,payload from event where subsystem='Combat' and feature='damage' and type='done' and t between ? and ?", (o, e)):
    d = json.loads(p)
    if d.get('spell') == 1287663:
        c = cs[names.get(g, str(g))]; c[0] += d.get('amount', 0) + d.get('absorbed', 0) + d.get('overkill', 0); c[1] += 1
for n, (a, k) in sorted(cs.items()):
    print(f'  {n:12} ticks {k:4} mean {a/k:7,.0f} total {a/dur:>8,.0f}/min')
print(f'  raid total {sum(a for a,_ in cs.values())/dur:,.0f}/min')
