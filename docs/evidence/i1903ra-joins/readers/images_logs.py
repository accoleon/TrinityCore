"""Mirror Image as the logged Mages press it: health, damage taken in the 3 s before, creatures in the fight, distance to the pack, images' first hit; the patrolling Spirits' first touch beside the pull.   uv run --with click images_logs.py"""
import importlib.util, importlib.machinery, sys, collections as C, math, glob, os, statistics as S
W = '/home/accoleon/wowmidnight/'; sys.path[:0] = [W + 'tools/lib', W + 'tools/mplus-compare']
l = importlib.machinery.SourceFileLoader('mc', W + 'tools/mplus-compare/mplus-compare'); s = importlib.util.spec_from_loader('mc', l)
mc = importlib.util.module_from_spec(s); sys.modules['mc'] = mc; l.exec_module(mc)
cache = mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); tot = 0; mins = 0; H = []
for p in sorted(glob.glob(W + 'docs/reference/mplus/den-of-nalorakk/*.json')):
    run = os.path.basename(p)[:-5]
    try: r = mc.resolve_ref(run, cache); act, ab = r.master(); pl = r.players()
    except mc.Fail: continue
    ms = [i for i, q in pl.items() if q['cls'] == 'Mage']
    if not ms: continue
    P = r.positions(); D = r.events('DamageDone', check=False); T = r.events('DamageTaken', check=False); K = r.events('Casts', check=False)
    if len(D) < 5000: continue
    own = r.owner(); mins += (r.end_ms - r.start_ms) / 60000
    for m in ms:
        for e in K:
            if e.get('sourceID') != m or e['type'] != 'cast' or e.get('abilityGameID') != 55342: continue
            t = r.fs(e['timestamp']); tot += 1; me = r.near(f'{m}.0', t, 3)
            tk = sum(x.get('amount', 0) + x.get('absorbed', 0) for x in T if x.get('targetID') == m and t - 3 <= r.fs(x['timestamp']) <= t)
            af = sum(x.get('amount', 0) + x.get('absorbed', 0) for x in T if x.get('targetID') == m and t <= r.fs(x['timestamp']) <= t + 8)
            tg = {}
            for x in D:
                q = r.fs(x['timestamp'])
                if t - 3 <= q <= t + 3 and x['type'] == 'damage' and 'x' in x and x.get('resourceActor') == 2: tg[(x['targetID'], x.get('targetInstance', 0))] = (x['x'] / 100, x['y'] / 100)
            ds = sorted(math.dist(me[1:3], v) for v in tg.values()) if me else []
            im = [r.fs(x['timestamp']) - t for x in D if own.get(x.get('sourceID')) == m and act[x['sourceID']]['name'] == 'Mirror Image' and 0 < r.fs(x['timestamp']) - t < 20]
            hp = 100 * me[4] / me[5] if me and me[5] else -1
            fought = [r.fs(x['timestamp']) for x in D if t - 60 < r.fs(x['timestamp']) < t]; gap = t
            for q in reversed(fought):
                if gap - q > 5: break
                gap = q
            H.append((hp, len(tg), ds[0] if ds else None, tk / me[5] * 100 if me and me[5] else None, af / me[5] * 100 if me and me[5] else None, t - gap))
            print(run, pl[m]['spec'], round(t), f"hp {hp:.0f} creatures {len(tg)} nearest {ds[0] if ds else -1:.0f} median {S.median(ds) if ds else -1:.0f} taken before {H[-1][3] or 0:.0f}% after {H[-1][4] or 0:.0f}% first image hit {min(im) if im else -1:.1f} images hits {len(im)} fight age {t-gap:.0f}")
print('presses', tot, 'a minute', round(tot / mins, 2)); q = [h for h in H if h[2] is not None]
print('nearest creature median', S.median(h[2] for h in q), 'max', max(h[2] for h in q), 'no creature struck', len(H) - len(q), 'hp<=70', sum(0 <= h[0] <= 70 for h in H), 'taken>=20% before', sum((h[3] or 0) >= 20 for h in H), 'creatures median', S.median(h[1] for h in H))
