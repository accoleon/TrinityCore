"""The numbers one later party run can check, from one bots-events archive: check.py <file.sqlite> (all runs of it, parties at any key level)."""
import sqlite3,json,collections,math,statistics as st,sys
c=sqlite3.connect(sys.argv[1]); J=lambda q:((*x[:-1],json.loads(x[-1])) for x in c.execute(q))
B={};fin=collections.Counter();end={};S=collections.defaultdict(list);dist=[];first=[];suf={};since={}
for r,t,p in J("select run_id,t,payload from event where feature='timeline' and type='enemy_cast_begin' and (payload like '%:1238801,%' or payload like '%:1238760,%') order by t"):
    if p.get('nearest'): suf[(r,p['instance_id'])]=p['nearest'][-2:]
    if p['spell']==1238760: S[(r,p['instance_id'])].append((t,p['caster_x'],p['caster_y']))
    else: B.setdefault((r,p['instance_id'],p['caster_guid']),(t,p['caster_x'],p['caster_y']))
for r,t,p in J("select run_id,t,payload from event where feature='timeline' and type='enemy_cast' and payload like '%:1238801,%'"): fin[(r,p['instance_id'],p['caster_guid'])]+=1
for k,(t,x,y) in B.items():
    s=[z for z in S[k[:2]] if 0<=t-z[0]<=5000]
    if s: z=s[-1]; dist.append(math.hypot(z[1]-x,z[2]-y)); first.append((t-z[0])/1000-1.5); since[k]=max(0,first[-1])
name=dict(c.execute("select guid,name from bot"))
kill={}
for r,g,t,p in J("select run_id,guid,t,payload from event where feature='damage' and type='done' and payload like '%:245567,%' and payload like '%\"killed\":true%'"): kill[(r,name.get(g,'')[-2:],int(p['target_guid'].rsplit('-',1)[1],16))]=t
life=[(kill[(k[0],suf.get(k[:2]),k[2])]-t)/1000+since.get(k,0) for k,(t,x,y) in B.items() if (k[0],suf.get(k[:2]),k[2]) in kill]
m=lambda v:round(st.median(v),1) if v else None
print('Effigies',len(B),'killed',len(life)); print('distance from the Spirit yd, median',m(dist)); print('summon to first cast bar s, median',m(first)); print('life s from the summon, median',m(life),'p90',round(sorted(life)[int(len(life)*.9)],1) if life else None)
print('finished casts per Effigy',round(sum(fin[k] for k in B)/max(1,len(B)),2),'; with 6 or more',sum(fin[k]>5 for k in B))
print('stand lane',c.execute("select json_extract(payload,'$.result') q,count(*) from event where feature='pull' and type='stand' and payload like '%\"result\":\"stack%' group by q").fetchall())
print('orders on Effigies',c.execute("select json_extract(payload,'$.state') a,json_extract(payload,'$.reason') b,count(*) from event where feature='controller' and type='order' and payload like '%\"target_entry\":245567,%' group by a,b").fetchall())
F={}
for r,g,t,p in J("select run_id,b.name,t,payload from event e join bot b using(guid) where feature='damage' and type='taken' and payload like '%\"spell\":1238725,%' order by t"): 
    q=F.setdefault((r,g[-2:]),[])
    if q and t-q[-1][0]<5500: q[-1][1].add(g)
    else: q.append((t,{g}))
C=collections.defaultdict(list)
for r,t,p in J("select run_id,t,payload from event where feature='timeline' and type='enemy_cast' and payload like '%:1238801,%'"): C[(r,suf.get((r,p['instance_id'])))].append(t)
h=collections.Counter(min(2,sum(t-25000<=x<=t for x in C[k])) for k,v in F.items() for t,w in v if len(w)>=3); n=max(1,sum(h.values()))
print('Feasts on 3+ members',sum(h.values()),'with 0 / 1 / 2+ finished Effigy casts in the 25 s before, %',[round(100*h[i]/n) for i in(0,1,2)])
