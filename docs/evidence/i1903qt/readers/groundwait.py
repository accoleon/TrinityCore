"""groundwait.py PICKLES: at each hold of the walk (`Group.prep` hold, detail walk) out of combat, the seconds in which a member's walk to its follow stop
was held at the rim of lasting ground (`avoid.hazard` walk_hold), and that member's yards to the tank."""
import sys,json,math,collections as C
sys.path.insert(0,'/tmp/qt/docs/evidence/i1903qf/readers'); import mj,keys
for P in mj.load(sys.argv[1]):
    o=keys.build(P); cls=o['cls']; tk=next(g for g in P['mem'] if mj.role(P['mem'][g])=='tank'); pos={}; H=[]; W=[]
    for e in P['ev']:
        if e[1] in P['mem'] and e[5] is not None: pos[e[1]]=(e[5],e[6])
        d=e[4]
        if e[1]==tk and e[2]=='controller' and e[3]=='order' and d.get('kind')=='prep' and d.get('step')=='hold' and d.get('detail')=='walk' and d.get('state') not in('issued','accepted'): H.append((e[0]-d['age_ms']/1000,e[0]))
        if e[2]=='avoid' and e[3]=='hazard' and d.get('what')=='walk_hold' and tk in pos: W.append((e[0],P['mem'].get(e[1],'-'),d['held_ms'],math.dist(pos[e[1]],pos[tk])))
    tot=0
    for a,b in H:
        w=[x for x in W if a<=x[0]<=b+.5]
        if not w or b-a<2: continue
        s=set(); 
        for t,_,h,_y in w: s|={i for i in range(int(t),int(t+2)) if a<=i<b and i<len(cls) and cls[i] in('walk','wait')}
        tot+=len(s); print(P['s'],P['lv'],round(a),round(b-a,1),'s, held by ground',len(s),'s',sorted({(m,round(y)) for _,m,_h,y in w})[:4])
    print(P['s'],P['lv'],'total',tot)
