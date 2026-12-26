"""takenlogs.py OUT.json: hits on players of each enemy ability over the stored logs, and the logs read."""
from logbase import *
import json
n, C, M = 0, collections.Counter(), collections.Counter()
for run in RUNS:
    try: L = Log(run); ev = L.ev('DamageTaken', 'Friendlies', None, None)
    except Exception as x: print(run, 'not read', repr(x)[:80]); continue
    n += 1
    for e in ev:
        if e['type'] == 'damage' and e.get('targetID') in L.pl and (e.get('amount') or e.get('absorbed')):
            C[e['abilityGameID']] += 1; M[e['abilityGameID'], L.pl[e['targetID']]['role'] == 'tank'] += 1
json.dump({'logs': n, 'hits': C, 'off': {str(a): v for (a, t), v in M.items() if not t}}, open(sys.argv[1], 'w')); print('logs', n, 'abilities', len(C))
