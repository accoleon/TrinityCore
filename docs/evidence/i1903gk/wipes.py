
import lib,collections
for s,a0,a1 in (("tc",282,330),("td",240,330)):
    P=lib.Party(s); print("==",s)
    for t in range(a0,a1,6):
        M=P.mobs(t); c=collections.Counter(q[4].split()[-1] for _,q in M); d=collections.Counter(); dm=0
        for g,r in P.role.items():
            for a,q,*_ in P.taken[g]:
                if t<=a<t+6: d[lib.SP.get(q["spell"],str(q["spell"])) if q["spell"] else "melee", "T" if r=="Tank" else "o"]+=q["damage"]
        for a,g,k,x,y,q in P.ev:
            if t<=a<t+6 and k=="damage/done" and q["target_guid"].startswith("Crea"): dm+=q["amount"] or 0
        h=sum(q["effective"] for g in P.role for a,b,q in P.heals[g] if t<=a<t+6 and P.role.get(b)=="Resto")
        print(t,dict(c),"hp "+" ".join(f"{r[0]}{r[1]}{P.health(g,t):.0%}{'' if P.alive(g,t) else 'X'}" for g,r in P.role.items()),"dmg/s",round(dm/6e3),"k heal/s",round(h/6e3),"k; taken k/s",{f"{k[0]}/{k[1]}":round(v/6e3) for k,v in d.most_common(5)})
    for a,g,k,x,y,q in P.ev:
        if a0-25<a<a1 and k in("pull/capacity","pull/leftover") and q.get("result") in("decide","outcome","overlap","joined","ahead"): print("  ",round(a,1),k,{z:v for z,v in q.items() if z in("result","chosen","beside","route_pulls","chain","proj_kill_s","why","creatures","forced","route_pull","deaths","fighting")})
        if a0-25<a<a1 and k=="pull/engaged" : pass
    en=collections.Counter()
    for m,q in P.mob.items():
        if a0-60<q[0]<a1: en[int(q[0]//5)*5,q[4].split()[-1]]+=1
    print("  first contacts by 5 s:",sorted(en.items())); print("  cds:",[(round(a),P.role[g],lib.GROUP[sp][0]) for g in P.role for a,sp,_ in P.casts[g] if sp in lib.GROUP and a0-60<a<a1]); print("  deaths",[(round(d[0],1),P.role[d[1]]) for d in P.deaths if a0-5<d[0]<a1+10])
