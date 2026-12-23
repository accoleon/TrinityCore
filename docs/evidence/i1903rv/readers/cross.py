"""cross.py: the gathers the recorded parties took at rest, projected with the curve taught now and by all seconds of the stand: the chances added up, and the gathers whose verdict changes, with the deaths' constants as they are and times f"""
from teach import *
from whole import ents
R=[]
for k in sorted(FT):
    V=list(taught(k)); lv=F['LV'][k]
    for x0,d in FT[k][1]:
        if d['beside'] or not d['route_pulls'] or d['reason']=='forced': continue
        es=[ents(n) for n in sorted({int(u.split('.')[0]) for u in d['route_pulls'].split(',')})]
        if not all(es): continue
        ts=[T(lv,e,pack=i+1) for i,q in enumerate(es) for e in q]; seed=d['d1']/d['damage_mult']; m,a=fitat(V,x0)
        o=project(L,k,d,ts,d['proj_draw_s'],lust=d['lust']); e=dict(d); e['d1']=seed*m; e['aoe_exp']=a; n=project(L,k,e,ts,d['proj_draw_s'],lust=d['lust'])
        R.append((lv,k,round(x0),d['route_pulls'],d['chosen'],d['max_death_chance'],d['proj_death_chance'],o['x'],n['x'],o['kill'],n['kill']))
for lv in(20,24):
    v=[r for r in R if r[0]==lv]; a=sum(H(r[7]) for r in v); b=sum(H(r[8]) for r in v); f=a/b; print('+%d'%lv,len(v),'chances added up %.2f -> %.2f, f %.2f'%(a,b,f))
    for g in(1.,.85):
        c=[r for r in v if 1-math.exp(-(H(r[6])+g*H(r[8])-H(r[7])))>r[5]]; print('   constants x %.2f: past their limit %d'%(g,len(c)),[(r[1],r[2],r[3],'%.2f -> %.2f of %.2f'%(r[6],1-math.exp(-(H(r[6])+g*H(r[8])-H(r[7]))),r[5])) for r in c])
