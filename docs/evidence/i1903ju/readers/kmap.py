# kmap.py [KEYMIN]: each stored kill's Onslaughts: boss from the floor's centre, tank bearing from the boss, each living Echo as (bearing off the tank's side, yards from the boss)
import sys,glob,math,collections as C,os
sys.path.insert(0,"/home/accoleon/wowmidnight/stacks/active/i1903ju/tree/docs/evidence/i1903dw/scripts")
from echo import load
W=lambda p:(p[1],-p[0])
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f)
    if d["key"]<int(sys.argv[1]): continue
    n=C.Counter(e["targetID"] for e in d["taken"] if e.get("abilityGameID")==1297797)
    if not n: continue
    tank=n.most_common(1)[0][0]; t0=min(e["timestamp"] for e in ev if e.get("abilityGameID")==1242860)-5000
    print("==",os.path.basename(f)[:20]); last=0
    for e in ev:
        if e.get("abilityGameID")==1297792 and e["type"] in("cast","begincast") and e.get("x") and e.get("resourceActor")==1 and e["timestamp"]-last>9000:
            t=last=e["timestamp"]; b=W((e["x"]/100,e["y"]/100)); a=at(tank,t)
            if not a: print(round((t-t0)/1000),"no tank pos"); continue
            a=W(a); br=math.atan2(a[1]-b[1],a[0]-b[0]); L=[]
            for v in echoes.values():
                if v["pos"] and v["t"]<=t+500 and t+8000<v["end"]+15000:
                    p=W(v["pos"]); off=math.degrees(math.remainder(math.atan2(p[1]-b[1],p[0]-b[0])-br,2*math.pi)); L.append((round(off),round(math.dist(p,b))))
            c=(b[0]-4992,b[1]+4850); toc=math.degrees(math.remainder(math.atan2(-c[1],-c[0])-br,2*math.pi))
            print("%4d s boss (%.0f,%.0f) %.0f yd, tank bearing %.0f, %.1f yd; centre is %.0f off;"%((t-t0)/1000,*c,math.hypot(*c),math.degrees(br),math.dist(a,b),toc)," ".join("%d@%d"%x for x in sorted(L)))
