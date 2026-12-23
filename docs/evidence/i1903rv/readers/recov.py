"""recov.py: each stretch in which the next pull is not asked for 'recovery' at +24: when, how long, creatures and members alive in it, who died before"""
import json,sqlite3
from gap import S,deadset,wipes
from hold import al
for tag in('rg','qz'):
    db=sqlite3.connect(f'file:{tag}.sqlite?immutable=1',uri=True)
    for k in sorted(k for k in S if k[:2]==tag and S[k].s['lv']==24):
        s=S[k]; D=deadset(s); W=wipes(s,D); L=[]; cur=None
        for t,p in db.execute("select t,payload from event where run_id=2 and feature='pull' and type='leftover' and t between ? and ? order by t",(s.s['start'],s.s['start']+3700000)):
            p=json.loads(p)
            if p.get('instance_id')!=s.s['inst']: continue
            x=int((t-s.s['start'])/1000)
            if cur: L.append((cur,x)); cur=None
            if p.get('why')=='recovery': cur=x
        o=[]
        for a,b in L:
            v=[i for i in range(a,min(b,s.n)) if al[k][i] and al[k][i]<=5 and not s.inboss[i] and not any(x<=i<y for x,y in W)]
            if len(v)>4: o.append((a,b-a,'few-alive s',len(v),'n',[al[k][i] for i in v][::max(1,len(v)//5)][:6],'dead',sorted({q[:2] for i in v for q in D[i]}),'dead s',sum(1 for i in v if D[i])))
        print(k,'wipes',[(a,b) for a,b in W],*o,sep='\n    ')
