"""snow.py CUT_S name=ARCHIVE...: the snow field, per key up to CUT_S of its clock. Joins, most alive, damage, tank, deaths, wind ticks, forces; two sets: chance of the difference (exact permutation of keys)."""
import sqlite3,sys,json,itertools,statistics as st
SN=(241874,241876,241872,241911)
def load(path,cut):
    c=sqlite3.connect(f"file:{path}?mode=ro",uri=True); run=c.execute("select max(run_id) from keystone_run").fetchone()[0]; un=dict(c.execute("select id,entry from unit")); out=[]
    for K,(kid,i,s) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(run,)).fetchall(),1):
        mem={g:(n[:4],r) for g,n,r in c.execute("select guid,name,role from keystone_member where keystone_run=?",(kid,))}; tk=[g for g in mem if "ank" in mem[g][1]][0]; ids=",".join(map(str,mem)); end=s+cut*1000
        C=[(un[u],b,min(e or end,end)) for u,b,e in c.execute("select unit,begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms<?",(run,i,end))]
        S=sorted(b for u,b,e in C if u in SN)
        if not S: print("key",K,"no snow field"); continue
        t0=S[0]; T=lambda t:(t-t0)/1000; d=dict(key=K,clock=round((t0-s)/1000),span=round(T(end)))
        d["join"]=[round(T(b)) for b in S if T(b)<100]; d["n20"]=sum(T(b)<=20 for b in S); d["n50"]=sum(T(b)<=55 for b in S)
        ev=[(b,1) for u,b,e in C if b>t0-15000]+[(e,-1) for u,b,e in C if b>t0-15000]; ev.sort(); n=m=mt=0
        for t,x in ev:
            n+=x
            if n>m and T(t)<100: m,mt=n,round(T(t))
        d["max"]=m; d["maxat"]=mt
        G=[e for u,b,e in C if -15<=T(b)<=60]; d["first80"]=round(T(sorted(G)[int(len(G)*.8)-1])); d["first"]=round(T(max(G))); d["first_n"]=len(G)
        dm=[(T(t),a) for t,a in c.execute(f"select t,amount from damage_done where run_id=? and guid in ({ids}) and t between ? and ?",(run,t0,end))]
        d["dmg"]=[round(sum(a for t,a in dm if x<=t<x+10)/1e7,2) for x in range(0,150,10)]; d["dmg150"]=round(sum(a for t,a in dm if t<150)/1.5e8,2)
        hp=[(T(t),100*h/x,h) for t,h,x in c.execute("select t,hp,max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t",(run,tk,t0,end)) if x]; al=[h for t,h,r in hp if r>0]
        d["tanklow60"]=round(min([h for t,h,r in hp if t<=60] or [0]))
        ds=[]
        for g in mem:
            p=None
            for t,h in c.execute("select t,hp from member_sample where run_id=? and guid=? and t between ? and ? order by t",(run,g,t0,end)):
                if p and h<=0: ds.append((round(T(t)),mem[g][0]))
                p=h>0
        ds.sort(); d["deaths"]=ds; d["ndeaths"]=len(ds); d["tankdeaths"]=sum(n=="Kedr" for _,n in ds)
        dead=0; wipes=0; aliveby={}
        for t,g,h in c.execute(f"select t,guid,hp from member_sample where run_id=? and guid in ({ids}) and t between ? and ? order by t",(run,t0,end)):
            aliveby[g]=h>0; w=len(aliveby)==len(mem) and not any(aliveby.values())
            wipes+=w and not dead; dead=w
        d["wipes"]=wipes
        w=[g for g,t in c.execute(f"select guid,t from damage_taken where run_id=? and guid in ({ids}) and spell=1252825 and t between ? and ?",(run,t0,t0+45000))]; d["wind"]=len(w); d["windtank"]=sum(g==tk for g in w)
        fr=[json.loads(p) for t,p in c.execute(f"select t,payload from event_row where run_id=? and guid in ({ids}) and feature='run' and type='keystone_forces' and t<? order by t",(run,s+cut*1000))]
        def forces(at):
            v=0
            for t,p in c.execute(f"select t,payload from event_row where run_id=? and guid in ({ids}) and feature='run' and type='keystone_forces' and t<=? order by t",(run,s+at*1000)): v=json.loads(p).get("forces",json.loads(p).get("count",v))
            return v
        d["f300"]=forces(300); d["f420"]=forces(min(cut,420)) if cut>=420 else None
        d["rows"]=[(round(T(t),1),q.get("result"),q.get("why")) for t,p in c.execute("select t,payload from event_row where run_id=? and guid=? and feature='pull' and type='chain' and t between ? and ? order by t,id",(run,tk,t0,t0+70000)) for q in[json.loads(p)] if q.get("result") in("stop","pause","pause_end","stand","regroup")]
        out.append(d)
    return out
def chance(a,b):
    al=a+b; o=abs(st.mean(a)-st.mean(b)); n=h=0
    for c in itertools.combinations(range(len(al)),len(a)):
        x=sum(al[i] for i in c); n+=1; h+=abs(x/len(a)-(sum(al)-x)/len(b))>=o-1e-9
    return h/n
cut=int(sys.argv[1]); R={}
for a in sys.argv[2:]:
    n,p=a.split("="); R[n]=load(p,cut); print(f"==== {n}, to {cut} s of the clock")
    for d in R[n]:
        print(f"key {d['key']} first hit {d['clock']} s; joins {d['join']}\n   most alive {d['max']} at +{d['maxat']}; joined by +20 {d['n20']}, by +55 {d['n50']}; first gather ({d['first_n']}) 80 % dead +{d['first80']}, dead +{d['first']}; tank lowest (60 s) {d['tanklow60']} %; deaths {d['deaths']} wipes {d['wipes']}; wind ticks {d['wind']} (tank {d['windtank']}); forces 300 s {d['f300']}, 420 s {d['f420']}")
        print("   M/s per 10 s",*d["dmg"]); print("  ",d["rows"])
if len(R)==2:
    (a,A),(b,B)=R.items(); print(f"---- mean {a}, mean {b}, chance")
    for k in("n20","n50","max","first_n","first80","first","dmg150","tanklow60","ndeaths","tankdeaths","wipes","wind","windtank","f300","f420"):
        x=[d[k] for d in A]; y=[d[k] for d in B]
        if None in x+y: continue
        print(f"{k:10s} {st.mean(x):8.2f} {st.mean(y):8.2f}   {chance(x,y):.3f}   {x} {y}")
    print("M/s 10 s",a,[round(st.mean(d['dmg'][j] for d in A),2) for j in range(15)]); print("M/s 10 s",b,[round(st.mean(d['dmg'][j] for d in B),2) for j in range(15)])
