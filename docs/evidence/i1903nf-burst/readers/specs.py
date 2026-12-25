_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')] if 'if __name__' in _s else _s)
SETS={"i1903nd":("nd.sqlite",{"24953478":"aa af ak","23351536":"ab ag al","24460440":"ac ah am","23320902":"ad ai an"}),
      "i1903nf":("nf.sqlite",{"24953478":"aa ae ai","23351536":"ab af aj","24460440":"ac ag ak","23320902":"ad ah al"})}
for W in (40,60):
    tab=defaultdict(dict); logs={}
    for r in SETS["i1903nd"][1]:
        ref=m.resolve_ref(r,cache()); s0=m.ref_gathers(ref,8)[0]["stand"]; pl=ref.players()
        for a,rows in m.ref_player_damage(ref,0,s0+W).items():
            if a in pl: logs[r,pl[a]["spec"]]=sum(x[2] for x in rows if x[0]>=s0)/W/1e3
        for n,(db,ks) in SETS.items():
            for k in ks[r].split():
                O=m.Ours("/tmp/nf/"+db); P=O.parties(20,{k})[0]; e=P.chains()[m.our_gather_chains(P,8)[0]]; s=e["stand"] or e["begin"]+40000
                for g,mm in P.members.items():
                    v=O.q("select sum(amount) from damage_done where guid=? and run_id=? and t between ? and ? and target in (select id from unit where entry>0)",g,P.run,s,s+W*1000)
                    tab[r,mm["spec"]].setdefault(n,[]).append((list(v)[0][0] or 0)/W/1e3)
    print(f"== k DPS from the first gather's stand to {W} s after it; log | i1903nd keys, median | i1903nf keys, median | median/log before -> after")
    allr=defaultdict(lambda: defaultdict(list))
    for (r,sp),d in sorted(tab.items(),key=lambda z:(z[0][1]!="Rogue-Subtlety",z[0][1],z[0][0])):
        L=logs[r,sp] or 1e-9; B,F=d["i1903nd"],d["i1903nf"]
        for n in d: allr[sp][n]+=[x/L for x in d[n]]
        f=lambda v:" ".join(f"{x:5.0f}" for x in v)+f" ,{st.median(v):5.0f}"
        print(f"{sp:20s} {r} {L:5.0f} | {f(B)} | {f(F)} | {st.median(B)/L:.2f} -> {st.median(F)/L:.2f}  ({st.median(F)/max(1e-9,st.median(B)):.2f}x)")
    print("-- median of ours/log over the spec's keys")
    for sp,d in allr.items(): print(f"{sp:20s} {len(d['i1903nd'])} keys: {st.median(d['i1903nd']):.2f} -> {st.median(d['i1903nf']):.2f}  ({st.median(d['i1903nf'])/max(1e-9,st.median(d['i1903nd'])):.2f}x), worst {min(d['i1903nd']):.2f} -> {min(d['i1903nf']):.2f}")
