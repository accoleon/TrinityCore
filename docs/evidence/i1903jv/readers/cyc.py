# per pull: hits of each bellow (first hit) and Supplies volley window: time, health before, lowest health in the 10 s after, member with it, healer mana, cooldown auras standing
from lib import *
import sys
DEFN={97463:'Rally',325174:'SLT',108271:'Astral',22812:'Bark',61336:'SI',5487:'Bear',118038:'DbtS',1966:'Feint',31224:'Cloak',5277:'Evas',120954:'FBrew',115203:'FBrew',243435:'FBrew',122278:'Damp',122783:'DiffM',114052:'Asc',132404:'SBlk',184364:'ER',202168:'IV',190456:'IgnP',386208:'DStance',197690:'DStance',23920:'SReflect'}
dbs=sys.argv[1:] or ['r10.sqlite','r11.sqlite']
for db in dbs:
    print('=====',db)
    for c,R,i,a,b,res,nm,k0 in pulls(db):
        s=next(iter(nm.values()))[0][-2:]; by={n[0]:g for g,n in nm.items()}; sh={g:n[0][:4] for g,n in nm.items()}
        T=list(ev(c,R,nm,a-1000,b+500,"feature='damage' and type='taken'")); H=list(ev(c,R,nm,a-1000,b+500,"feature='heal' and type='done'"))
        C=list(ev(c,R,nm,a-1000,b+500,"feature='rotation' and type='cast_verified'"))
        A=list(ev(c,R,nm,a-60000,b+500,"feature='metrics' and type='aura'"))
        hp={g:[] for g in nm}
        for t,g,ty,d in T:
            if d.get('max_hp'): hp[g].append((t,100*d['hp']/d['max_hp'],d['max_hp']))
        for t,g,ty,d in H:
            if d['target'] in by and d.get('target_max_hp'): hp[by[d['target']]].append((t,d['target_hp_pct'],d['target_max_hp']))
        for g in hp: hp[g].sort(key=lambda x:x[0])
        dead=[(round((t-a)/1000,1),sh[g],d['spell']) for t,g,ty,d in T if d.get('killed')]
        print(f'--- {s} {res} {(b-a)/1000:.0f} s deaths {dead}')
        def up(g,t):
            o={}
            for u,h,ty,d in A:
                if h!=g or u>t: continue
                if d['spell'] in DEFN: o[d['spell']]=d['what']!='remove'
            return [DEFN[k] for k,v in o.items() if v]
        for sp,lab,gap in((1234681,'Rav',15),(1235125,'Hea',15),(1234734,'Sup',15)):
            st=[]
            for t,g,ty,d in T:
                if d['spell']==sp and (not st or t-st[-1]>gap*1000): st.append(t)
            for t in st:
                o=[]
                for g in nm:
                    pre=[x for x in hp[g] if x[0]<t]; post=[x for x in hp[g] if t<=x[0]<=t+10500]
                    if not pre or not post: o.append(f'{sh[g]} -'); continue
                    n=sum(1 for u,h,ty,d in T if h==g and d['spell']==sp and t<=u<=t+10500) if sp==1234734 else 0
                    o.append(f"{sh[g]} {pre[-1][1]:3.0f}>{min(x[1] for x in post):3.0f} {'x%d'%n if n else ''}{'+'.join(up(g,t))}")
                print(f'  {lab} {(t-a)/1000:5.1f} | '+' | '.join(o))
