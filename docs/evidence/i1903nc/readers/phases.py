"""phases.py PICKLES TREE: the mean wait of the overlap openings that no row places a patrol for, over every place of the patrol's walk (11000565 and 11000504 where not pulled or killed yet)."""
import sys,math,collections as C
sys.path.insert(0,sys.argv[2]+"/docs/evidence/i1903mt/readers"); sys.path.insert(0,sys.argv[2]+"/docs/evidence/i1903mj/readers")
import patrol_replay as R, mj
TR=R.paths(sys.argv[2]); sums={}
for P in mj.load(sys.argv[1]):
    ev=P["ev"]; at={}; eng={}; tot=0; n=0; worst=0
    for e in ev:
        if e[2]=="pull" and e[3]=="engaged" and e[4].get("spawn_id"): at.setdefault(e[4]["spawn_id"],(e[4]["x"],e[4]["y"])); eng.setdefault(e[4]["spawn_id"],e[0])
    over=[e[0] for e in ev if e[2]=="pull" and e[3]=="leftover" and e[4].get("result")=="overlap"]
    for e in ev:
        d=e[4]
        if not(e[2]=="pull" and e[3]=="walk_plan" and d.get("result")=="planned" and d.get("gather") and e[5] and any(0<=e[0]-o<=3 for o in over)): continue
        ids=[int(s.split("+")[0]) for s in d["order"].split(",")]; pack=[at[i] for i in ids if i in at]
        if not pack: continue
        way=[(e[5],e[6])]+pack; lead=R.yards(way[:2]); n+=1
        for s in (11000504,11000565):
            if s in ids or eng.get(s,1e9)<e[0]: continue
            W=[max(0,R.delay(way,lead,45,[(TR[s],ph)],12,True)) for ph in range(0,int(TR[s][-1][0]),4)]; m=sum(W)/len(W); tot+=m; worst=max(worst,max(W))
    print(P["s"],P["lv"],"overlap openings",n,"mean wait, s a key",round(tot,1),"longest",worst)
