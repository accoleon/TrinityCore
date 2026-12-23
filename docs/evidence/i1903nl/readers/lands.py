"""lands.py SQLITE..: of each finished enemy heal (run 3), the creatures its ticks reached against those the pack row nearest in time counts as fighting, and its gain over the healed amount."""
import sqlite3,json,sys,collections as C
R=[];G=[0,0]
for f in sys.argv[1:]:
    c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); S=C.defaultdict(list); last={}; cs=[]
    for t,p in c.execute("select t,payload from event where run_id=3 and type='stand_pack'"): S[json.loads(p).get('instance_id')].append((t,json.loads(p)['fighting']))
    for t,p in c.execute("select t,payload from event where run_id=3 and type='enemy_heal' and payload like '%1297696%' order by id"):
        p=json.loads(p); g=(p['instance_id'],p['caster_guid'])
        if g not in last or t-last[g][0]>7000: last[g]=[t,p['instance_id'],0]; cs.append(last[g])
        last[g][2]+=1; G[0]+=p['gain']; G[1]+=p['heal']
    for t,i,n in cs:
        q=[x for x in S[i] if t-3000<=x[0]<=t+8000] or [x for x in S[None] if 0]
        if q: m=sum(x[1] for x in q)/len(q); R.append((n/4,m))
        else: R.append((n/4,None))
print([(a,b and round(b,1)) for a,b in R]); q=[x for x in R if x[1]]; print('reached a tick over fighting %.2f of %d'%(sum(a for a,b in q)/max(1,sum(b for a,b in q)),len(q)),'gain over healed %.2f'%(G[0]/G[1]))
