"""Each party put at the Sentinel of Winter, from `atboss` to the end of its first pull: result, deaths with their last hits, Raging Squall impact
(1235635) and touch (1235641) hits, Frozen Tempest outside hits (1297749) a storm, Glacial Torment (1235549), Winter's Shroud (1235829), `encounter.wanderer` rows, and each
member's seconds without a damage row in gaps over 3 s. usage: sentinel.py WAVE.pkl [SUFFIX...]  (WAVE.pkl: i1903gy/ex.py)"""
import pickle, sys, collections as C
P = pickle.load(open(sys.argv[1], 'rb'))
for s in sys.argv[2:] or sorted(P):
    q = P[s]; R = q['rows']; M = q['members']
    o = next((t for t, g, k, x, y, d in R if k == 'stage.atboss'), None)
    if o is None:
        print(s, 'no atboss'); continue
    sp = next((t for t, g, k, x, y, d in R if t >= o and k in ('damage.done', 'damage.white') and d.get('target') == 'Sentinel of Winter'), None)
    if sp is None:
        print(s, 'no pull'); continue
    # the pull ends at the last damage row on the boss before a 20 s silence
    hits = [t for t, g, k, x, y, d in R if t >= sp and k in ('damage.done', 'damage.white') and d.get('target') == 'Sentinel of Winter']
    end = sp
    for t in hits:
        if t - end > 20: break
        end = t
    W = [(t, g, k, x, y, d) for t, g, k, x, y, d in R if o <= t <= end + 6]
    taken = sum((d.get('amount') or 0) for t, g, k, x, y, d in W if k in ('damage.done', 'damage.white') and d.get('target') == 'Sentinel of Winter')
    deaths = [(t, g) for t, g, k, x, y, d in W if k == 'death.died' and g in M]
    n = C.Counter(); who = C.Counter(); storms = []
    for t, g, k, x, y, d in W:
        if k == 'damage.taken' and d.get('spell') in (1235635, 1235641, 1297749, 1235549, 1235829):
            n[d['spell']] += 1; who[d['spell'], M.get(g)] += 1
            if d['spell'] == 1297749 and (not storms or t - storms[-1] > 30): storms.append(t)
    print(f"== {s}: pulled {sp-o:.0f} s after atboss, pull {end-sp:.0f} s, damage on the boss {taken/1e6:.1f}M, dead {len(deaths)}")
    for t, g in deaths:
        h = [f"{u-t:+.1f} {d.get('source')} {d.get('spell_name') or d.get('spell') or 'melee'} {(d.get('damage') or 0)//1000}k"
             for u, gg, k, x, y, d in W if gg == g and k == 'damage.taken' and t - 4 <= u <= t + 0.2]
        print(f"   died {t-sp:+.0f} s {M[g]}: " + '; '.join(h[-4:]))
    for sid, name in ((1235635, 'squall impact'), (1235641, 'squall touch'), (1297749, 'tempest outside'), (1235549, 'Glacial Torment dot'), (1235829, "Winter's Shroud")):
        print(f"   {name} {n[sid]} " + str({v: c for (k, v), c in who.items() if k == sid}))
    w = C.Counter((M.get(g), d.get('why'), d.get('way')) for t, g, k, x, y, d in W if k == 'encounter.wanderer' and t >= sp)
    print('   wanderer rows', sum(w.values()), dict(w))
    ww = C.Counter(M.get(g) for t, g, k, x, y, d in W if k == 'spacing.posture' and d.get('what') == 'wander_wait' and t >= sp)
    print('   melee chase wander_wait rows', dict(ww))
    idle = {}
    for g, v in M.items():
        dead = next((t for t, gg in deaths if gg == g), end)
        ts = sorted(t for t, gg, k, x, y, d in W if gg == g and k in ('damage.done', 'damage.white') and sp <= t <= dead)
        pts = [sp] + ts + [min(dead, end)]
        idle[v] = '%.0f/%.0f' % (sum(b - a for a, b in zip(pts, pts[1:]) if b - a > 3), max(0, min(dead, end) - sp))
    print('   seconds in gaps without damage / seconds alive in the pull', idle)
