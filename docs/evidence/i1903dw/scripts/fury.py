from echo import *
offs=collections.defaultdict(list)
for f in sorted(glob.glob("ref/*.json")):
    d,P,at,ev,echoes,fur=load(f); spec={a["id"]:a["subType"] for a in d["actors"] if a["type"]=="Player"}
    def T(i,ty): return [e["timestamp"] for e in ev if e.get("abilityGameID")==i and e["type"]==ty]
    m=T(1242860,"begincast"); 
    marks=collections.Counter(spec[e["targetID"]] for e in ev if e.get("abilityGameID")==1242869 and e["type"]=="applydebuff")
    ch=T(1243011,"cast")
    print("+%d"%d["key"],"mauls",[round((t-m[0])/1000,1) for t in m],"marks",dict(marks))
    for i,(a,b) in enumerate(fur):
        n=sum(1 for E in echoes.values() if E["t"]<a and E["end"]>=a and sum(1 for x in fur if E["t"]<x[0]<=a)<=2)
        h=[round((t-a)/1000,1) for t in T(1243408,"damage") if a<=t<=b+3000]
        who=collections.Counter(spec[e["targetID"]] for e in ev if e.get("abilityGameID")==1243408 and e["type"]=="damage" and a<=e["timestamp"]<=b+3000)
        print("   fury at %.1f echoes %d dur %.1f hits %s %s next maul +%s"%((a-m[0])/1000,n,(b-a)/1000,h,dict(who),next((round((t-b)/1000,1) for t in m if t>b),None)))
