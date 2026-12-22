"""feast.py DB RUN: per party the first Spirit of Hunger's death and the Feast of Misery casts (1238725) begun before it."""
import sys, sqlite3, json, statistics as st
from lib import *
D = []; F = []
for P in parties(sys.argv[1], int(sys.argv[2])):
    first = next(((t, J(p).get('target_guid')) for t, g, k, p, x, y in P['ev'] if k == 'damage.done' and '"target_entry":245855' in p and '"killed":true' in p), None)
    casts = []
    last = {}
    for t, g, k, p, x, y in P['ev']:
        if k == 'damage.taken' and '"spell":1238725' in p and (not first or t <= first[0]):
            src = J(p).get('source_guid')
            if t - last.get(src, -99) > 6 and J(p).get('source_guid') == first[1]: casts.append(t)
            last[src] = t
    D.append(first and first[0]); F.append(len(casts))
    print(P['s'], 'first Spirit dead', first and round(first[0], 1), 'Feasts of the first Spirit (runs of damage ticks)', len(casts), [round(c) for c in casts[:6]])
print('median death', st.median([d for d in D if d]), 'parties with 3+ Feasts', sum(f >= 3 for f in F))
