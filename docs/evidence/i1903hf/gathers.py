"""The staged first gathers: hb's table (i1903hb/cmp.py) on one wave's pickle (i1903gy/ex.py), then each party's creatures chosen and met, the
seconds from the key's start to the turn back and the stand, the tank's health lost by source, the members at the stand, the tagger's rows and
what was left behind. usage: gathers.py WAVE.pkl [NAME]"""
import sys, os, math, pickle, runpy, collections as C
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(here, '../i1903gy'))
import g
P = pickle.load(open(sys.argv[1], 'rb')); name = sys.argv[2] if len(sys.argv) > 2 else 'hf'
def parties():
    for s, p in sorted(P.items()): yield name, s, p
g.parties = parties
runpy.run_path(os.path.join(here, '../i1903hb/cmp.py'))
for q in g.gathers(1):
    R = q['R']; tk = q['tank']; M = q['p']['members']
    b = [t for t, gg, k, x, y, d in R if k == 'pull.chain' and d['result'] == 'begin' and t >= q['t0'] - 1][0]
    W = [(t, gg, k, x, y, d) for t, gg, k, x, y, d in R if b - 1 <= t < b + 90]
    row = lambda n: next(((t, d) for t, gg, k, x, y, d in W if k == 'pull.chain' and d['result'] == n), (None, {}))
    reg, st = row('regroup')[0], row('stand')[0]
    pack = row('begin')[1].get('pack')
    end = (st or b + 45) + 30
    first = {}
    for t, gg, k, x, y, d in R:
        u = d.get('target_guid') if k == 'damage.done' else d.get('source_guid') if k == 'damage.taken' else None
        if u and str(u).startswith('Creature') and b - 1 <= t <= end: first.setdefault(u, t)
    print(f"== {q['party']}: chosen {q['dec'].get('chosen', q['dec'].get('creatures'))} pack {pack}, met by stand+30 s {len(first)}; key start -> turn back {reg and round(reg, 1)} s, stand {st and round(st, 1)} s")
    for label, a, e in (('draw', b, reg), ('5 s after', reg, reg and reg + 5)):
        if not a: continue
        h = [d for t, gg, k, x, y, d in W if gg == tk and k == 'damage.taken' and a <= t < e]
        f = C.Counter(); n = C.Counter()
        for d in h:
            key = ('swing %s' % ('front' if d.get('front') else 'behind')) if d.get('kind') == 'melee' else ('stagger' if d.get('spell') == 124255 else str(d.get('spell_name') or d.get('spell')))
            f[key] += 100 * d['health_removed'] / d['max_hp']; n[key] += 1
        print(f"   tank lost, {label} ({e - a:.1f} s): " + ', '.join(f"{k} {v:.0f}% ({n[k]})" for k, v in f.most_common(5)))
    sp = row('stand_plan')[1]
    if sp:
        s = (sp['x'], sp['y'])
        arr = next((t for t, gg, k, x, y, d in W if gg == tk and x and reg and t >= reg - 1 and math.dist((x, y), s) <= 12), None)
        at = {M[m]: next((t for t, gg, k, x, y, d in W if gg == m and x and t >= b + 6 and math.dist((x, y), s) <= 12), None) for m in M if m != tk}
        print('   members within 12 yd of the stand, s before the puller:', {v: (arr and t and round(arr - t, 1)) for v, t in at.items()}, 'stand_clear',
              row('stand_clear')[0] and round(row('stand_clear')[0] - b, 1), 'tags', sp.get('tags'))
    tags = [(round(t - b, 1), d['result'], str(d.get('spawn_id'))[-3:], M.get(gg)) for t, gg, k, x, y, d in W if k == 'pull.chain' and d['result'] in ('tag', 'tagged', 'tag_skip')]
    print('   tagger rows:', tags or 'none')
    left = [(d.get('result'), d.get('spawn_id'), d.get('name')) for t, gg, k, x, y, d in W if k == 'pull.chain' and d['result'] in ('skip', 'defer', 'left', 'dropped')]
    print('   left/skip rows:', left or 'none')
    print('   deaths to stand+30:', [(round(t - b, 1), M[gg]) for t, gg, k, x, y, d in R if k == 'death.died' and gg in M and b <= t <= end])
