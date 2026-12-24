import sys
from lib import *
DBP=sys.argv[1]; HI=130
G1={"Thornclaw Gatherer","Territorial Matriarch","Curious Yearling","Keen-Eyed Striker","Earthwhisper Tender","Spirit of Hunger"}
def med(v): v=sorted(v); return v[len(v)//2] if v else None
def hpc(s,w):
    o=[]
    for a in range(20,HI,10):
        v=[(x[1]/x[2]*100,x[2]) for x in s.hp[w] if a<=x[0]<a+10 and x[2]]
        o.append(f"{min(z[0] for z in v):.0f}/{sum(z[0] for z in v)/len(v):.0f}/{min(z[1] for z in v)/1e6:.2f}" if v else "-")
    return o
def show(s,extra=""):
    print(f"== {s.tag} {extra}"); print("  deaths",[(round(t,1),w) for t,w in s.death if t<HI])
    k=[(round(t,1),n) for t,n in s.kills if n in G1 and t<HI]
    print("  kills",len(k),[t for t,_ in k],"spirit",[t for t,n in k if n.startswith("Spirit")],"17th",k[16][0] if len(k)>16 else None)
    L=collections.defaultdict(list)
    for t,w,ab,a,(n,u),_ in s.dmg:
        if n=="Starvation Effigy": L[u].append(t)
    print("  effigies first-last dmg",[(round(v[0],1),round(v[-1],1)) for v in L.values()])
    print("  dmg M/10s",[round(sum(x[3] for x in s.dmg if a<=x[0]<a+10)/1e6,1) for a in range(20,HI,10)])
    print("  heal M/10s",[round(sum(x[4] for x in s.heal if a<=x[0]<a+10)/1e6,1) for a in range(20,HI,10)])
    for w in ("Brewmaster",): print("  tank min%/mean%/minmaxhp",hpc(s,w))
for r in ("26582959","26019547"): show(refside(r))
q=db(DBP); run=q.execute("select max(run_id) from keystone_run").fetchone()[0]
for kid,i,st,g in q.execute("select id,instance_id,started_ms,party from keystone_run where run_id=? order by id",(run,)).fetchall() if 'party' in [c[1] for c in q.execute("pragma table_info(keystone_run)")] else [(a,b,c,'') for a,b,c in q.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,))]:
    s=ourside(kid,DBP,run=run)
    ch=[((t-st)/1000,json.loads(p)) for t,p in q.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='pull' and type='chain' and t between ? and ?",(run,i,st,st+HI*1000))]
    sd=[(round(t,1),j['chain'],j.get('kind'),round(j['x']),round(j['y'])) for t,j in ch if j['result']=='stand']; ss=[(round(t,1),j['result'],round(j.get('x',0)),round(j.get('y',0)),round(j.get('summoner_yd',0))) for t,j in ch if j['result'].startswith('stand_')]
    show(s,f"inst {i} stand {sd} {ss[:4]}")
