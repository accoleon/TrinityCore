# Each Elixir of Determination shield that took damage: what it absorbed beside the last Purifying Brew's clear and the 10 s sum: python3 elixir.py NAME ...
import sys,json,statistics as S
from aut import keys
for db in sys.argv[1:]:
    R=[]
    for d,inst,st,ru,g,M,k in keys(db):
        e=(k or st+130000)
        cl=[(t,json.loads(p)['amount']) for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type='stagger_cleared' and payload like '%:119582,%' and t between ? and ? order by t",(ru,g,st,e))]
        W=[]
        for t,x,m in d.execute('select t,absorbs,health_removed from damage_taken where run_id=? and guid=? and t between ? and ? order by t',(ru,g,st,e)):
            for q in (x or '').split(','):
                if q and q.split(':')[0]=='455179':
                    a=int(q.split(':')[1])
                    if W and t-W[-1][0]<15000: W[-1][1]+=a; W[-1][2]=t; W[-1][3]=m or 0
                    else: W.append([t,a,t,m or 0])
        mx=d.execute('select max_hp from member_sample where run_id=? and guid=? limit 1',(ru,g)).fetchone()[0]
        for t,a,u,rest in W:
            p=[x for x in cl if x[0]<=t]
            last=p[-1][1] if p else 0; ten=sum(x[1] for x in p if t-x[0]<=10000)
            R.append(a); print(db,inst,f'{(t-st)/1e3:6.1f} s absorbed {a/1e3:5.0f}k ({100*a/mx:3.0f}% of maximum health) spent {"yes" if rest>0 else "no "}, last clear {last/1e3:5.0f}k {((t-p[-1][0])/1e3 if p else 0):4.1f} s before: ratio {a/last if last else 0:.2f}; 10 s sum {ten/1e3:5.0f}k')
    print(db,'shields',len(R),'median k',round(S.median(R)/1e3),'mean',round(S.mean(R)/1e3))
