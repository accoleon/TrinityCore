"""Whom the references' single-target casts name, in every gather: a creature's rank among the living ones when it is chosen.
prio_ref.py refs.pkl"""
import pickle, sys, bisect, collections as C, statistics as st
ST = {'Arms': {'Execute', 'Mortal Strike', 'Overpower', 'Slam', 'Heroic Strike'}, 'Feral': {'Ferocious Bite', 'Ravage', 'Shred'},
      'Outlaw': {'Between the Eyes', 'Dispatch', 'Sinister Strike', 'Pistol Shot', 'Coup de Grace', 'Ambush'}, 'Brewmaster': {'Tiger Palm', 'Blackout Kick'},
      'Subtlety': {'Eviscerate', 'Coup de Grace', 'Backstab', 'Shadowstrike', 'Gloomblade', 'Rupture'}, 'Havoc': {'Chaos Strike', 'Annihilation', "Demon's Bite", 'Felblade'},
      'Guardian': {'Mangle', 'Raze', 'Maul'}, 'Blood': {'Heart Strike', 'Marrowrend', 'Death Strike'}, 'Elemental': {'Lava Burst', 'Elemental Blast', 'Earth Shock'},
      'Frost': {'Obliterate', 'Frost Strike', 'Ice Lance', 'Flurry', 'Glacial Spike', 'Howling Blast'}}
PH = {}
def hp_at(c, t):
    i = bisect.bisect_right(c['hp'], (t, 1e18)) - 1
    return c['hp'][max(i, 0)] if c['hp'] else (t, 0, 0, 0)
def alive(c, t): return c['first'] <= t + .3 and t <= (c['dead'] or c['last'] + 1)
def windows(r):
    out = []
    for g in r['gathers']:
        a = g['contact']; cs = [k for k, c in r['creatures'].items() if a - 1 <= c['first'] <= g['last_contact'] + 1 and not hp_boss(c)]
        if not cs: continue
        b = max(r['creatures'][k]['dead'] or r['creatures'][k]['last'] for k in cs)
        out.append((a, min(b, a + 120), len(cs)))
    return out
BOSS = {241812, 243022, 243024, 242857, 241811}
def hp_boss(c): return c['max'] > 9e7
if __name__ == '__main__':
    R = pickle.load(open(sys.argv[1], 'rb'))
    tab = C.defaultdict(C.Counter); byent = C.defaultdict(C.Counter); share = []
    for x, r in R.items():
        for a, b, n in windows(r):
            byT = C.defaultdict(lambda: C.defaultdict(C.Counter))
            for t, p, _, nm, k, cx, cy in r['casts']:
                s = r['players'][p]['spec'].split('-')[-1]
                if not a <= t <= b or k is None or nm not in ST.get(s, ()): continue
                liv = {q: hp_at(c, t) for q, c in r['creatures'].items() if alive(c, t)}
                if k not in liv or len(liv) < 4: continue
                near = {q for q, h in liv.items() if ((h[2] - cx) ** 2 + (h[3] - cy) ** 2) ** .5 <= 9} | {k}
                if len(near) < 3: continue
                mx = {q: r['creatures'][q]['max'] for q in near}; hp = {q: liv[q][1] for q in near}
                tab[s]['n'] += 1
                tab[s]['most max health'] += mx[k] >= max(mx.values()) * .999
                tab[s]['most health now'] += hp[k] >= max(hp.values()) * .97
                tab[s]['least health now'] += hp[k] <= min(hp.values()) * 1.03
                tab[s]['n4'] += len(near) >= 4
                sp = [q for q in near if r['creatures'][q]['entry'] == 245855]; ef = [q for q in near if r['creatures'][q]['entry'] == 245567]
                if sp: tab[s]['spirit near'] += 1; tab[s]['on spirit'] += k in sp
                if sp and ef: tab[s]['both near'] += 1; tab[s]['both: spirit'] += k in sp; tab[s]['both: effigy'] += k in ef
                byT[int((t - a) / 3)][k][p] += 1
                byent[bool(sp)][r['creatures'][k]['name'], round(mx[k] / 1e6)] += 1
            for w, q in byT.items():
                P = C.defaultdict(C.Counter)
                for k, c in q.items():
                    for p, z in c.items(): P[p][k] += z
                if len(P) >= 2:
                    top = C.Counter(c.most_common(1)[0][0] for c in P.values()); share.append((top.most_common(1)[0][1], len(P)))
    for s, c in sorted(tab.items()):
        print('%-11s casts %4d' % (s, c['n']), {k: '%.0f%%' % (100 * c[k] / c['n']) for k in ('most max health', 'most health now', 'least health now')},
              'Spirit near %d: on it %.0f%%' % (c['spirit near'], 100 * c['on spirit'] / max(1, c['spirit near'])),
              'Spirit and Effigy near %d: Spirit %.0f%% Effigy %.0f%%' % (c['both near'], 100 * c['both: spirit'] / max(1, c['both near']), 100 * c['both: effigy'] / max(1, c['both near'])))
    print('3 s windows with two or more players casting: all but none on one target', C.Counter('%d of %d' % s for s in share).most_common())
    for b in (True, False): print('Spirit near' if b else 'no Spirit near', byent[b].most_common(16))
