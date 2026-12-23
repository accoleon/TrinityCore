"""boss.py PICKLES: damage of the Blood Death Knight on the boss itself and on all others during the boss fight / outside, by source; log beside the parties."""
import sys,json,collections as C
R="/home/accoleon/wowmidnight/stacks/active/i1903lp/tree/docs/evidence/i1903mj/readers"; sys.path.insert(0,R); sys.dont_write_bytecode=True
import ref,mj,keys,pickle
m,r=ref.fight(); pl=r.players(); A,ab=r.master(); own=r.owner(); t=next(i for i,p in pl.items() if p["role"]=="tank")
tb={241812:"The Hoardmonger",244100:"Sentinel of Winter",246404:"Nalorakk"}
rows=[]
for e in r.events("DamageDone"):
    if e["type"]!="damage" or e.get("targetID") in pl: continue
    s=e["sourceID"]
    if s!=t and own.get(s)!=t: continue
    rows.append((r.fs(e["timestamp"])-7.1,"own" if s==t else {27893:"drw",217228:"beast",26125:"ghoul"}.get(A[s].get("gameID"),"pet"),A.get(e["targetID"],{}).get("gameID"),e["abilityGameID"],e.get("amount",0)+e.get("absorbed",0),e.get("hitType")==2,f'{e["targetID"]}.{e.get("targetInstance",0)}'))
T={"ref":(rows,{b:(min(x[0] for x in rows if x[2]==e),max(x[0] for x in rows if x[2]==e)) for e,b in tb.items()})}
for P in mj.load(sys.argv[1]):
    g=next(k for k,v in P["mem"].items() if v=="Blood")
    q=[(e[0],{None:"own",27893:"drw",217228:"beast",26125:"ghoul"}.get(e[4].get("source_entry"),"pet"),e[4]["target_entry"],e[4]["spell"] or 1,e[4]["amount"],e[4]["crit"],e[4]["target_guid"]) for e in P["ev"] if e[1]==g and e[2]=="damage" and e[3]=="done" and e[4].get("target_entry")]
    T[P["s"]]=(q,{x[0]:(x[1],x[2]) for x in P["enc"] if x[3]=="kill" and x[0] in tb.values()})
pickle.dump(T,open("rows.pkl","wb"))
for en,b in tb.items():
    who=[k for k in T if b in T[k][1]]; print("\n==",b,{k:round(T[k][1][b][1]-T[k][1][b][0]) for k in who},"k/s | hits/min x mean k (crit)")
    D={}
    for k in who:
        a,z=T[k][1][b]; d=C.defaultdict(lambda:[0,0,0])
        for x in T[k][0]:
            if a<=x[0]<=z:
                for key in ((x[2]==en,x[1],x[3]),(x[2]==en,x[1],0),(x[2]==en,"all",0)): q=d[key]; q[0]+=x[4]; q[1]+=1; q[2]+=x[5]
        D[k]=(d,z-a)
    for key in sorted({y for d,_ in D.values() for y in d},key=lambda y:(not y[0],-max(d[y][0]/s for d,s in D.values()))):
        if max(d[key][0]/s for d,s in D.values())<700: continue
        print(("boss " if key[0] else "other"),f"{key[1]:6}{key[2]:8}"," | ".join(f"{d[key][0]/s/1e3:6.1f} {d[key][1]*60/s:5.1f}x{d[key][0]/max(1,d[key][1])/1e3:6.1f} {d[key][2]/max(1,d[key][1]):.2f}" for d,s in (D[k] for k in who)))
