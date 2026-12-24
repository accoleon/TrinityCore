import sys; sys.path.insert(0,'/tmp/i1903cn')
from ana import *
# the projection's random_hit_pct in the second before a throw lands, against the health that throw took and its unabsorbed size
R=collections.defaultdict(list)
for n0 in (15,16,17,18):
    for c in channels(f"/tmp/i1903cn/lq{n0}.sqlite",4,f"/tmp/i1903cn/sup{n0}.txt"):
        q,run,t0=c['q'],c['run'],c['t0']
        for g,n in c['mem'].items():
            for t,d,a,mh in q.execute("select t,damage,absorbed,max_hp from damage_taken where run_id=? and guid=? and spell=? and t between ? and ? and damage+absorbed>0",(run,g,SP,t0+1000,t0+9000)).fetchall():
                r=q.execute("select p.random_hit_pct/1000.0,p.t,p.now_pct/1000.0 from heal_projection p join unit u on u.id=p.member where p.run_id=? and p.instance_id=? and p.t<? and p.t>? and u.name=(select name from keystone_member where guid=? limit 1) order by p.t desc limit 1",(run,c['inst'],t,t-1100,g)).fetchone()
                if r: R[n].append((r[0],100*d/mh,100*(d+a)/mh))
for n,v in R.items():
    z=[x for x in v if x[0]>0]
    print(n,"hits",len(v),"with no random hit seen in the second before %d%%"%(100*sum(x[0]==0 for x in v)/len(v)),"| seen: projected median %.0f, health taken median %.0f, size %.0f"%(st.median(x[0] for x in z),st.median(x[1] for x in z),st.median(x[2] for x in z)),"| taken more than projected %d%%"%(100*sum(x[1]>x[0] for x in z)/len(z)))
