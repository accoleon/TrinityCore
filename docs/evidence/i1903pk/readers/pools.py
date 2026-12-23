"""Rotten Ground: how many members one pool moves, and how many of them it was not aimed at."""
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()):
    from questions import *
pool=collections.defaultdict(list)
for g,v in HZ.items():
    for t,d,x,y in v:
        if d['what']=='ground' and d.get('spell_id')==1297701 and d['point']:
            k=(party(g),round(d['hazard_x'],1),round(d['hazard_y'],1),t//12000); pool[k].append((t,g,d))
n=len(pool); mem=[len({g for t,g,d in v}) for v in pool.values()]
print('pools that moved somebody %.0f a key, members moved a pool: %s, mean %.2f'%(n/8,dict(sorted(C(mem).items())),sum(mem)/n))
extra=C(); near=0
for k,v in pool.items():
    h=(v[0][2]['hazard_x'],v[0][2]['hazard_y']); t=min(r[0] for r in v)-150
    o=sorted((hyp(T[m].at(t),h),m) for m in PARTIES[k[0]] if T[m].at(t))
    for g in {g for _,g,_ in v}:
        if o and g!=o[0][1]: extra[role(g)]+=1
print('moved though the pool was at another member, a key:',{r:round(c/8,1) for r,c in extra.items()},'sum %.1f'%(sum(extra.values())/8))
