"""grips.py RUN...: the tank's Death Grip and Gorefiend's Grasp: seconds after the gather's last first hit (negative: the draw still goes on), living creatures, the next damage the tank does to the gripped one (its target), per key totals; both sides."""
import sys
KS=sys.argv[1:]; src=open("tanksec.py").read().split("tot=C.")[0]; sys.argv=["x",*KS]; exec(src)
B=C.defaultdict(C.Counter); N=C.Counter()
for K in KS:
    d=load(K); side="ours" if len(K)==2 else "ref"; N[side]+=1; G=gathers(d); real=[u for u in d["units"] if u["real"] and not u["touch"]]
    for t,m,x in d["casts"]:
        if m!=d["tank"]: continue
        n=d["abil"].get(str(x),str(x)); n={"49576":"Death Grip","108199":"Gorefiend's Grasp"}.get(n,n)
        if n not in("Death Grip","Gorefiend's Grasp"): continue
        boss=any(b[0]<=t<=(b[1] or 0) for b in d["boss"].values()); live=sum(u["start"]<t<(u["death"] or 9e9) for u in real)
        g=[us for us in G if us[0]["start"]-10<=t]; us=g[-1] if g else None
        w="boss" if boss else "no gather" if not us else "in the draw" if t<us[-1]["start"] else "0-5 s after the last hit" if t<us[-1]["start"]+5 else "5-15 s after" if t<us[-1]["start"]+15 else "later"
        B[side][n+": "+w]+=1
        if side=="ref" and "Grasp" in n: print(K,f"{t:.0f} {n} {w}, living {live}, gather {us[0]['start']:.0f}-{us[-1]['start']:.0f} of {len(us)}")
for s in B:
    print(s,N[s],"keys, casts a key")
    for k,v in sorted(B[s].items()): print(f"   {v/N[s]:5.1f} {k}")
