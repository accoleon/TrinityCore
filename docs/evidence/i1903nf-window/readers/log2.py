_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
# all gathers of all stored +20 logs: dealers' long cooldowns
import statistics as st
LONG={121471:"Blades",107574:"Avatar",365350:"ArcSurge",265187:"Tyrant",114051:"Ascend",384352:"DoomW"}
HASTE={2825,32182,80353,390386,264667}
sh=[];hp=[];rows=[];hs=[]
for rid in "24953478 23351536 24460440 23320902 27648502 27677950 22537757".split():
    try: ref=m.resolve_ref(rid,cache())
    except Exception as e: print(rid,repr(e)[:80]); continue
    pl=ref.players(); G=m.ref_gathers(ref,8)
    for gi,g in enumerate(G):
        s=g["stand"] or g["last_contact"]; lo=g["begin"]; hi=s+45
        if gi+1<len(G): hi=min(hi,G[gi+1]["begin"])
        try: F=m.ref_fighters(ref,lo-5,hi+60)
        except BaseException: continue
        D=m.ref_player_damage(ref,lo-5,hi)
        for a,p in pl.items():
            for t,q,tg,e in m.ref_player_casts(ref,lo,hi).get(a,[]):
                fi=[f for f in F if f[1]<=t<f[2]]; later=sum(1 for f in F if t<f[1]<=g["last_contact"]+1)
                if q in HASTE: hs.append((rid,gi+1,round(t-s,1),len(fi),later))
                if q in LONG and fi:
                    n=len({d[5] for d in D.get(a,[]) if t<=d[0]<=t+3})
                    h=sum(f[3](t) for f in fi)/len(fi); low=sum(f[3](t)<.2 for f in fi)/len(fi)
                    rows.append((round(n/max(1,len(fi)+later),2),round(h,2),round(low,2),LONG[q],rid,gi+1,round(t-s,1),len(fi),later))
a=sorted(r[0] for r in rows); b=sorted(r[1] for r in rows); l=sorted(r[2] for r in rows)
q=lambda v,p:v[int(p*(len(v)-1))]
print(len(rows),"presses; struck share of present+undrawn p10/p25/p50",q(a,.1),q(a,.25),q(a,.5)," mean health p0/p10/p25/p50",b[0],q(b,.1),q(b,.25),q(b,.5)," share under 20% health p50/p90/max",q(l,.5),q(l,.9),l[-1])
print("lowest health",*sorted(rows,key=lambda r:r[1])[:8],sep="\n  "); print("lowest share",*sorted(rows)[:10],sep="\n  "); print("haste at a gather (from stand, present, later)",hs)
