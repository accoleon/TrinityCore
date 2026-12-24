import importlib.machinery,importlib.util,sys,collections,math
sys.dont_write_bytecode=True
l=importlib.machinery.SourceFileLoader("mpc","tools/mplus-compare/mplus-compare"); m=importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc",l)); sys.modules["mpc"]=m; l.exec_module(m)
S={'478':(4297,-4982),'453':(4309,-5179),'479':(4348,-5170),'469':(4115.5,-5127),'492':(4124,-5115),'458':(4219,-5088),'498':(4248,-5169.5),'480':(4349,-5016)}
for rid in "26968381 26019547 26582959 26976463 27177711 27217303 27263458".split():
    ref=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); pl=ref.players(); print('==',rid)
    pos=collections.defaultdict(list)
    for kind in ("Casts","DamageDone","Healing","Buffs"):
        try: E=ref.events(kind,"Friendlies")
        except Exception: continue
        for e in E:
            t=ref.fs(e["timestamp"])
            if t<290 and e.get('x') is not None:
                who=e.get("sourceID") if e.get("resourceActor",1)==1 else e.get("targetID")
                if who in pl: pos[who].append((t,e['y']/100,-e['x']/100))
    for p,v in pos.items():
        v.sort(); out=[]
        for s,(x,y) in S.items():
            near=[(t,math.hypot(a-x,b-y)) for t,a,b in v if math.hypot(a-x,b-y)<16]
            if near and s in('458','498','480'): out.append(f"{s}: {near[0][0]:.0f}-{near[-1][0]:.0f} min {min(n[1] for n in near):.0f}yd")
        r=[(round(t),round(a),round(b)) for t,a,b in v if 185<t<262]
        print('  ',pl[p]['spec'],out); 
        q=[];lt=-9
        for z in r:
            if z[0]-lt>=4: q.append(z); lt=z[0]
        print('      ',q)
