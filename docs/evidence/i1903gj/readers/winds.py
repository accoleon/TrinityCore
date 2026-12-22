import sys; sys.path.insert(0,'.')
from db import *
tot=collections.Counter(); amt=collections.Counter(); dd=collections.Counter()
for s in sorted(HK):
    q=",".join(map(str,mem(s)));t0=K[s][0]; end=SP[s] or 1e18
    rec={};open_={};active=[] # recovery begin / resume
    last={}
    ev=[]
    for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event where run_id=50 and guid in ({q}) and t between ? and ? and ((feature='damage' and type='taken') or feature='recovery' or (feature='controller' and type='order') or (feature='wipe') or (feature='death' and type='died') or feature='shelter' ) order by t",(HK[s]-60000,end)):
        d=json.loads(p); nm=names[g][:4]
        if f=='controller' and d['kind']=='recovery' :
            b=d['bot'][:4]
            if d['state'] in('issued','acked','accepted'): last[b]=d['step']
            else: last.pop(b,None)
        elif f=='controller' and d['kind']=='cross':
            pass
        elif f=='damage' and d['spell']==1252825:
            tot[last.get(nm,'-')]+=1; amt[last.get(nm,'-')]+=d['health_removed']
        elif f=='death' and d['killer_entry']==250478:
            dd[last.get(nm,'-')]+=1; print(s,round((t-t0)/1000),nm,last.get(nm,'-'))
print(tot,{k:round(v/1e6,1) for k,v in amt.items()},dd)
print(c.execute("select distinct json_extract(payload,'$.state') from event where run_id=50 and feature='controller' and type='order' and json_extract(payload,'$.kind')='recovery'").fetchall())
