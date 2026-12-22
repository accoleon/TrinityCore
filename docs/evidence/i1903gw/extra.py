from lib import *
F=load()
for f in F:
    if f["level"]!=24 or f["d"]["chosen"]<8 or f["o"]["outcome"]=="overlapped": continue
    end=f["deaths"][0][0] if f["deaths"] else f["o"]["fight_s"]
    L=collections.Counter(NAME.get(l[2],l[2]) for l in f["life"].values() if l[0]<=end and (l[2] in NAME))
    late=sorted((round(l[0]),NAME[l[2]]) for l in f["life"].values() if l[2] in NAME and l[2]!=245567 and l[0]<=end)[-3:]
    ef=sorted(round(l[0]) for l in f["life"].values() if l[2]==245567 and l[0]<=end)
    print(f["party"],round(f["tkey"]),"ch",f["d"]["chosen"],"met",sum(L.values()),"effigies",ef,"last three",late,"stand",f["o"].get("draw_s"),"death",[round(x) for x,_ in f["deaths"][:1]],"patrols",f["d"].get("patrols"),"routes",f["d"]["route_pulls"][:40],f["d"]["candidates"][-60:])
H=[l[3] for f in F for l in f["life"].values() if l[2]==245567 and l[4] and f["level"]==24]; print("effigy damage to kill +24",[round(x/1e6,2) for x in sorted(H)[::max(1,len(H)//8)]],len(H))
D=[l[1]-l[0] for f in F for l in f["life"].values() if l[2]==245567 and l[4]]; D.sort(); print("effigy life s",[round(D[int(len(D)*q)],1) for q in(.1,.5,.9)])
g=[]
for f in F:
    ef=sorted(l[0] for l in f["life"].values() if l[2]==245567); sp=[l for l in f["life"].values() if l[2]==245855]
    if len(sp)==1 and ef: g.append((round(ef[0]-sp[0][0],1),[round(b-a) for a,b in zip(ef,ef[1:])]))
print("one Spirit: first Effigy after the Spirit's first contact, then gaps",g[:40])
