_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
import math,bisect
TH={102558:"Incarnation",204066:"LunarBeam",31884:"Wings",378081:"NSwift",200183:"Apotheosis",10060:"PI",432459:"Armaments",50334:"Berserk",132578:"Niuzao",325153:"Keg"}
def near(L,t):
    i=bisect.bisect_left([x[0] for x in L],t); b=[L[j] for j in(i-1,i) if 0<=j<len(L) and abs(L[j][0]-t)<=2]
    return min(b,key=lambda r:abs(r[0]-t)) if b else None
far=[];ef=[]
for rid in "24953478 23351536 24460440 23320902 27648502 27677950 22537757".split():
    ref=m.resolve_ref(rid,cache()); pl=ref.players(); act,_=ref.master(); pos=ref.positions(); tk=ref.by_role("tank")[0]
    for gi,g in enumerate(m.ref_gathers(ref,8)[:4]):
        s=g["stand"] or g["last_contact"]; lo=g["begin"]
        try: F=m.ref_fighters(ref,lo-5,s+60)
        except BaseException: continue
        D=m.ref_player_damage(ref,lo-5,s+45); CC=m.ref_player_casts(ref,lo-5,s+45)
        th=[]
        for a,p in pl.items():
            for t,q,tg,e in CC.get(a,[]):
                if q in TH and s-15<t<s+25: th.append(f"{TH[q]}@{t-s:+.1f}[{sum(f[1]<=t<f[2] for f in F)} in, {sum(t<f[1]<=g['last_contact']+1 for f in F)} later]")
        first=[t for a in pl for t,q,tg,e in CC.get(a,[]) if q in(121471,107574,365350,265187,114051) and t>lo]
        if gi<2: print(rid,gi+1,"first dealer cooldown",round(min(first)-s,1) if first else None,"| tank/healer:"," ".join(th))
        if not first: continue
        b=min(first)
        for a,p in pl.items():
            if a in ref.by_role("tank") or a in ref.by_role("healer"): continue
            ds=[]
            for i in range(0,20):
                x,y=near(pos.get(f"{a}.0",[]),b+i),near(pos.get(f"{tk}.0",[]),b+i)
                if x and y: ds.append(math.hypot(x[1]-y[1],x[2]-y[2]))
            aim=Counter=__import__("collections").Counter(act.get(tg if isinstance(tg,int) else -1,{}).get("name","?") for t,q,tg,e in CC.get(a,[]) if b<=t<b+20)
            if ds: far.append((max(ds),sorted(ds)[len(ds)//2],rid,gi+1,p["spec"])); ef.append((rid,gi+1,p["spec"],dict(aim.most_common(5))))
far.sort(reverse=True)
print(len(far),"dealer windows of 20 s; seconds' max distance to the tank over 25 yd:",sum(f[0]>25 for f in far),"over 40:",sum(f[0]>40 for f in far)); print(*far[:14],sep="\n  ")
print(*[e for e in ef if "Subt" in e[2] or any("Effigy" in k for k in e[3])][:24],sep="\n  ")
