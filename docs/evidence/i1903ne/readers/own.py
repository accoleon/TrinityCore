"""own.py REFS PK_DIR: creatures first struck after the boss's first strike (its own summons, and packs that join), damage per run in millions: the reference runs and ours."""
import pickle, sys, os, collections as C
N = {241812: 'The Hoardmonger', 244100: 'Sentinel of Winter', 246404: 'Nalorakk'}
ref = {b: C.defaultdict(list) for b in N}; our = {b: C.defaultdict(list) for b in N}; nr = C.Counter(); no = C.Counter()
for r in pickle.load(open(sys.argv[1], 'rb')):
    for b, a, e, k in r['bosses']:
        nr[b] += 1; got = C.Counter()
        for u in r['U'].values():
            t = [x for x in u['ev'] if a - 60 <= x[0] <= e]
            if t and t[0][0] > a and u['entry'] not in N: got[(u['name'])] += sum(x[1] for x in t)
        for n, d in got.items(): ref[b][n].append(d / 1e6)
for f in sorted(os.listdir(sys.argv[2])):
    P = pickle.load(open(sys.argv[2] + '/' + f, 'rb'))
    for n, a, e, res, h, i in P['enc']:
        b = next(k for k, v in N.items() if v == n)
        if res != 'kill': continue
        no[b] += 1; first = {}; got = C.Counter()
        for x in P['ev']:
            if (x[2], x[3]) == ('damage', 'done') and x[4]['target_entry'] not in N:
                g = x[4]['target_guid']; first.setdefault(g, x[0])
                if a <= x[0] <= e and first[g] > a: got[x[4]['target']] += x[4]['amount']
        for n2, d in got.items(): our[b][n2].append(d / 1e6)
for b in N:
    print(N[b], 'reference runs', nr[b], 'our kills', no[b])
    for n in sorted(set(ref[b]) | set(our[b]), key=lambda n: -sum(ref[b].get(n, [0]))):
        f = lambda v: f"{len(v)} runs, {sum(v)/len(v):.1f}M" if v else '-'
        print(f"  {n:26s} reference {f(ref[b].get(n)):18s} | ours {f(our[b].get(n))}")
