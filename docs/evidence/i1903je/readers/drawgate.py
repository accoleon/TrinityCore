"""drawgate.py DB,RUN,PKL..: the healer's projection of the tank from chain begin to +0.5 s: the moments the draw rows' limits hold, by phase (1 draw, 2 walk back)"""
import sys; sys.path.insert(0,'rd')
from common import *
tot=C.Counter()
for a in sys.argv[1:]:
    db,run,pk=a.split(','); c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    for n,P in pickle.load(open(pk,'rb')).items():
        T=P['T']; g=P['guid']['tank']
        rg=[t for t,m,k,d in P['other'] if k=='pull.chain' and d.get('chain')==12 and d['result']=='regroup']; rg=rg[-1] if rg else 0
        R=[]
        for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='heal' and type='projection' and t between ? and ? order by t",(int(run),P['guid']['healer'],T-26000,T+300)):
            d=json.loads(p)
            if d.get('member_guid')==g: R.append(((t-T)/1000,round(d['now_pct']),round(d['projected_pct'])))
        inf=[x for x in R if x[1]<=65 and x[2]<=50]; wall=[x for x in R if x[1]<=60 and x[2]<=25]
        f=lambda L:[(round(s,1),h,p,1 if s<rg else 2) for s,h,p in L][:4]
        for k,L in(('Infusion',inf),('wall',wall)):
            if L: tot[k,'phase 1' if L[0][0]<rg else 'phase 2']+=1
            else: tot[k,'never']+=1
        print(n,'samples',len(R),'regroup',round(rg,1),'Infusion',f(inf),'wall',f(wall))
print(dict(tot))
