"""gate20.py: the gathers the recorded parties took whose projected chance passes their limit with the curve all seconds teach: packs, creatures, chance recorded and now"""
from teach import *
from whole import ents
for k in sorted(FT):
    V=list(taught(k)); lv=F['LV'][k]
    for x0,d in FT[k][1]:
        if d['beside'] or not d['route_pulls'] or d['reason']=='forced': continue
        nums=sorted({int(u.split('.')[0]) for u in d['route_pulls'].split(',')}); es=[ents(n) for n in nums]
        if not all(es): continue
        ts=[T(lv,e,pack=i+1) for i,q in enumerate(es) for e in q]; m,a=fitat(V,x0); e=dict(d); e['d1']=d['d1']/d['damage_mult']*m; e['aoe_exp']=a
        o=project(L,k,d,ts,d['proj_draw_s'],lust=d['lust']); n=project(L,k,e,ts,d['proj_draw_s'],lust=d['lust']); x=1-math.exp(-(H(d['proj_death_chance'])+H(n['x'])-H(o['x'])))
        if x<=d['max_death_chance']: continue
        print('+%d'%lv,k,round(x0),nums,len(ts),'recorded %.3f now %.3f limit %.2f'%(d['proj_death_chance'],x,d['max_death_chance']))
