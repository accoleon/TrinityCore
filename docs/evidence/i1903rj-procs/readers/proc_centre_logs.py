"""What each item proc is centred on and how far from its caster it strikes, in the logs: the creature the caster's own hit or tick struck in the same
moment, the caster's yards to it, and the yards of every struck creature from it.   uv run --with click proc_centre_logs.py all|RUN,RUN"""
import importlib.util, importlib.machinery, sys, collections as C, math, glob, os
W = '/home/accoleon/wowmidnight/'; sys.path[:0] = [W + 'tools/lib', W + 'tools/mplus-compare']
l = importlib.machinery.SourceFileLoader('mc', W + 'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l)
mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
cache = mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
runs = [os.path.basename(p)[:-5] for p in sorted(glob.glob(W + 'docs/reference/mplus/den-of-nalorakk/*.json'))] if sys.argv[1] == 'all' else sys.argv[1].split(',')
ASK = {1310209: 'Void Eruption', 1310088: 'Acidbrood Scourge', 1306639: 'Venomfang Burst', 432616: 'Sacred Weapon', 1285510:'?'}
N = C.defaultdict(C.Counter); D = C.defaultdict(list); O = C.defaultdict(list); far = []; TR = C.defaultdict(C.Counter); n = 0
for run in runs:
    try: r = mc.resolve_ref(run, cache); act, ab = r.master(); E = r.events('DamageDone', 'Friendlies', check=False)
    except mc.Fail: continue
    if len(E) < 5000: continue
    n += 1; P = r.positions(); own = C.defaultdict(list); G = C.defaultdict(list)
    for e in E:
        if e['type'] != 'damage': continue
        a = e.get('abilityGameID')
        if a in ASK: G[(e['sourceID'], a, e['timestamp'])].append(e)
        else: own[e['sourceID']].append(e)
    import bisect
    T = {k: [e['timestamp'] for e in v] for k, v in own.items()}
    for (src, a, ts), H in G.items():
        k = ASK[a]; N[k]['bursts'] += 1; hit = {(e['targetID'], e.get('targetInstance', 0)) for e in H}
        L = own.get(src, []); i = bisect.bisect_left(T.get(src, []), ts - 40); W_ = []
        while i < len(L) and L[i]['timestamp'] <= ts + 5: W_.append(L[i]); i += 1
        W_ = [e for e in W_ if (e['targetID'], e.get('targetInstance', 0)) in hit]
        dirs = [e for e in W_ if not e.get('tick')]; ticks = [e for e in W_ if e.get('tick')]
        N[k]['direct' if dirs else 'tick only' if ticks else 'no own hit'] += 1
        me = r.near(f'{src}.0', r.fs(ts), 0.6)
        # least distance of the caster to any struck creature
        ds = []
        for e in H:
            if e.get('resourceActor') == 2 and 'x' in e and me: ds.append(math.dist(me[1:3], (e['x'] / 100, e['y'] / 100)))
        if ds:
            D[k].append(min(ds))
            if min(ds) > 45: far.append((run, k, round(r.fs(ts), 1), round(min(ds)), 'direct' if dirs else 'tick' if ticks else '-', [ab.get(e['abilityGameID'], {}).get('name') if isinstance(ab.get(e['abilityGameID']), dict) else ab.get(e['abilityGameID']) for e in W_][:3]))
        if not dirs and ticks:
            for e in ticks: TR[k][str(ab.get(e['abilityGameID']))[:60]] += 1
            c = ticks[0]
            if 'x' in c and len(ticks) == 1:
                for e in H:
                    if 'x' in e: O[k].append(math.dist((c['x'], c['y']), (e['x'], e['y'])) / 100)
q = lambda v, p: round(sorted(v)[min(len(v) - 1, int(p * len(v)))], 1) if v else None
print('logs', n)
for k in N:
    print(k, dict(N[k])); print('   caster to nearest struck: median', q(D[k], .5), '90%', q(D[k], .9), '99%', q(D[k], .99), 'max', q(D[k], 1), 'over 40 yd', sum(x > 40 for x in D[k]), 'of', len(D[k]))
    print('   struck from the ticked creature: median', q(O[k], .5), '95%', q(O[k], .95), '99%', q(O[k], .99), 'max', q(O[k], 1)); print('   ticks', TR[k].most_common(12))
print('far', len(far)); print('\n'.join(map(str, far[:40])))
