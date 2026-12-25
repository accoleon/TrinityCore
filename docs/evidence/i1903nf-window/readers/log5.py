_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
LONG={121471,107574,365350,265187,114051,384352}
o=[]
for rid in "24953478 23351536 24460440 23320902 27648502 27677950 22537757".split():
    ref=m.resolve_ref(rid,cache()); G=m.ref_gathers(ref,8)
    for gi,g in enumerate(G):
        s=g["stand"] or g["last_contact"]; hi=min(s+300,G[gi+1]["begin"] if gi+1<len(G) else 1e9)
        F=m.ref_fighters(ref,g["begin"]-5,hi+60)
        for a in ref.players():
            for t,q,tg,e in m.ref_player_casts(ref,g["begin"],hi).get(a,[]):
                if q in LONG: o.append((round(sum(f[3](t) for f in F if f[1]<=t<f[2])/max(1,sum(f[1]<=t<f[2] for f in F)),2),round(sum(f[1]<=t<f[2] for f in F)/g["creatures"],2),q,rid,gi+1,round(t-s,1),g["creatures"]))
o.sort(); late=[x for x in o if x[5]>45]; print(len(late),"presses later than 45 s, by mean health:"); print(*late,sep="\n")
