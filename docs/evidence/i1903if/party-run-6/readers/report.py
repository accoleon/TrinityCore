"""report.py ITEMS.pkl ROUNDS.pkl [--rows]: the first gather per party, gathers of 7+ creatures by spec, group cooldowns, the checklist rows."""
import sys, pickle, statistics as st, collections as C
R = pickle.load(open(sys.argv[1], 'rb')); G = pickle.load(open(sys.argv[2], 'rb'))
REF = pickle.load(open('ref.pkl', 'rb'))[0]
from stats import spec_stats
ref = spec_stats(REF)
W = ('party', 'Brew', 'Feral', 'Arms', 'Outlaw', 'Resto')
share = lambda g, w: (g['st'][w][0] / ref[w][0], g['st'][w][0] / ref[w][0] * (ref[w][1] / g['st'][w][1]) ** 0.863 if g['st'][w][1] else None)
def m(v, f='{:.1f}'):
    v = [x for x in v if x is not None]
    return '-' if not v else f.format(st.median(v))
ARMS = [('+20 b11', 'va vb vc'), ('+20 rule', 'vd ve vf'), ('+24', 'wa wb wc wd we wf')]
if R and not any(s[0] in 'vw' for s in R): ARMS = [('+20', ' '.join(s for s in R if R[s]['lv'] == 20)), ('+24', ' '.join(s for s in R if R[s]['lv'] == 24))]
print('reference 26582959, 0-40 s after its first stand:', {w: ('%.2f M/s' % ref[w][0], '%.1f struck' % ref[w][1]) for w in W})
print('\n## first gather\n| party | chosen+beside (reason) | fought (of chosen) | candidates | stand s after key | pack within 8 yd after stand | party M/s | struck | share raw / at equal count | Feral | Arms | Outlaw | Brew | HT/SL first s | Rallying s | dead 60 s |')
print('|' + '---|' * 16)
for s, o in R.items():
    g = next((x for x in o['G'] if x['i'] == 0), None); d = o.get('decide', {}); r = next((x for x in G[s]['G']), None)
    cd = o['cds'][0]['rows'] if o['cds'] else []
    hs = next((a[0] for a in cd if a[1] in ('HT', 'SL') and a[0] >= -10), None); rc = next((a[0] for a in cd if a[1] == 'RC' and a[0] >= -10), None)
    f = lambda w: '%.2f/%.2f' % share(g, w) if g and share(g, w)[1] is not None else '-'
    o['_first'] = dict(hs=hs, rc=rc, share={w: share(g, w) for w in W} if g else {}, met=r and r['met'], n=g and g['st']['party'][1], dps=g and g['st']['party'][0])
    print(f"| {s} | {d.get('chosen')}+{d.get('beside')} ({d.get('reason')}) | {r['met'] if r else '-'} ({r['chosen_met'] if r else '-'}) | {d.get('candidates','').strip()} | {o.get('stand') and round(o['stand'],1)} | {o.get('together') and round(o['together'],1)} | "
          f"{'%.2f' % g['st']['party'][0] if g else '-'} | {'%.1f' % g['st']['party'][1] if g else '-'} | {f('party')} | {f('Feral')} | {f('Arms')} | {f('Outlaw')} | {f('Brew')} | {hs} | {rc} | {len(o.get('dead_60', []))} |")
print('\n### medians by arm')
for nm, ss in ARMS:
    P = [R[s] for s in ss.split() if s in R and '_first' in R[s]]
    if not P: continue
    print(nm, 'chosen', m([o['decide']['chosen'] + (o['decide']['beside'] or 0) for o in P], '{:.0f}'), 'fought', m([o['_first']['met'] for o in P], '{:.0f}'), 'stand s', m([o.get('stand') for o in P]), 'within 8 yd', m([o.get('together') for o in P]),
          'party M/s', m([o['_first']['dps'] for o in P], '{:.2f}'), 'struck', m([o['_first']['n'] for o in P]),
          '| share raw/equal:', ' '.join(f"{w} {m([o['_first']['share'].get(w,(None,None))[0] for o in P],'{:.2f}')}/{m([o['_first']['share'].get(w,(None,None))[1] for o in P],'{:.2f}')}" for w in W),
          '| HT/SL', m([o['_first']['hs'] for o in P]), 'RC', m([o['_first']['rc'] for o in P]), '(n=%d)' % sum(o['_first']['rc'] is not None for o in P))
print('\n## every stand, 40 s window, by creatures struck by the party (median share raw / at equal count)')
for lo, hi in ((7, 9.999), (10, 99)):
    V = [g for o in R.values() for g in o['G'] if lo <= g['st']['party'][1] <= hi]
    print(f' struck {lo}-{hi:.0f}: {len(V)} gathers;', ' '.join(f"{w} {m([share(g,w)[0] for g in V],'{:.2f}')}/{m([share(g,w)[1] for g in V],'{:.2f}')}" for w in W))
V = [g for o in R.values() for g in o['G'] if g['st']['Feral'][1] >= 7]
print(f" Feral at 7+ struck by the Feral: {len(V)} gathers, struck {m([g['st']['Feral'][1] for g in V])}, share raw {m([share(g,'Feral')[0] for g in V],'{:.2f}')}, at equal count {m([share(g,'Feral')[1] for g in V],'{:.2f}')}")
print('\n## group cooldowns, first three stands')
ready = [c for o in R.values() for c in o['cds'][:1] if c['seen60']]
print('one of HT/SL ready at stand+60:', sum(bool(c['ready60']) for c in ready), 'of', len(ready))
firsts = []; seconds = []; bad = []
for s, o in R.items():
    for i, c in enumerate(o['cds']):
        h = [a for a in c['rows'] if a[1] in ('HT', 'SL') and a[0] >= -5]
        if h: firsts.append((s, i, h[0][0], h[0][2], h[0][3]))
        if len(h) > 1: seconds.append((s, i, round(h[1][0] - h[0][0], 1), h[1][4]))
        bad += [(s, i, *b) for b in c['dead_ready']]
print(' first HT/SL after a stand: n', len(firsts), 's', m([f[2] for f in firsts]), 'lost', m([f[3] for f in firsts], '{:.0f}'), 'lowest', m([f[4] for f in firsts], '{:.0f}'),
      '| 15-45 s', sum(15 <= f[2] <= 45 for f in firsts), 'within 5 s', sum(f[2] <= 5 for f in firsts), '| lowest <=80', sum(f[4] <= 80 for f in firsts))
print(' second in the same window: gaps', [x[2] for x in seconds], 'under 20 s', sum(x[2] < 20 for x in seconds), '; under 45 s with fewer than 2 at 40%', sum(x[2] < 45 and x[3] < 2 for x in seconds))
print(' deaths with HT or SL ready and 150% lost:', len(bad), bad[:12])
print(' first gather Rallying Cry pressed in', sum(o['_first']['rc'] is not None for o in R.values() if '_first' in o), 'of', len(R))
if '--rows' not in sys.argv: sys.exit()
def tot(k):
    c = C.Counter()
    for o in R.values(): c.update(o.get(k, {}))
    return dict(c)
print('\n## hi')
print(' open_refused role:spell', tot('open_refused')); print(' area_hit', [(s, *a) for s, o in R.items() for a in o['area_hit']])
for k in ('rake', 'swipe0'): print(' ', k, sum(o[k][0] for o in R.values()), 'of', sum(o[k][1] for o in R.values()))
print('## hj')
print(' bladestorm casts from first stand', {s: o['bladestorm_g1'] for s, o in R.items()})
print(' first within 10 s:', sum(any(t <= 10 for t in o['bladestorm_g1']) for o in R.values()), '; 2+ in 40 s:', sum(len([t for t in o['bladestorm_g1'] if t >= -5]) >= 2 for o in R.values()), 'of', len(R))
B = [(s, b) for s, o in R.items() for b in o['boss']]
for s, b in B: print(' ', s, {k: v for k, v in b.items() if k != 'own67'}, 'bellows6+', b['own67'])
if B:
    print(' Hoardmonger medians: Arms kdps', m([b['arms_kdps'] for s, b in B if b['arms_kdps']], '{:.0f}'), 'MS/min', m([b['ms_min'] for s, b in B if b['arms_kdps']]), 'Heroic/min', m([b['heroic_min'] for s, b in B if b['arms_kdps']]), 'upgrades/min', m([b['upg_min'] for s, b in B if b['arms_kdps']], '{:.2f}'))
    print(' totem casts -1.2..+2 s of bellows 2+:', sum(b['totem_in'] for s, b in B), 'over', sum(max(0, b['bellows'] - 1) for s, b in B), 'bellows')
    for j in (6, 7):
        v = [x for s, b in B for x in b['own67'] if x[0] == j]
        print(f' bellow {j}: {len(v)} pulls; own defensive fired by members (of alive)', [(x[1], x[2]) for x in v], 'with a raid cooldown', sum(bool(x[3]) for x in v))
    print(' Bonespike 1235129 hits by member over pulls', dict(sum((C.Counter(b['bonespike']) for s, b in B), C.Counter())))
print('## hl')
for s, o in R.items(): print(' ', s, o['gate'], 'spirit dead', o['spirit_dead'], 'feasts by stand+40', o['feasts_to_stand40'])
print('## hn')
print(' tank hop s', {s: o['hop'] for s, o in R.items()})
big = [(s, b) for s, o in R.items() for b in o['big']]
print(' chains of 9+:', len(big), 'planned tags', dict(C.Counter(str(b['tags']) for s, b in big)), 'tag rows', dict(sum((C.Counter(b['res']) for s, b in big), C.Counter())), 'tagger died within 30 s', sum(b['tagger_died'] for s, b in big))
for s, b in big:
    if b['tags']: print('  ', s, b)
print(' walk back (first gather): speed', m([o['walkback']['speed'] for o in R.values() if o.get('walkback')]), "Tiger's Lust in it", {s: o['walkback']['lust'] for s, o in R.items() if o.get('walkback') and o['walkback']['lust']})
print('## hr/hk')
print(' begin again within 1 s', {s: o['begin_repeat'] for s, o in R.items() if o['begin_repeat']}); print(' way.round', tot('way')); print(' gate.called', {s: o['called'] for s, o in R.items() if o['called']})
