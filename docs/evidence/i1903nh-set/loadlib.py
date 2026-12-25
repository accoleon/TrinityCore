"""decides of the +20 keys with deaths, wipes, kill seconds; own seconds-left curves."""
import sqlite3,json,sys,collections
SETS=['i1903ma','i1903lq3','i1903lq4','i1903lq5','i1903lq6','i1903lq7']
def keys(s):
    c=sqlite3.connect(f'/tmp/nh/rp/{s}.sqlite')
    ks=c.execute("select id,instance_id,level,route,started_ms,result,elapsed_ms from keystone_run where level=20").fetchall()
    ev=collections.defaultdict(list)
    for t,i,p in c.execute("select t,instance_id,payload from event_row where type in('capacity','keystone_forces','keystone_complete')"):
        d=json.loads(p); ev[d.get('instance_id',i)].append((t,d))
    died=collections.defaultdict(list)
    for t,i,g in c.execute("select t,instance_id,guid from event_row where feature='death' and type='died'"): died[i].append((t,g))
    kills=collections.defaultdict(list)
    for i,a,b,e in c.execute("select instance_id,opened_ms,ended_ms,encounter_id from encounter where result='kill'"): kills[i].append((a,b,e))
    out=[]
    for id,inst,lv,route,st,res,el in ks:
        tank=[g for g, in c.execute("select guid from keystone_member where keystone_run=? and role like '%tank%'",(id,))]
        E=sorted(ev[inst],key=lambda x:x[0]); E=[x for x in E if x[0]>=st]
        end=next((t for t,d in E if 'in_time' in d),None) or max([t for t,_ in E] or [st])
        k=dict(set=s,inst=inst,route=route,start=st,result=res,elapsed=(el or 0)/1000,end=(end-st)/1000,tank=tank,
          died=[((t-st)/1000,g) for t,g in sorted(died[inst]) if st<=t<=end],
          kills=[((a-st)/1000,(b-st)/1000,e) for a,b,e in kills[inst] if a>=st],
          forces=[((t-st)/1000,d['forces']) for t,d in E if 'added' in d and 'criteria' in d],
          decide=[((t-st)/1000,d) for t,d in E if d.get('result')=='decide' and t<=end],
          outcome=[((t-st)/1000,d) for t,d in E if d.get('result')=='outcome'])
        out.append(k)
    return out
if __name__=='__main__':
    allk=[k for s in SETS for k in keys(s)]
    json.dump(allk,open('/tmp/nh/rp/keys.json','w'))
    for k in allk: print(k['set'],k['inst'],k['route'],k['result'],round(k['end']),'died',len(k['died']),'dec',len(k['decide']),'kills',[round(b) for a,b,e in k['kills']],'forces',k['forces'][-1:] )
