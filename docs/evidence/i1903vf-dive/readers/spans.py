"""spans.py FILE.sqlite...: medians a route: the second the last Striker falls and The Hoardmonger's first blow; the lowest health of a member (no tank) in any bleed of a key, median and worst."""
from dives import *
m=lambda v:sorted(v)[len(v)//2] if v else float('nan')
for f in sys.argv[1:]:
    for r in('blood','log-22980036'):
        L=[K for K in keys(f) if K['route']==r]
        if not L: continue
        lo=[min([d['low'] for d in trains(K) if K['members'][d['g']][2]!='tank' and len(d['t'])>1],default=1) for K in L]
        print(pathlib.Path(f).stem,r,len(L),'keys: last Striker dead',f"{m([max(K['gone'].values()) for K in L if K['gone']]):.0f} s, The Hoardmonger",f"{m([K['end'] for K in L if K['boss']]):.0f} s in {sum(K['boss'] for K in L)} keys, lowest health of a key in a bleed: median {m(lo):.0%}, worst {min(lo):.0%}")
lo=[min([d['low'] for d in trains(K) if K['members'][d['g']][2]!='tank' and len(d['t'])>1],default=1) for K in map(log,[r for r in RUNS if r not in('22759760','27702609')]) if K['level']>=20];print('logs +20 to +25: lowest health of a run in a bleed: median',f"{m(lo):.0%}, worst {min(lo):.0%}")
