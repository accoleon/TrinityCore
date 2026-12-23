"""ways.py DIR: per pull brought to a fight: seconds the fight had run, creatures it leaves behind, straight distance, planned way (waypoints), seconds of the draw, the creatures that joined off the pack until the chain ended, deaths within 60 s."""
import sys,os,pickle,math,re
for fn in sorted(os.listdir(sys.argv[1])):
    P=pickle.load(open(sys.argv[1]+"/"+fn,"rb")); ev=P["ev"]; tank=next(g for g,m in P["mem"].items() if m in("Blood","Brewmaster"))
    pos=[(s,x,z) for s,g,f,y,d,x,z in ev if g==tank and x is not None]; at=lambda t:max((p for p in pos if p[0]<=t),key=lambda p:p[0],default=pos[0])[1:]
    for i,(s,g,f,y,d,x,z) in enumerate(ev):
        if not(f=="pull" and y=="leftover" and d.get("result")=="overlap"): continue
        eng=max((e[0] for e in ev[:i] if e[2]=="pull" and e[3]=="engaged" and e[4].get("in_pack")),default=0)
        way=None;app="";end=s+40;joined=[];target=None
        for t,h,f2,y2,q,_,_ in ev[i:]:
            if t>s+60: break
            if f2=="pull" and y2=="approach" and way is None and t<s+2 and q.get("waypoints") is not None:
                pts=[(float(a),float(b)) for a,b in re.findall(r"\((-?[\d.]+),(-?[\d.]+),",q["waypoints"])]; p=at(t); app=q["result"]
                way=0
                for w in pts: way+=math.dist(p,w); p=w
            if f2=="pull" and y2=="chain" and q.get("result") in("gathered","stand") and t>s+3: end=t; break
            if f2=="pull" and y2=="leftover" and q.get("result") in("joined","no_pull","dead","fight_death","overlap_long"): end=t; break
        walked=0;pp=None
        for a,b,c in pos:
            if s<=a<=end:
                if pp: walked+=math.dist(pp,(b,c))
                pp=(b,c)
        joined=[q["name"][:7]+str(q["spawn_id"])[-3:] for t,h,f2,y2,q,_,_ in ev if s<t<=end and f2=="pull" and y2=="engaged" and not q.get("in_pack") and q.get("spawn_id")]
        dead=[P["mem"].get(h,"?")[:4] for t,h,f2,y2,q,_,_ in ev if s<t<=s+60 and f2=="damage" and y2=="taken" and q.get("killed")]
        print("%s %.0f pull %s boss %s after %.1f s | left %d beside %d | straight %.0f way %s %s | drew %.0f s walked %.0f | joined %s | dead %s"%(P["s"],s,d["route_pull"],d["boss"],s-eng,d["creatures"],d["beside"],d["beside_yd"],way and round(way),app,end-s,walked,joined,dead))
