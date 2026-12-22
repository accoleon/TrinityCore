
import lib,collections,math
for s,T in [("tb",336.9),("tc",667.5),("td",243.5),("td",720.8),("te",398.6),("ua",300.5),("ub",38.7),("uc",637.1),("ue",348.7),("uf",236.2),("uf",675.7),("uf",848.4)]:
    P=lib.Party(s); t,g,p,x,y=min(P.deaths,key=lambda d:abs(d[0]-T)); tk=P.gid["Tank"]
    print(f"\n== {s} {t:.1f} {P.role[g]} at ({x:.0f},{y:.0f}) killer {p['killer_name']}")
    pos=[(a,xx,yy) for a,gg,k,xx,yy,q in P.ev if gg==tk and xx and t-12<a<=t]
    for b in (10,6,3,1,0):
        c=[z for z in pos if z[0]<=t-b]
        if c: print(f"  tank -{b}s dist {math.dist(c[-1][1:],(x,y)):.0f} hp {P.health(tk,t-b):.0%}",end=";")
    print()
    ks=collections.Counter(q["source_guid"] for a,q,*_ in P.taken[g] if t-12<a<=t+.05 and not q["spell"])
    for m,n in ks.items():
        sw=[(a,P.role[gg],q["outcome"],q["original"],q["damage"]) for gg in P.role for a,q,*_ in P.taken[gg] if q["source_guid"]==m and not q["spell"] and t-14<a<=t+4]; sw.sort()
        z=P.mob[m]; print(f"  {z[4]} {m[-6:]} first seen {z[0]-t:.1f}; swings: "+" ".join(f"{a-t:+.1f}{r[:2]}{'' if d else '('+o+')'}{oo/1e3:.0f}k" for a,r,o,oo,d in sw))
        tk_d=[a for a,gg,k,_,_,q in P.ev if gg==tk and k=="damage/done" and q["target_guid"]==m]; 
        if tk_d: print(f"     tank damaged it first {tk_d[0]-t:+.1f} last before death {max([a for a in tk_d if a<=t] or [0])-t:+.1f}, n in 10 s {sum(t-10<a<=t for a in tk_d)}, amount 10s {sum(q['amount'] or 0 for a,gg,k,_,_,q in P.ev if gg==tk and k=='damage/done' and q['target_guid']==m and t-10<a<=t)/1e3:.0f}k; victim's {sum(q['amount'] or 0 for a,gg,k,_,_,q in P.ev if gg==g and k=='damage/done' and q['target_guid']==m and t-10<a<=t)/1e3:.0f}k")
        else: print("     tank never damaged it")
    th=[(round(a-t,1),q) for a,gg,k,_,_,q in P.ev if gg==g and k=="target/threat_hold" and t-8<a<=t]; print("  threat_hold rows",len(th),th[-1:] )
    print("  tank casts",[(round(a-t,1),sp) for a,sp,_ in P.casts[tk] if t-8<a<=t]); print("  victim casts",[(round(a-t,1),sp) for a,sp,_ in P.casts[g] if t-8<a<=t])
