"""per-key table of a set: keys.py DB RUN|last [untilsec]; read only"""
import sqlite3,collections,json,sys,statistics as st
db=sys.argv[1]; q=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
R=int(sys.argv[2]) if sys.argv[2]!="last" else q.execute("select max(run_id) from keystone_run").fetchone()[0]
U=float(sys.argv[3]) if len(sys.argv)>3 else 420
un=dict(q.execute("select id,entry from unit"))
N={241869:"Avatar",241911:"Terra",241872:"Mauler",241874:"Frostf",241876:"Revenant",246591:"Tomb",250478:"Squall"}
SP={71:"Arms",262:"Elem",261:"Subt"}
pool=collections.defaultdict(collections.Counter); P=[]
for kid,i,s,party in q.execute("select id,instance_id,started_ms,party from keystone_run where run_id=? order by id",(R,)).fetchall():
    mem={g:(n,sp,ro) for g,n,sp,ro in q.execute("select guid,name,spec,role from keystone_member where keystone_run=?",(kid,))}
    hi=s+U*1000
    L=collections.defaultdict(list); dm=collections.Counter()
    for t,g,u,a in q.execute("select t,guid,target,coalesce(amount,0)+coalesce(absorbed,0) from damage_done where run_id=? and instance_id=? and t between ? and ?",(R,i,s,hi)):
        dm[int((t-s)//10000)]+=a if g in mem else 0
        if un.get(u)==241869: L[u].append(t)
    def split(v):
        v=sorted(v); out=[[v[0],v[0]]]
        for t in v[1:]:
            if t-out[-1][1]>15000: out.append([t,t])
            out[-1][1]=t
        return out
    AV=sorted((a,b,u) for u,v in L.items() for a,b in split(v)); inw=lambda t:any(a<=t<=b for a,b,_ in AV)
    L2=collections.defaultdict(list)
    for t,u in q.execute("select t,target from damage_done where run_id=? and instance_id=? and t>=?",(R,i,s)):
        if un.get(u)==241869: L2[u].append(t)
    full=sorted((a,b,u) for u,v in L2.items() for a,b in split(v))
    alive={u for _,_,u in full if not q.execute("select 1 from creature_combat where run_id=? and instance_id=? and unit=? and end_by='killed'",(R,i,u)).fetchone()}
    C=collections.Counter()
    for t,g,p in q.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and feature='rotation' and type in('cast_verified','cast_unverified') and t between ? and ?",(R,i,s,hi)):
        if g not in mem or mem[g][1] not in SP: continue
        d=json.loads(p); e=d.get('target_entry'); 
        if e and inw(t-(d.get('read_ms') or 0)): C[N.get(e,"other")]+=1; pool[SP[mem[g][1]]][N.get(e,"other")]+=1
    ticks=collections.defaultdict(list)
    for t,g in q.execute("select distinct t,guid from damage_taken where run_id=? and instance_id=? and spell=1241464 and t<=? order by t",(R,i,hi)):
        if g in mem: ticks[g].append(t/1000)
    iv=[]
    for g,X in ticks.items():
        a=b=X[0]
        for t in X[1:]:
            if t-b>2.2: iv.append((a,b,g)); a=t
            b=t
        iv.append((a,b,g))
    dur=[b-a+1 for a,b,_ in iv]
    pv=set()
    for t,g,dmg,ab in q.execute("select t,guid,damage,absorbed from damage_taken where run_id=? and instance_id=? and spell=1240280 and t<=?",(R,i,hi)):
        if g in mem: pv.add((g,t))
    dead=[(t-s)/1000 for t,g in q.execute("select t,guid from event_row where run_id=? and feature='death' and type='died' and t between ? and ?",(R,s,hi)) if g in mem]
    wipes=len({json.loads(p).get('wipe') or t for t,p in q.execute("select t,payload from event_row where run_id=? and instance_id=? and feature='wipe' and type='wipe' and json_extract(payload,'$.result')='detected' and t<=?",(R,i,hi))})
    def forces(at):
        r=q.execute("select payload from event_row where run_id=? and type='keystone_forces' and instance_id=? and t<=? order by t desc limit 1",(R,i,s+at*1000)).fetchone()
        return json.loads(r[0]).get('forces') if r else None
    n=sum(C.values())
    lo=(AV[0][0]-s)//10000 if AV else 20
    d=sum(v for k,v in dm.items() if 200<=k*10<U)/1e6/((U-200)/10)
    row=dict(key=[m[0][-2:] for m in mem.values()][0],av=[(round((a-s)/1000),round((b-a)/1000),"lost" if u in alive or any(x[2]==u and x[0]>a for x in full) else "dead") for a,b,u in full],
      share={k:round(100*v/n) for k,v in C.most_common(7)} if n else {},n=n,tombs=len(dur),tm=round(st.median(dur),1) if dur else None,t90=round(sorted(dur)[int(.9*(len(dur)-1))],1) if dur else None,tmax=round(max(dur),1) if dur else None,over75=sum(x>7.5 for x in dur),
      pulv=len(pv),dmg10=round(d,1),deaths=len(dead),wipes=wipes,f300=forces(300),f420=forces(420))
    P.append((row,dur)); print(row)
alld=[x for _,d in P for x in d]
print("pooled tomb: n",len(alld),"median",round(st.median(alld),1) if alld else None,"p90",round(sorted(alld)[int(.9*(len(alld)-1))],1) if alld else None,">7.5",sum(x>7.5 for x in alld))
for m,c in pool.items(): n=sum(c.values()); print(m,n,{k:f"{100*v/n:.0f}%" for k,v in c.most_common(8)})
c=sum(pool.values(),collections.Counter()); n=sum(c.values()) or 1; print("all",n,{k:f"{100*v/n:.0f}%" for k,v in c.most_common(8)})
