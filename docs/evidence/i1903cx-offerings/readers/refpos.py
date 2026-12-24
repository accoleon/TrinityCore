import importlib.machinery,importlib.util,sys,collections
sys.dont_write_bytecode=True
l=importlib.machinery.SourceFileLoader("mpc","tools/mplus-compare/mplus-compare"); m=importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc",l)); sys.modules["mpc"]=m; l.exec_module(m)
# wcl x = -y*100 ; y = x*100 (map 2825)
for rid in sys.argv[1:]:
    ref=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); pl=ref.players(); a,ab=ref.master()
    print('=====',rid)
    pos=collections.defaultdict(list); eng={}; last={}; ev=[]
    for kind,who in (("Casts","Friendlies"),("DamageDone","Friendlies"),("DamageTaken","Friendlies")):
        try: E=list(ref.events(kind,who))
        except Exception as e: print(kind,str(e)[:100]); continue
        for e in E:
            t=ref.fs(e["timestamp"])
            if t>300: continue
            if kind=="DamageDone" and e.get("targetID") not in pl:
                k=(e.get("targetID"),e.get("targetInstance",1)); eng.setdefault(k,t); last[k]=t
            if e.get('x') is not None and (e.get("resourceActor") in(1,None)) and e.get("sourceID") in pl and kind!="DamageTaken": pos[e["sourceID"]].append((t,e['x'],e['y']))
            if kind=="Casts" and e.get("abilityGameID") in (1239001,1239300,1239490,1239091,1271538) : ev.append((t,e))
    n=lambda k:(a.get(k[0]) or {}).get('name') if isinstance(a.get(k[0]),dict) else str(a.get(k[0]))
    g=collections.OrderedDict()
    for k,t in sorted(eng.items(),key=lambda z:z[1]): g.setdefault(int(t//5)*5,[]).append(f"{n(k)[:12]}({last[k]:.0f})")
    for t,v in g.items(): print('  eng',t,len(v),', '.join(v)[:230])
    ids=collections.Counter()
    for e in ref.events("Casts","Friendlies"):
        s=e.get("abilityGameID")
        if s and 1238500<=s<=1240500 and ref.fs(e["timestamp"])<300: ids[(s,str(ab.get(s))[:60],e['type'])]+=1
    print('  ids',dict(ids))
    for t,e in ev:
        if e['type']!='begincast' : continue
        p=pos[e['sourceID']]; q=min(p,key=lambda z:abs(z[0]-t)) if p else None
        alive=sum(1 for k in eng if eng[k]<=t<last[k])
        print('  %6.1f %-20s %s near (%.0f,%.0f) dt %.1f  fighting %d'%(t,pl[e['sourceID']]['spec'],e['abilityGameID'],q[2]/100 if q else 0,-q[1]/100 if q else 0,q[0]-t if q else 0,alive))
