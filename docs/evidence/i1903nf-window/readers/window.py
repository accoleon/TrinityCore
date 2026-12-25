_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
# per key: the first gather's last stand, the gathered pack, the first dealer order and press, creatures under the first Secret Technique
MAJ={121471:"Shadow Blades",280719:"Secret Technique",107574:"Avatar",227847:"Bladestorm",167105:"Colossus Smash",365350:"Arcane Surge",114051:"Ascendance",265187:"Demonic Tyrant"}
HIT={282449,280720,1269560}
KEYS={"24953478":"aa ae ai","23351536":"ab af aj","24460440":"ac ag ak","23320902":"ad ah al"}
O=m.Ours(sys.argv[1]); print("key | last stand | pack gathered | first dealer order | first major press | first Secret Technique | creatures | log's | ratio | presses before the pack")
for r,ks in KEYS.items():
    T=ref_tl(r); c=[x for x in T["C"] if x[1]==280719 and x[0]>-15][0][0]; L=len({d[4] for d in T["D"] if d[1] in HIT and c-.1<=d[0]<=c+1.5})
    for k in ks.split():
        P=O.parties(20,{k})[0]; S=P.start; gs=",".join(map(str,P.members)); r1=lambda t:"-" if t is None else f"{(t-S)/1000:.1f}"
        cid=m.our_gather_chains(P,8)[0]; stands=[t for t,g,d in P.chain if d.get("result")=="stand" and d.get("chain")==cid]
        tank=P.tank(); healers={g for g,x in P.members.items() if x["role"]=="healer"}
        W=[(t,json.loads(p)) for t,p in O.q(f"select t,payload from event_row where guid in ({gs}) and type='burst_window' and t between ? and ? order by t",S,S+121000)]
        op=[(t,d) for t,d in W if d["result"]=="opened" and d["anchor"]=="stand"]
        o0=[t for (t,) in O.q(f"select min(t) from event_row where guid in ({gs}) and guid!=? and guid not in ({','.join(map(str,healers)) or 0}) and type='order' and payload like '%\"kind\":\"burst\"%' and payload like '%\"state\":\"issued\"%' and payload not like '%\"action\":\"haste\"%' and t between ? and ?",tank,S,S+121000)][0]
        pr=[]
        for g in P.members:
            if g==tank or g in healers: continue
            pr+=[(t,MAJ[sp]) for t,sp,src,d in m.dedupe_casts(m.our_casts(P,g,S,S+121000,m.ALL_SOURCES)) if sp in MAJ]
        pr.sort(); rog=[g for g,x in P.members.items() if x["spec_id"]==261][0]
        st_=[t for t,n in pr if n=="Secret Technique"]; n=0
        if st_: n=len({tg for t,sp,tg in O.q("select t,spell,target from damage_done where guid=? and run_id=? and t between ? and ? and target in (select id from unit where entry>0)",rog,P.run,st_[0]-100,st_[0]+1500) if sp in HIT})
        G=op[0][0] if op else None; early=[f"{nn} {r1(t)}" for t,nn in pr if G is None or t<G]
        print(f"{r} {k} | {r1(stands[-1]) if stands else '-'} | {r1(G)}"+(f" ({op[0][1]['at_tank']} of {op[0][1]['fighting']}+{op[0][1]['undrawn']}, {op[0][1]['pack_hp']:.2f})" if op else "")+f" | {r1(o0)} | {r1(pr[0][0]) if pr else '-'} {pr[0][1] if pr else ''} | {r1(st_[0]) if st_ else '-'} | {n} | {L} | {n/L:.2f} | {'; '.join(early) or '-'}")
        print("    windows:"," ".join(f"{r1(t)} {d['result']} w{d['window']} {d['pack']} {d['at_tank']}/{d['fighting']}+{d['undrawn']} most {d['most']} hp {d['pack_hp']:.2f};" for t,d in W),"| deaths",[r1(x) for g in P.deaths for x in P.deaths[g] if x<S+121000],"wipes",[r1(w) for w in P.wipes])
