#!/usr/bin/env python3
"""usage: feast_pool.py <wcl-ref events --json file>[.gz] [<sizes file>]
Per Ravenous Feast strike (1290662 damage events of one 0.5 s window) of each kill: the players hit, the largest
unmitigatedAmount (one player's share before armor and absorbs) and their product, the strike's pool. A sizes file
holds `RANKSIZE <code> <fight> <players>` lines."""
import gzip, json, re, sys
path = sys.argv[1]
d = json.load(gzip.open(path) if path.endswith('.gz') else open(path))
sizes = {}
if len(sys.argv) > 2:
    for line in open(sys.argv[2]):
        m = re.match(r'RANKSIZE (\S+) (\d+) (\S+)', line)
        if m:
            sizes[(m[1], int(m[2]))] = m[3]
for k in d['kills']:
    ev = [e for e in k['events'] if e['type'] == 'damage' and e['ability'] == 1290662]
    strikes = []
    for e in ev:
        if strikes and e['t_s'] - strikes[-1][0]['t_s'] < 0.5:
            strikes[-1].append(e)
        else:
            strikes.append([e])
    out = []
    for s in strikes:
        share = max(e.get('unmitigatedAmount') or 0 for e in s)
        out.append('%.1f:%dx%d=%d' % (s[0]['t_s'], len(s), share, len(s) * share))
    print(k['report'], k['fight'], 'size', sizes.get((k['report'], k['fight']), '-'), ' '.join(out))
