"""Distance of every reference player from every settled Echo of Nalorakk; Spectral Slash applications."""
import json,glob,collections,bisect,math,statistics as st
W=lambda e:(e["x"]/100,e["y"]/100)
def load(f):
    d=json.load(open(f)); P=set(d["players"]); pos=collections.defaultdict(dict)
    for k in("taken","pcast","heal","boss","bossf"):
        for e in d[k]:
            if e.get("x") is None or (e["x"]==0 and e["y"]==0): continue
            a=e.get("sourceID") if e.get("resourceActor")==1 else e.get("targetID")
            if a in P: pos[a][e["timestamp"]]=W(e)
    pos={a:sorted(v.items()) for a,v in pos.items()}
    ts={a:[t for t,_ in v] for a,v in pos.items()}
    def at(a,t,maxgap=1500):
        if a not in ts: return None
        L=ts[a]; i=bisect.bisect_left(L,t)
        lo=pos[a][i-1] if i>0 else None; hi=pos[a][i] if i<len(L) else None
        if hi and hi[0]==t: return hi[1]
        if lo and hi and hi[0]-lo[0]<=maxgap*2:
            f=(t-lo[0])/(hi[0]-lo[0]); return (lo[1][0]+f*(hi[1][0]-lo[1][0]),lo[1][1]+f*(hi[1][1]-lo[1][1]))
        for c in(lo,hi):
            if c and abs(c[0]-t)<=250: return c[1]
        return None
    ev=sorted(d["boss"],key=lambda e:e["timestamp"])
    echoes={}
    for e in ev:
        if e["type"]=="summon" and e.get("abilityGameID")==1242953:
            k=(e["targetID"],e.get("targetInstance",1)); echoes[k]={"t":e["timestamp"],"bearer":e["sourceID"],"pos":None}
    for e in ev:
        if e["type"]=="cast" and e.get("abilityGameID")==1242976 and e.get("x"):
            k=(e["sourceID"],e.get("sourceInstance",1))
            if k in echoes: echoes[k]["pos"]=W(e); echoes[k]["cast"]=True
    for k,v in echoes.items():
        if v["pos"] is None: v["pos"]=at(v["bearer"],v["t"]+100) 
    fur=[];o=None
    for e in ev:
        if e.get("abilityGameID")==1243002:
            if e["type"]=="applybuff": o=e["timestamp"]
            elif e["type"]=="removebuff" and o: fur.append((o,e["timestamp"])); o=None
    if o: fur.append((o,d["win"][1]))
    for v in echoes.values():
        n=[f for f in fur if f[0]>v["t"]]; v["end"]=n[1][0] if len(n)>1 else d["win"][1]; v["furies"]=fur
    return d,P,at,ev,echoes,fur
if __name__=="__main__":
    for f in sorted(glob.glob("ref/*.json")):
        d,P,at,ev,echoes,fur=load(f); t0=min(e["timestamp"] for e in ev if e.get("abilityGameID")==1242860)
        spec={a["id"]:a["subType"] for a in d["actors"] if a["type"]=="Player"}
        for e in ev:
            if e.get("abilityGameID")==1255577 and e["type"] in("applydebuff","applydebuffstack"):
                k=(e["sourceID"],e.get("sourceInstance",1)); E=echoes.get(k); p=at(e["targetID"],e["timestamp"])
                dist=math.dist(p,E["pos"]) if p and E and E["pos"] else None
                traj=[]
                if E and E["pos"]:
                    for dt in(-2000,-1500,-1000,-500,0,500,1000):
                        q=at(e["targetID"],e["timestamp"]+dt); traj.append(round(math.dist(q,E["pos"]),1) if q else None)
                print(d["key"],f"t={(e['timestamp']-t0)/1000:.1f} age={(e['timestamp']-E['t'])/1000 if E else '?'} {spec.get(e['targetID'])} bearer={E and E['bearer']==e['targetID']} inFury={any(a<=e['timestamp']<=b for a,b in fur)} dist={dist} traj{traj}")
