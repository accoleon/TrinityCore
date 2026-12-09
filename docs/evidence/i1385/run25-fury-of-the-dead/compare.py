"""Per-spec vs_ref and kill time: run 22 (no Fury of the Dead) against run 25 (Fury of the Dead at 6 %)."""
import json, sys, os, statistics, collections
here = os.path.dirname(os.path.abspath(__file__)); r22 = os.path.join(here, '..', 'run22-damage-modifiers')
runs = {'run22': [os.path.join(r22, f) for f in ('attempt1-encounter-1.json', 'attempt1-encounter-2.json', 'attempt2-encounter-3.json', 'attempt2-encounter-4.json')],
        'run25': [os.path.join(here, f) for f in sorted(os.listdir(here)) if f.endswith('.json') and 'encounter' in f]}
for enc in ('The Coiled Altar', "Ula'tek"):
    print('==', enc)
    per = collections.defaultdict(lambda: collections.defaultdict(list)); times = collections.defaultdict(list); rdps = collections.defaultdict(list)
    for run, files in runs.items():
        for f in files:
            d = json.load(open(f))
            if d['encounter']['name'] != enc: continue
            times[run].append(round(d['encounter']['duration_s'], 1))
            rdps[run].append(sum(p['amount'] for p in d['damage']) / d['encounter']['duration_s'])
            for p in d['damage']:
                if p['role'] == 'dps' and p.get('vs_ref'): per[p['spec']][run].append(p['vs_ref'])
    print('kill s: run22 %s  run25 %s' % (times['run22'], times['run25']))
    print('raid dps: run22 %s  run25 %s' % ([round(x) for x in rdps['run22']], [round(x) for x in rdps['run25']]))
    print('%-24s %8s %8s %7s' % ('spec (dps role)', 'run22', 'run25', 'ratio'))
    for spec in sorted(per):
        a = per[spec]['run22']; b = per[spec]['run25']
        if a and b: print('%-24s %8.2f %8.2f %7.3f' % (spec, statistics.median(a), statistics.median(b), statistics.median(b) / statistics.median(a)))
        else: print('%-24s %8s %8s' % (spec, '%.2f' % statistics.median(a) if a else '-', '%.2f' % statistics.median(b) if b else '-'))
