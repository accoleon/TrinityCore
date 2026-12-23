"""beast.py: per Nalorakk pull: every Bonded Beasttamer 245145 that hit a member in it: first/last damage on it, damage by member before and in the fight, its shots' health on the tank, distance to the tank and boss, who targeted it"""
from lib import *
import math
for s,k in KEYS:
    P=load(s,k); B=[x for x in P['enc'] if x[0]=='Nalorakk']
    for nm,a,b,res,h,i in B:
        b=b or 3060; sh=C.defaultdict(list); dm=C.defaultdict(list)
        for e in P['ev']:
            d=e[4]
            if e[2]=='damage' and e[3]=='taken' and d.get('source_entry')==245145 and a-60<=e[0]<=b: sh[d.get('source_guid')].append((e[0]-a,P['mem'][e[1]],d.get('health_removed',0)/max(1,d.get('max_hp',1))))
            if e[2]=='damage' and e[3]=='done' and d.get('target_entry')==245145 and a-90<=e[0]<=b: dm[d['target_guid']].append((e[0]-a,P['mem'].get(e[1],'?'),d['amount'],d.get('killed')))
        ins=[x for v in sh.values() for x in v if x[0]>0]
        if not ins and not any(x[0]>0 for v in dm.values() for x in v): print(s,k,P['lv'],round(a),res,'no Beasttamer in the fight'); continue
        t=C.Counter()
        for x in ins: t[x[1]]+=x[2]
        print(s,k,P['lv'],round(a),round(b-a),res,'shots in the fight',len(ins),'last',round(max((x[0] for x in ins),default=0)),{q:round(v,2) for q,v in t.items()})
        for g,v in dm.items():
            pre=sum(x[2] for x in v if x[0]<0); inn=C.Counter()
            for x in v:
                if x[0]>=0: inn[x[1][:4]]+=x[2]/1e6
            print('    ',str(g)[-6:],'first %.0f last %.0f'%(v[0][0],v[-1][0]),'killed' if any(x[3] for x in v) else 'alive','before %.1fM'%(pre/1e6),{q:round(z,1) for q,z in inn.items()},'by 20 s',[round(sum(x[2] for x in v if q<=x[0]<q+20)/1e6,1) for q in range(0,120,20)])
