"""The seconds between two casts of one ability by different creatures of one kind, in every stored log of the dungeon.
uv run -q --with click python gap.py SPELL[,SPELL...]"""
import importlib.util, importlib.machinery, sys, collections as C, pickle
W = '/home/accoleon/wowmidnight/'; sys.path[:0] = [W + 'tools/lib', W + 'tools/mplus-compare']
l = importlib.machinery.SourceFileLoader('mc', W + 'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l); mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
K = pickle.load(open('/home/accoleon/.claude-personal/jobs/dfafac33/tmp/an/tombcasts.pkl', 'rb')); cache = mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
S = [int(x) for x in sys.argv[1].split(',')]
G, N, low, runs, own = C.defaultdict(list), C.Counter(), C.defaultdict(list), 0, C.defaultdict(list)
for key in sorted(K, key=str):
    try:
        r = mc.resolve_ref(str(key), cache); act, ab = r.master(); ev = list(r.events('Casts', 'Enemies', check=False))
    except Exception as x: print(key, repr(x)[:100], file=sys.stderr); continue
    runs += 1
    for sp in S:
        c = sorted((r.fs(e['timestamp']), e.get('sourceInstance', 0)) for e in ev if e.get('abilityGameID') == sp and e['type'] == 'cast'); N[sp] += len(c)
        last = {}
        for (a, i), (b, j) in zip(c, c[1:]):
            if i != j and b - a < 30: G[sp].append(b - a); low[sp].append((round(b - a, 2), str(key), round(a, 1)))
        for a, i in c:
            if i in last and a - last[i] < 60: own[sp].append(a - last[i])
            last[i] = a
print('logs', runs)
for sp in S:
    g = G[sp]; h = C.Counter(int(x * 2) / 2 for x in g if x < 12)
    print(sp, 'casts', N[sp], 'gaps', len(g), 'under 1 s', sum(x < 1 for x in g), 'under 3 s', sum(x < 3 for x in g), 'under 3.6 s', sum(x < 3.6 for x in g), '| by half seconds', sorted(h.items()), '| smallest', sorted(low[sp])[:6], '| own repeat median', own[sp] and sorted(own[sp])[len(own[sp]) // 2])
