"""ramp.py: what the rows give for a creature over what it did, by the seconds since that creature came into the fight and by the second of the gather; others' loss and healing."""
import collections as C, replay as R
B=[(0,5),(5,10),(10,15),(15,20),(20,30),(30,45),(45,70),(70,120)]
G=C.defaultdict(lambda:C.defaultdict(lambda:[0.0]*6))
for f in R.F:
    if not R.clean(f) or f['d'] is not None and f['d'].get('beside'): continue
    k=R.mult(f['level'])/R.mult(24); end=int(min([d[0] for d in f['deaths']]+[len(f['t_raw'])])); g=('log' if f['src']=='ref' else 'mj' if f['src']=='mj' else 'old')+' '+f['spec'][:5]
    for i in range(end):
        b=next((b for b in B if b[0]<=i<b[1]),None)
        if not b: continue
        v=G[g][b]; v[0]+=sum(R.SEED[l[2]][0]*k for l in f['life'].values() if l[2] in R.SEED and l[0]<=i<=l[1]); v[1]+=sum(R.SEED[l[2]][1]*k for l in f['life'].values() if l[2] in R.SEED and l[0]<=i<=l[1])
        v[2]+=f['t_raw'][i]; v[3]+=f['t_lost'][i]; v[4]+=f['o_raw'][i]; v[5]+=f['o_lost'][i]
print('group | second of the gather: tank raw/rows, lost/rows ; others raw/rows, lost/rows')
for g,v in sorted(G.items()): print(g,'|',' | '.join(f'{b[0]}: {x[2]/max(1,x[0]):.2f} {x[3]/max(1,x[0]):.2f} ; {x[4]/max(1,x[1]):.2f} {x[5]/max(1,x[1]):.2f}' for b,x in sorted(v.items())))
