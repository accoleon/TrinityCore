"""first.py PKL.. - melee swings on members other than the tank, before The Hoardmonger's pull: landed a party minute, by creature and by member's class, share of the total swings"""
import collections as C, pickle, sys
HOARD = {241812, 248710, 261050}; TANKS = {10, 6}; MISSED = ('dodge', 'parry', 'miss', 'immune', 'evade', 'deflect')
SPEC = {1: 'Arms', 2: 'Holy', 4: 'Rogue', 6: 'Blood', 7: 'Shaman', 10: 'Brew', 11: 'Feral'}
def window(r):
    d = r['ev'].get('done', [])
    if not d: return 0, 0
    t0 = d[0][0]; b = min([x[0] for x in d if x[3] in HOARD], default=1e9)
    # without the boss the window ends with the tank's last strike: the tank is logged out first when a wave is ended
    return t0, min(b, max([x[0] for x in d if r['cls'].get(x[1]) in TANKS], default=d[-1][0]))
def waves(f, skip='defgjl'):
    R = pickle.load(open(f, 'rb'))
    for tag in sorted({r['tag'] for r in R}): yield tag, [r for r in R if r['tag'] == tag and not (tag.startswith('kp') and r['party'][0] in skip)]
def main():
    for f in sys.argv[1:]:
        for tag, R in waves(f):
            sec = land = avoid = tk = 0; by = C.Counter(); dmg = C.Counter(); who = C.Counter()
            for r in R:
                t0, t1 = window(r); sec += t1 - t0
                for x in r['ev'].get('taken', []):
                    if x[4] or x[5] != 'melee' or not t0 <= x[0] <= t1 or not x[2].startswith('Creature'): continue
                    ok = x[6] not in MISSED; k = r['cls'].get(x[1], 0)
                    if k in TANKS: tk += ok; continue
                    if ok: land += 1; by[x[3]] += 1; dmg[x[3]] += x[7]; who[SPEC.get(k, k)] += 1
                    else: avoid += 1
            print(f'{tag} parties {len(R)} minutes {sec/60:.0f}: landed on others {land} ({land/sec*60:.2f} a minute), avoided {avoid}, on the tank {tk} ({tk/sec*60:.1f}); by {who.most_common()}'); print('   ', [(e, n, round(dmg[e]/1e6, 1)) for e, n in by.most_common(12)])
if __name__ == '__main__': main()
