"""The references while a Spirit of Hunger lives: per Spirit its life, each Effigy's life and casts, whom each player's single-target casts name,
every leave of the Spirit with what stood beside it, and the major cooldowns against the stand. spirit_ref.py refs.pkl"""
import pickle, sys, collections as C, statistics as st
from prio_ref import ST, hp_at, alive
R = pickle.load(open(sys.argv[1], 'rb'))
CD = {'Avatar', 'Bladestorm', 'Colossus Smash', 'Adrenaline Rush', 'Killing Spree', "Tiger's Fury", 'Incarnation: Avatar of Ashamane', 'Berserk', 'Frantic Frenzy', 'Bloodlust', 'Heroism', 'Time Warp', 'Primal Rage',
      'Shadow Blades', 'Shadow Dance', 'Symbols of Death', 'Metamorphosis', 'Eye Beam', 'The Hunt', 'Ascendance', 'Stormkeeper', 'Icy Veins', 'Frozen Orb', 'Pillar of Frost', 'Empower Rune Weapon',
      'Potion of Recklessness', 'Liquid Luster', 'Invoke Niuzao, the Black Ox', "Frostwyrm's Fury", 'Recklessness', 'Secret Technique'}
why = C.Counter(); dwell = C.defaultdict(list); eff = []; first = []
for x, r in R.items():
    cr = r['creatures']; sp = sorted((k for k, c in cr.items() if c['entry'] == 245855), key=lambda k: cr[k]['first'])
    print('==', x, '+%d' % r['level'])
    for n, S in enumerate(sp):
        c = cr[S]; a, b = c['first'], c['dead'] or c['last']
        g = min(r['gathers'], key=lambda g: abs(g['stand'] - a)); stand = g['stand']
        L = [k for k, z in cr.items() if alive(z, a + 3)]
        taken = C.Counter(); allt = C.Counter()
        for t, p, ab, k, am, ao, h in r['damage']:
            if a <= t <= b: allt[k] += am
        print(' Spirit %d first hit %.1f (gather contact %.1f stand %.1f, %d creatures) lives %.1f; share of the party damage %.0f%%; others alive at 3 s: %d' %
              (n + 1, a, g['contact'], stand, g['creatures'], b - a, 100 * allt[S] / sum(allt.values()), len(L) - 1))
        for k in sorted((k for k, z in cr.items() if z['entry'] == 245567 and a <= z['first'] <= b), key=lambda k: cr[k]['first']):
            e = cr[k]; beg = [t for t, y, _, s, ab, _ in r['enemy'] if s == k and ab == 1238801 and y == 'begincast']; fin = [t for t, y, _, s, ab, _ in r['enemy'] if s == k and ab == 1238801 and y == 'cast']
            ki = [t for t, _, _, s, ex in r['kicks'] if s == k and ex == 1238801]
            tot = C.Counter(); 
            for t, p, ab, kk, am, ao, h in r['damage']:
                if kk == k: tot[r['players'][p]['spec'].split('-')[-1]] += am
            life = (e['dead'] or e['last']) - e['first']; eff.append((life, len(beg), len(fin), len(ki), e['max'] / 1e6, r['level']))
            stc = C.Counter(r['players'][p]['spec'].split('-')[-1] for t, p, _, nm, kk, *_ in r['casts'] if kk == k and nm in ST.get(r['players'][p]['spec'].split('-')[-1], ()))
            print('   Effigy at +%.1f lives %.1f, begins %s, finishes %s, kicked %s, single-target casts on it %s' % (e['first'] - a, life, ['%.1f' % (t - e['first']) for t in beg], ['%.1f' % (t - e['first']) for t in fin], ['%.1f' % (t - e['first']) for t in ki], dict(stc)))
        for p, i in r['players'].items():
            s = i['spec'].split('-')[-1]
            if s not in ST: continue
            q = [(t, k, nm, cx, cy) for t, pp, _, nm, k, cx, cy in r['casts'] if pp == p and a <= t <= b and nm in ST[s] and k]
            cur = None; since = a; line = []
            for t, k, nm, cx, cy in q:
                if k != cur:
                    if cur == S or (cur is None and k != S):
                        near = {z for z in cr if alive(cr[z], t) and ((hp_at(cr[z], t)[2] - cx) ** 2 + (hp_at(cr[z], t)[3] - cy) ** 2) ** .5 <= 9}
                        h = hp_at(cr[S], t); d = ((h[2] - cx) ** 2 + (h[3] - cy) ** 2) ** .5
                        e = cr.get(k, {})
                        reason = 'fresh Effigy' if e.get('entry') == 245567 else 'Spirit %s yd away' % ('over 9' if d > 9 else 'within 9') + (', to one with less health' if hp_at(e, t)[1] < h[1] else ', to one with more')
                        why[reason] += 1
                    if cur is not None: dwell[s, 'Spirit' if cur == S else 'Effigy' if cr[cur]['entry'] == 245567 else 'other'].append(t - since)
                    cur, since = k, t; line.append('%.0f %s' % (t - a, 'Spirit' if k == S else cr[k]['name'][:14] if k in cr else k))
            first.append((s, next((t - a for t, k, *_ in q if k == S), None)))
            cds = ['%.1f %s' % (t - stand, nm) for t, pp, _, nm, *_ in r['casts'] if pp == p and nm in CD and stand - 12 <= t <= stand + 25]
            print('   %-10s %s' % (s, ' | '.join(line)[:330])); print('       cooldowns from the stand:', ', '.join(cds)[:300])
print('what ended a hold of the Spirit, or came before the first:', why.most_common())
for k, v in sorted(dwell.items()): print('  hold', k, 'n %d median %.1f s' % (len(v), st.median(v)))
print('Effigies', len(eff), 'life median %.1f (%.1f-%.1f)' % (st.median(e[0] for e in eff), min(e[0] for e in eff), max(e[0] for e in eff)), 'finished casts', C.Counter(e[2] for e in eff), 'kicked', sum(e[3] for e in eff))
f = [t for s, t in first if t is not None]; print('first single-target cast on the Spirit after its first hit: median %.1f, %d of %d players' % (st.median(f), len(f), len(first)))
