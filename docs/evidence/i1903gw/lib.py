import pickle,collections,statistics as st,math
NAME={241808:"Matriarch",241809:"Yearling",245855:"Spirit",241813:"Gatherer",241814:"Tender",241816:"Striker",245752:"berry",245567:"Effigy"}
def load(sets=("pr1","w1","w2")):
    F=[]
    for k in sets: F+=pickle.load(open(f"/tmp/gw/g_{k}.pkl","rb"))
    rank=collections.defaultdict(list)
    for f in F:
        k=(f["key"][0],f["level"])
        if f["key"] not in rank[k]: rank[k].append(f["key"])
    for f in F:
        f["half"]=rank[f["key"][0],f["level"]].index(f["key"])%2; f["tank"]=next(m for m,r in f["role"].items() if r=="t")
        f["party"]=f["key"][0]+":"+f["tank"][-2:]; f["seed"]=f["d"]["d1"]/f["d"]["damage_mult"]
        f["seeds"]={x.split(":")[0]:float(x.split(":")[1].split("k")[0])*1e3 for x in f["d"]["seed_damage"].split()}
    return F
def pace(n,a,sec,lust,burst,gain=1.0):
    if n<=0: return 0
    return (n**a)*(1.3 if lust and 0<=sec<40 else 1)*(1 if sec<0 else (1+gain*(burst if sec<20 else .34))/(1+gain*.34))
