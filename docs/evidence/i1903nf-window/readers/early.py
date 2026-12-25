_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
# every press the burst plan orders from a damage dealer in the first window (spell ids of its issued orders), and every one its rotation made before the window opened
O=m.Ours(sys.argv[1])
for k in sys.argv[2].split():
    P=O.parties(20,{k})[0]; S=P.start; tank=P.tank(); D=[g for g,x in P.members.items() if g!=tank and x["role"]!="healer"]; gs=",".join(map(str,D))
    W=[(t,json.loads(p)) for t,p in O.q(f"select t,payload from event_row where guid in ({','.join(map(str,P.members))}) and type='burst_window' and t between ? and ? order by t",S,S+121000)]
    G=next((t for t,d in W if d["result"]=="opened"),None)
    R=[(t,g,json.loads(p)) for g,t,p in O.q(f"select guid,t,payload from event_row where guid in ({gs}) and type='order' and payload like '%\"kind\":\"burst\"%' and t between ? and ? order by t",S,S+121000)]
    first=[(round((t-S)/1000,1),d["action"] if d["action"]!="spell" else d["spell_name"],d["state"],d["reason"]) for t,g,d in R if t<G]
    ids={}
    for t,g,d in R:
        if d["spell"] and d["state"]=="issued" and d["action"]=="spell": ids.setdefault(g,{})[d["spell"]]=d["spell_name"]
    e=[(round((t-S)/1000,1),P.members[g]["spec_id"],ids[g][sp]) for g in D for t,sp,src,d in m.dedupe_casts(m.our_casts(P,g,S,G-1,m.ALL_SOURCES)) if sp in ids.get(g,{})]
    out={}
    for t,g,d in R:
        if d["state"] in("fired","refused","expired") and d["window"]==W[0][1]["window"]: out.setdefault(d["state"]+("/"+d["reason"] if d["reason"] else ""),[]).append(f"{(t-S)/1000:.0f} {d['spell_name'] or d['action']}")
    print(k,"opened",round((G-S)/1000,1),"| dealer orders before",first,"| planned spells cast before",e,"\n    first window:",{a:b for a,b in out.items()})
