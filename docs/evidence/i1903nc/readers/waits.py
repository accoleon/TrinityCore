"""waits.py PICKLES TREE: the wait before the draw for the pulls opened over a fight's leftover (`pull.leftover` result overlap within 3 s before the stand_plan row), which the rule
refused before. The patrol's phase comes from its distances to the tank (`patrol_yd` of the stand rows and `roamer_yd`), +-60 s round the opening; a fit over 4 yd is left out."""
import sys,math,collections as C
sys.path.insert(0,sys.argv[2]+"/docs/evidence/i1903mt/readers"); sys.path.insert(0,sys.argv[2]+"/docs/evidence/i1903mj/readers")
import patrol_replay as R, mj
TR=R.paths(sys.argv[2]); tot=C.defaultdict(float)
for P in mj.load(sys.argv[1]):
    ev=P["ev"]; at={}; eng={}
    for e in ev:
        if e[2]=="pull" and e[3]=="engaged" and e[4].get("spawn_id"): at.setdefault(e[4]["spawn_id"],(e[4]["x"],e[4]["y"])); eng.setdefault(e[4]["spawn_id"],e[0])
    over=[e[0] for e in ev if e[2]=="pull" and e[3]=="leftover" and e[4].get("result")=="overlap"]; pull=None
    for e in ev:
        d=e[4]
        if e[2]!="pull": continue
        if e[3]=="walk_plan" and d.get("result")=="planned" and d.get("gather"): pull=(e[0],d.get("order",""))
        if e[3]=="walk_plan" and d.get("result")=="planned" and d.get("gather") and e[5] and any(0<=e[0]-o<=3 for o in over):
            pack=[at[int(s.split("+")[0])] for s in d["order"].split(",") if int(s.split("+")[0]) in at]
            if not pack: continue
            own={int(s.split("+")[0]) for s in d["order"].split(",")}
            fight=next((x[4] for x in reversed(ev) if x[0]<=e[0]+.01 and x[2]=="pull" and x[3]=="chain" and x[4].get("result")=="stand_plan"),None)
            way=[(e[5],e[6])]+pack; lead=R.yards(way[:2])
            if fight and fight.get("fight_x"): way.append((fight["fight_x"],fight["fight_y"]))
            tr=[]; info=[]
            for s in (11000504,11000565):
                if s in own or eng.get(s,1e9)<e[0]: continue
                O=[(x[0],x[5],x[6],x[4].get("patrol_yd") or x[4].get("roamer_yd")) for x in ev if abs(x[0]-e[0])<60 and x[0]<eng.get(s,1e9) and x[2]=="pull" and x[3] in("stand","patrol_wait","patrol_stand") and x[4].get("spawn_id")==s and x[5] and (x[4].get("patrol_yd") or x[4].get("roamer_yd"))]
                if len(O)<3: info.append(f"{s}: no places"); continue
                T=TR[s]; best=min((sum(abs(math.dist(R.place(T,t+k*.5),(x,y))-yd) for t,x,y,yd in O)/len(O),k*.5) for k in range(int(T[-1][0]*2)))
                info.append(f"{s}: fit {best[0]:.1f} yd of {len(O)}")
                if best[0]<=4: tr.append((T,best[1]+e[0]))
            w=R.delay(way,lead,45,tr,12,True) if tr else None
            j=[(x[4]["spawn_id"],round(x[0]-e[0])) for x in ev if x[2]=="pull" and x[3]=="engaged" and x[4].get("spawn_id") in(11000504,11000565) and 0<=x[0]-e[0]<=60]
            print(P["s"],P["lv"],round(e[0]),"yards",round(R.yards(way)),"|","; ".join(info) or "patrols gone","| wait",w,"| joined",j or "-"); tot[P["s"]]+=max(0,w or 0); tot[P["s"]+" n"]+=1
print({k:v for k,v in tot.items()})
