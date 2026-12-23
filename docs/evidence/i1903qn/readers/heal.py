import sys,json; sys.path.insert(0,'r'); import mj,collections as C,keys
R=json.load(open('ref.json')); a,b=237.3,491.1
W=["Blood","Holy","Arms","Elemental","Subtlety"]
def pr(l,h,T,casts):
    s=C.Counter(); tg=C.Counter()
    for w,t,sp,am in h: s[w]+=am; tg[t]+=am
    print(f"{l:16} {T:.0f}s heal by",{w[:4]:round(s[w]/T/1e3,1) for w in W+[None] if s[w]} if 0 else {str(w)[:4]:round(v/T/1e3,1) for w,v in s.items()},"sum %.1f"%(sum(s.values())/T/1e3),"on",{str(w)[:4]:round(v/T/1e3,1) for w,v in tg.items()})
    q=C.Counter()
    for w,t,sp,am in h:
        if w=="Holy" : q[sp]+=am
    print("     Holy k/s", [(k,round(v/T/1e3,1)) for k,v in q.most_common(14)])
    print("     Holy casts/min",[(k,round(v/T*60,1)) for k,v in casts.most_common(22)])
h=[(r[1],r[2],r[3],r[4]) for r in R['heal'] if a<=r[0]<=b and r[2]]
pr("log",h,b-a,C.Counter(r[2] for r in R['casts'] if r[1]=="Holy" and a<=r[0]<=b))
for s in ("qf","no","po"):
    for P in mj.load("h/"+s):
        if P['lv']!=24: continue
        died=keys.build(P)['died']
        for e in P['enc']:
            if e[0]!="The Hoardmonger" or e[2]-e[1]<100: continue
            f=min([t for t,g in died if e[1]<=t<=e[2]]+[e[2]]); f=e[2] if e[3]=='kill' else max(f,min([t for t,g in died if e[1]<=t<=e[2] and P['mem'][g]=="Holy"]+[e[2]]))
            m=P['mem']; h=[]
            for x in P['ev']:
                if not e[1]<=x[0]<=f: continue
                d=x[4]
                if x[2]=='heal' and x[3]=='done':
                    tg=int(d['target_guid'].split('-')[-1],16) if d.get('target_guid') else None
                    if tg in m: h.append((m.get(x[1]),m[tg],d['spell'],d.get('effective') or 0))
                if x[2]=='damage' and x[3]=='taken' and d.get('absorbed'): h.append(("absorb",m[x[1]],0,d['absorbed']))
            hl=next(g for g in m if m[g]=="Holy")
            pr(f"{s} {P['s']} {e[3]}",h,f-e[1],C.Counter(x[4]['spell'] for x in P['ev'] if x[1]==hl and e[1]<=x[0]<=f and (x[2],x[3])==('rotation','cast_verified')))
