"""gap.py for every enemy ability of the dungeon that two or more creatures cast: gaps between two casters, and those under 3 s and 3.6 s.
uv run -q --with click python gapall.py"""
import importlib.util, importlib.machinery, sys, collections as C, pickle
W = '/home/accoleon/wowmidnight/'; sys.path[:0] = [W + 'tools/lib', W + 'tools/mplus-compare']
l = importlib.machinery.SourceFileLoader('mc', W + 'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l); mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
K = pickle.load(open('/home/accoleon/.claude-personal/jobs/dfafac33/tmp/an/tombcasts.pkl', 'rb')); cache = mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
G, src, nm = C.defaultdict(list), {}, {}
for key in sorted(K, key=str):
    try: r = mc.resolve_ref(str(key), cache); act, ab = r.master(); ev = list(r.events('Casts', 'Enemies', check=False))
    except Exception: continue
    B = C.defaultdict(list)
    for e in ev:
        if e['type'] == 'cast' and e.get('abilityGameID', 0) > 1: B[(e['abilityGameID'], e.get('sourceID'))].append((r.fs(e['timestamp']), e.get('sourceInstance', 0)))
    for (sp, a), c in B.items():
        c.sort(); v = ab.get(sp); nm[sp] = v.get('name') if isinstance(v, dict) else v; src[sp] = act.get(a, {}).get('name')
        G[sp] += [y - x for (x, i), (y, j) in zip(c, c[1:]) if i != j and y - x < 30]
for sp, g in sorted(G.items(), key=lambda x: -len(x[1])):
    if len(g) >= 40: print(sp, nm[sp], '|', src[sp], '| gaps', len(g), 'under 1 s', sum(x < 1 for x in g), 'under 3 s', sum(x < 3 for x in g), 'under 3.6 s', sum(x < 3.6 for x in g), 'under 4.5 s', sum(x < 4.5 for x in g))
