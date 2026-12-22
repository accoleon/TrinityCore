import tl,json,pickle
P=tl.P; from collections import Counter
NM={244941:"Berry",245750:"Berry",245716:"Apple",245638:"Salmon",245698:"Salmon",245821:"urn"}
for s,p in sorted(P.items()):
    k={d["spawn_id"]:t for t,d in p["kill"]}
    e=max([k.get(x,0) for x in tl.R12]); p12=e
    print(s,p["level"],"r12 dead",round(e),"boss",round(p["boss"] or 0),"stretch",round((p["boss"] or 0)-e))
    L=[]
    for t,g,p_ in tl.c.execute("select t,guid,payload from event where run_id=50 and feature='gate' and type='use' and guid in (%s) and t>=? order by t"%",".join(map(str,p["members"])),(p["t0"],)):
        d=json.loads(p_); t=(t-p["t0"])/1000
        if t>(p["boss"] or 1e9)+5: break
        if d["result"]!="used": L.append(f"{t:.0f}:{d['result']}"); continue
        L.append(f"{t:.0f}:{NM.get(d['use_entry'],d['use_entry'])}{str(d['spawn'])[-3:]}/{tl.names[g][:2]}{'e' if d['errand'] else ''}{'!' if 'refused' in d['summary'] else ''}")
    print("   "," ".join(L))
