"""bound.py PICKLES REF.json: what a larger Bot.Dungeon.OverlapPullYards would open on the +20 keys. Per pull refused only as too far at a distance within the bound: the seconds from
that refusal to the end of the fight then under way = the most the pull could have started earlier; the walk to it and its creatures, and the end of that fight's danger is not judged here."""
import sys,re,json,collections as C
import mj,keys,ref
res=C.defaultdict(lambda:C.defaultdict(float)); way=None
for P in mj.load(sys.argv[1]):
    if P["lv"]!=20: continue
    o=keys.build(P); F=o["fights"]; way=ref.way(keys.route(P)); eng={}
    for r,v in o["pulls"].items(): eng[r]=min(x[0] for x in v)
    for B in(150,175):
        seen=set()
        for s,g,f,y,d,x,z in P["ev"]:
            if f!="pull" or y!="leftover": continue
            m=re.search(r"(\d+):far",str(d.get("why") or ""))
            if not m: continue
            n=int(m.group(1)); yd=d["beside_yd"]
            if n in seen or not 120<yd<=B or eng.get(n,0)<s: continue
            seen.add(n); te=next((b for a,b in F if a-1<=s<=b+1),s); te=min(te,eng.get(n,te))
            res[B][P["s"]]+=te-s
            if B==175: print(P["s"],"pull",n,"refused at %.0f, %.0f yd; that fight ends %.0f, the pull began %.0f; %.0f s earlier at most, walk %.0f s"%(s,yd,te,eng.get(n,-1),te-s,yd/7))
for B,v in res.items(): print("bound",B,{k:round(x) for k,x in v.items()},"mean of five",round(sum(v.values())/5))
