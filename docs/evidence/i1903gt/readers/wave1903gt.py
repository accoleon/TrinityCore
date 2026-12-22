#!/usr/bin/env python3
"""Per walking party: arrival at the Sentinel, deaths with their last hits, the Sentinel pull (result, seconds, boss health taken, potions,
Raging Squall 1235641 hits, Frozen Tempest hits outside the eye 1297749 per storm, Winter's Shroud 1235549, Rimeshatter), and how the new rules were used.
usage: wave1903gt.py DB RUN SUFFIXES"""
import sqlite3,json,sys,collections
db,run,suf=sys.argv[1],int(sys.argv[2]),sys.argv[3].split(',')
c=sqlite3.connect(f"file:{db}?mode=ro",uri=True); L=json.loads
names=dict(c.execute("select guid,name from bot")); now=c.execute("select max(t) from event where run_id=?",(run,)).fetchone()[0]
for s in suf:
    m=[g for g,n in names.items() if n.endswith(s) and n[:4] in('Viad','Kuko','Tufl','Tret','Saed')]; q=",".join(map(str,m))
    ev=lambda w,a=0,b=9e15: c.execute(f"select t,guid,type,payload from event where run_id=? and guid in({q}) and t between ? and ? and {w} order by t",(run,a,b)).fetchall()
    o=ev("feature='stage' and type='afterboss'")[0][0]
    hits=[r[0] for r in ev("feature='damage' and type in('done','white') and json_extract(payload,'$.target')='Sentinel of Winter'",o)]
    sp=hits[0] if hits else None
    print(f"== {s}: "+(f"Sentinel pulled at {(sp-o)/1000:.0f} s" if sp else f"no Sentinel pull in {(now-o)/1000:.0f} s"))
    for t,g,ty,p in ev("feature='death' and type='died'",o):
        d=[]
        for r in ev("feature='damage' and type='taken'",t-4000,t+200):
            if r[1]!=g: continue
            e=L(r[3]); d.append(f"{(r[0]-t)/1000:+.1f} {e.get('source')} {e.get('spell') or 'melee'} {(e.get('damage') or 0)//1000}k")
        print(f"   died {(t-o)/1000:.0f} s"+(f" (Sentinel +{(t-sp)/1000:.0f})" if sp and t>=sp else '')+f" {names[g][:4]}: "+'; '.join(d[-4:]))
    if sp:
        print('   encounter',[(round((r[0]-o)/1000),round(((r[1] or r[0])-r[0])/1000),r[2]) for r in c.execute("select opened_ms,ended_ms,result from encounter where run_id=? and opened_ms>=? and name like '%Sentinel%' and instance_id=(select json_extract(payload,'$.instance_id') from event where run_id=? and guid=? and feature='shelter' limit 1)",(run,sp-3000,run,m[0]))])
        n=collections.Counter(); who=collections.Counter()
        for t,g,ty,p in ev("feature='damage' and type='taken'",sp):
            k=L(p).get('spell')
            if k in(1235641,1297749,1235549,1235635): n[k]+=1; who[k,names[g][:4]]+=1
        print('   hits squall',n[1235641],{w:v for (k,w),v in who.items() if k==1235641},'| tempest outside',n[1297749],{w:v for (k,w),v in who.items() if k==1297749},'| shroud',n[1235549])
        print('   potions',[(names[g][:4],round((t-sp)/1000)) for t,g,ty,p in ev("feature='consumable' and type='used'",sp-30000) if 'potion' in L(p)['category']])
    x=collections.Counter((L(p).get('way'),L(p).get('why')) for t,g,ty,p in ev("feature='encounter' and type='wanderer'",o)); print('   wanderer',dict(x))
    print('   run-back',[(names[g][:4],round((t-o)/1000),L(p).get('why')) for t,g,ty,p in ev("feature='recovery' and type='relocated'",o)])
