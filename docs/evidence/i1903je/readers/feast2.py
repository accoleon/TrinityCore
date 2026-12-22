"""feast2.py PKL..: per party: health of each member before the second Feast, lowest in it, Hunger, Effigies alive at each Feast, group cooldown on it, deaths in it; tank's draw: worst 5 s and what it cast"""
import sys; sys.path.insert(0,'rd')
from common import *
for f in sys.argv[1:]:
  for n,P in pickle.load(open(f,'rb')).items():
    F=sorted({round(x[0]) for x in P['taken'] if x[2]==1238725}); st=[t for i,t in enumerate(F) if i==0 or t-F[i-1]>3]
    eff=C.defaultdict(list)
    for x in P['done']:
        if x[4]==EFFIGY: eff[x[5]].append(x[0])
    K={g:(min(v),max(v)) for g,v in eff.items()}
    cd=[(round(t,1),d['spell_name'].split()[0]) for t,m,k,d in P['other'] if k=='controller.order' and d['kind']=='group_cooldown' and d['state']=='fired' and -15<t<66]
    sz=[]; al=[]
    for s in st:
        v=[x[3]+x[4] for x in P['taken'] if x[2]==1238725 and s-1<=x[0]<=s+6 and x[1]!='tank']; sz.append(round(med(v)/1e3) if v else 0)
        al.append(sum(1 for a,b in K.values() if a<s and b>s+0.5))
    low={m[:3]:min([100*x[11]/x[8] for x in P['taken'] if x[1]==m and len(st)>1 and st[1]-1<=x[0]<=st[1]+6 and x[8]] or [100]) for m in ORDER} if len(st)>1 else {}
    print(n,'Feasts',st,'tick k',sz,'Effigies hit through them',al,'cds',cd,'lowest in 2nd',{m:round(v) for m,v in low.items()},'dead',[(round(t),m[:3]) for t,m,_ in P.get('deaths',[]) if t<90][:3])
