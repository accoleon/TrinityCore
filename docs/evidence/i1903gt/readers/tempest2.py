#!/usr/bin/env python3
"""Each Frozen Tempest 1235656 of the Sentinel pulls: how each member's soak order came (against the cast's start), where it stood when the
storm began, and its hits outside the eye 1297749. usage: tempest2.py DB RUN SUFFIXES"""
import sqlite3,json,sys,collections,math
db,run,suf=sys.argv[1],int(sys.argv[2]),sys.argv[3].split(',')
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); L=json.loads
names=dict(c.execute("select guid,name from bot")); tot=collections.Counter()
print(c.execute("select type,count(*) from event where run_id=? and feature='soak' group by 1",(run,)).fetchall())
for s in suf:
    m=[g for g,n in names.items() if n.endswith(s) and n[:4] in('Viad','Kuko','Tufl','Tret','Saed')]; q=",".join(map(str,m))
    O=[(t,g,L(p)) for t,g,p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and feature='controller' and type='order' and json_extract(payload,'$.kind')='soak' and json_extract(payload,'$.spell')=1235656 and json_extract(payload,'$.state')='issued' order by t",(run,))]
    H=[(t,g) for t,g in c.execute(f"select t,guid from event where run_id=? and guid in({q}) and feature='damage' and type='taken' and json_extract(payload,'$.spell')=1297749 order by t",(run,))]
    G=[]
    for t,g,p in O:
        if not G or t-G[-1][0]>20000: G.append((t,[]))
        G[-1][1].append((t,g,p))
    print('==',s,len(G),'storms with orders,',len(H),'hits outside')
    for t0,o in G:
        h=collections.Counter(names[g][:4] for t,g in H if t0-2000<=t<=t0+22000); tot['storms']+=1; tot['member hits']+=sum(h.values()); tot['members hit']+=len(h)
        print('  ',[(names[g][:4],round((t-t0)/1000,1)) for t,g,p in o][:10],'hits',dict(h))
print(dict(tot))
