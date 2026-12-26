"""pairs.py DB: share of a cooldown's landed uses with its partner within 3 s, to second 620 of each key; damage per combat second per spec."""
import sqlite3,json,sys,collections
db=sqlite3.connect(sys.argv[1]); LIM=int(sys.argv[2]) if len(sys.argv)>2 else 620
P=[(62,'Arcane Surge',365350,'Touch of the Magi',321507,5),(62,"Freightrunner's Flask",1250533,'Touch of the Magi',321507,5),(62,"Freightrunner's Flask",1250533,'Arcane Surge',365350,3),
   (104,'Voracious Heart',None,'Incarnation',102558,3),(71,'Blood Fury',20572,'Avatar',107574,3),(261,'Shadow Dance 2nd',None,None,None,0)]
R=collections.defaultdict(lambda:[0,0]); Dn=[]; S=collections.Counter(); DMG=collections.defaultdict(list)
for kid,route,s,e in db.execute("select id,route,started_ms,coalesce(ended_ms,9e15) from keystone_run").fetchall():
    e=min(e,s+LIM*1000); mem=db.execute("select guid,name,spec from keystone_member where keystone_run=?",(kid,)).fetchall()
    # combat seconds: seconds with a hit of any member
    G=[g for g,_,_ in mem]; q=','.join(map(str,G))
    secs=db.execute(f"select count(distinct t/1000) from damage_done where guid in ({q}) and t between ? and ?",(s,e)).fetchone()[0]
    for g,n,spec in mem:
        dm=db.execute("select coalesce(sum(amount),0) from damage_done where guid=? and t between ? and ?",(g,s,e)).fetchone()[0]
        DMG[(route,spec)].append(round(dm/max(secs,1)/1000,1))
        ap=[(t,sp) for t,sp in db.execute("select t,spell from member_aura where guid=? and t between ? and ? and what=0",(g,s,e))]
        used=[(t,json.loads(p)['spell']) for t,p in db.execute("select t,payload from event_row where guid=? and t between ? and ? and type='used' and feature='trinket'",(g,s,e))]
        ev={}
        for t,sp in ap: ev.setdefault(sp,[]).append(t)
        ev[321507]=[t-(json.loads(p).get('read_ms') or 0) for t,p in db.execute("select t,payload from event_row where guid=? and t between ? and ? and type in('cast_verified','cast_unverified') and payload like '%\"spell\":321507,%'",(g,s,e))]
        ev[365350]=ev.get(365362,[])
        ev[1250533]=[t for t,x in used if x==1250533]
        if spec==104: ev[None]=[t for t,x in used if 'x']
        for sp,a,ai,b,bi,w in P:
            if sp!=spec or b is None: continue
            u=ev.get(ai,[]); v=ev.get(bi,[])
            R[(route,a,b)][0]+=sum(any(abs(t-x)<=w*1000 for x in v) for t in u); R[(route,a,b)][1]+=len(u)
        if spec==261:
            for t in ev.get(121471,[]):
                if t>e-16000: continue
                d=sorted(x for x in ev.get(185313,[])+ev.get(185422,[]) if t+3000<x<=t+16000)
                Dn.append(round((d[0]-t)/1000,1) if d else None)
        for t,p in db.execute("select t,payload from event_row where guid=? and t between ? and ? and type='cast_unverified' and payload like '%\"spell\":365350,%'",(g,s,e)):
            d=json.loads(p); S[d.get('result') or d.get('why')]+=1
for k,v in sorted(R.items(),key=str): print(k,v,round(v[0]/v[1],2) if v[1] else '-')
x=sorted(d for d in Dn if d is not None); print('second Dance after Blades',len(Dn),'missing',Dn.count(None),'median',x[len(x)//2] if x else None)
print('Surge casts lost',dict(S))
for k,v in sorted(DMG.items(),key=str): print(k,v,round(sum(v)/len(v),1))
