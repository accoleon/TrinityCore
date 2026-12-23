"""every recorded question about pull 33 (and 27, 28, 23, 15) beside a fight that the projection refused, with the fight's creatures at the health they had: whole, tank, each apart, added"""
from plib import *
import sys
H=float(sys.argv[1]) if len(sys.argv)>1 else 0
L=lib(None,'tree')
SX=dict(SEED)
if len(sys.argv)>2: SX[250478]=(104463,480000,1e9)
dc=lambda r:r['tank']+r['oth']
CH=lambda d:1-math.exp(-d) if d<1e9 else 1.
for P in Q:
    s,lv=P['s'],P['lv']; ser,ent,dead=F['DM'][s]; last=None
    for e in P['ev']:
        d=e[4]
        if not(e[2]=='pull' and e[3]=='leftover' and d.get('result')=='refused'): continue
        m=re.findall(r'(\d+):projection',d.get('why') or '')
        if not m or last==(m[0],int(e[0])//8): continue
        last=(m[0],int(e[0])//8); t=e[0]; n=int(m[0]); M=dict([x for x in F['DEC'][s] if x[0]<=t][-1][1]); M['party_heal']=max(M['party_heal'],H*F['MH'][s,'Holy'])
        fight=[]
        for g,v in ser.items():
            en=ent[g]
            if en not in SEED or v[0][0]>t or v[-1][0]<t: continue
            left=sum(a for x,a in v if x>t) if g in dead else hp(en,lv)-sum(a for x,a in v if x<=t)
            fight.append((en,max(1e5,left)))
        f=[T(lv,en,0.,1.,h,99,SX) for en,h in fight]; walk=max(0,(d['beside_yd']-30)/8)
        nx=[T(lv,ENT[x],walk,0.,None,1,SX) for x in ROUTE['blood'][n] if x in ENT]; al=[T(lv,ENT[x],0.,0.,None,1,SX) for x in ROUTE['blood'][n] if x in ENT]
        b=0.; j=project(L,s,M,f+nx,walk+4,burst=b); r=project(L,s,M,f,0.,burst=b) if f else dict(tank=0,oth=0,kill=0); a=project(L,s,M,al,4.,burst=b)
        ad=max(0,dc(j)-dc(r)-dc(a)) if dc(r)+dc(a)<1e9 else 9e9
        print(s,lv,round(t),f"pull {n} beside {len(f)} (recorded {d['beside']}, kill {d['proj_kill_s']:.0f} surv {d['proj_survival_s']:.0f}) low {d['lowest_hp_pct']:.0f} | whole {CH(dc(j)):.2f} tank {CH(j['tank']):.2f} kill {j['kill']:.0f} surv {j['surv']:.0f} | rest {CH(dc(r)):.2f} {r['kill']:.0f}s | alone {CH(dc(a)):.2f} {a['kill']:.0f}s | added {CH(ad):.2f}")
