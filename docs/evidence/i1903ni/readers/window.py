"""window.py OURS.pkl ENC FROM TO [GUID...]: every event of the members between two seconds of a pull, short payloads."""
import sys, pickle, json
O = pickle.load(open(sys.argv[1], 'rb')); enc, a, b = int(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4]); G = set(map(int, sys.argv[5:]))
SKIP = {('damage', 'done'), ('damage', 'white'), ('metrics', 'aura')}
SP = {250: 'Bl', 65: 'Ho', 261: 'Su', 71: 'Ar', 262: 'El'}
for p in O:
    if p['enc'] != enc: continue
    for e in p['ev'] + p['extra']:
        if a <= e[0] <= b and (e[2], e[3]) not in SKIP and (not G or e[1] in G):
            s = json.dumps({k: (round(v, 1) if isinstance(v, float) else v) for k, v in e[6].items() if v not in (0, '', False, None)})
            print(f"{e[0]:7.2f} {SP.get(p['mem'][e[1]][2]) if e[1] else '--'} {e[4] or 0:.0f},{e[5] or 0:.0f} {e[2]}.{e[3]} {s[:330]}")
