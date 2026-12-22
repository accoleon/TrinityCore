"""band_replay.py WORKDIR : the Elemental Shaman's stand moves a party without an inner band does not make: the inside_band rows, the cast time their cancels lost, and the
idle seconds between the move and the next cast."""
import collections as C,json,sys
from table import O,idle
A=C.defaultdict(lambda:[0,0,0.,0.,0.])
for x in O:
    if x['spec']!='Elemental': continue
    a=A[x['boss']]; a[4]+=x['alive'][0][1]; g=idle(x['casts'],x['alive']); end=-1
    for t,k,p,px,py in x['ev']:
        if '"inside_band"' in p and '"dps_spot"' in p:
            a[0]+=1; nx=min([c[0] for c in x['casts'] if c[0]>t+.2] or [t]); lo=max(t,end); end=max(end,nx)
            a[3]+=sum(max(0,min(b,nx)-max(s,lo)) for s,b in g)
        if '"boss_band"' in p: a[1]+=1; a[2]+=json.loads(p).get('left_ms',0)/1000
for b,a in A.items(): print(b,f"{a[4]:.0f} s: {a[0]} inside_band moves, {a[1]} casts cancelled with {a[2]:.0f} s left, {a[3]:.0f} s idle from the move to the next cast ({100*a[3]/a[4]:.1f} per 100 s)")
