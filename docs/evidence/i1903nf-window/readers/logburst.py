_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
import math,bisect
# logs: each of the first three gathers. creatures contacted, first strike on each, cooldown presses, creatures struck within 2.5 s after each press, creatures joining after it, health left
MAJ={121471:"Blades",280719:"SecTec",107574:"Avatar",227847:"Bladestorm",446035:"Bladestorm",167105:"CSmash",365350:"ArcSurge",321507:"Touch",265187:"Tyrant",1276467:"?",114051:"Ascend",384352:"DoomW",51533:"FeralS",191427:"Meta",260402:"DTap",333957:"FS"}
for rid in sys.argv[1:]:
    ref=m.resolve_ref(rid,cache()); pl=ref.players(); G=m.ref_gathers(ref,8)
    act,_=ref.master()
    for gi,g in enumerate(G[:3]):
        lo=g["begin"]; hi=(G[gi+1]["begin"] if gi+1<len(G) else g["stand"] or lo+30)+60; hi=min(hi,(g["stand"] or lo)+75)
        F=m.ref_fighters(ref,lo-5,hi+60); D=m.ref_player_damage(ref,lo-5,hi)
        print(f"## {rid} gather {gi+1} contact {g['contact']} last contact {g['last_contact']} stand {g['stand']} creatures {g['creatures']}")
        sp=[(round(f[1],1),round(f[2],1)) for f in F if "Spirit of Hunger" in f[0] and lo-5<=f[1]<=hi]
        print("   Spirit in fight:",sp)
        for a,p in pl.items():
            o=[]
            for t,s,tg,e in m.ref_player_casts(ref,lo-5,hi).get(a,[]):
                if s not in MAJ: continue
                n=len({d[5] for d in D.get(a,[]) if t-.1<=d[0]<=t+2.5})
                fi=[f for f in F if f[1]<=t<f[2]]; later=sum(1 for f in F if t<f[1]<=t+15); hp=sum(f[3](t) for f in fi)/max(1,len(fi))
                o.append(f"{MAJ[s]}@{t-(g['stand'] or lo):+.1f}[{n} of {len(fi)}, {later} later, hp {hp:.2f}]")
            if o: print("  ",p["spec"],"; ".join(o[:7]))
