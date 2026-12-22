"""hitvol.py SET...: the tomb volley before each Pulverize that hit a member, with the target orders on tombs; only fights whose nearest dealer stood within 25 yd of the tank at the first tombs."""
from afights import *
for s in sys.argv[1:]:
    for f in fights(s):
        B = {m: g for g, m in f['M'].items()}
        for t, sp, xy, d in f['ecasts']:
            if sp != PULV: continue
            h = [r[1] for r in f['taken'] if r[3] == PULV and t < r[0] < t + 7]
            v = [v for v in f['vol'] if 0 < t - v['land'] < 8]
            if not h or not v: continue
            v = v[-1]; L = v['land']; T = tomb_strikes(f, v, 1e9)
            print(f"{s} {f['s']} +{f['lv']} {f['spawn']} Pulverize {t - L:.1f} s after the tombs of {L:.0f} s, hits {h}; held {({m: round(x) for m, x in v['held'].items()})} yd from the Avatar at the tombs {({m: round(dist(f['pos'](B[m], L), xy)) for m in B})} at the hit {({m: round(dist(f['pos'](B[m], t + 4), d and (d['caster_x'], d['caster_y']))) for m in B})}")
            for u, x in T.items():
                if sum(x[3].values()) > 5e3: print(f"      tomb {x[0]:.1f}-{x[1]:.1f}{' broken' if x[2] else ''} {({m: round(a / 1e3) for m, a in x[3].most_common()})}")
            for sec, m, fe, ty, e in f['ev']:
                if L - .5 < sec < L + 9 and fe == 'controller' and ty == 'order' and e.get('kind') == 'target' and e.get('state') in ('issued', 'refused', 'missed', 'landed'):
                    print(f"         {sec - L:5.1f} {e['bot'][:4]} {e['state']} {KIND.get(e['target_entry'], e['target_entry'])} {e['target_guid']} {e.get('reason')} {e.get('role', '')}")
