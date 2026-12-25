_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
db,ks=sys.argv[1],sys.argv[2].split(",")
O=m.Ours("/tmp/nf/"+db)
for k in ks:
    P=O.parties(20,{k})[0];c=m.our_gather_chains(P,8)[0];e=P.chains()[c];S=P.start
    gs=",".join(map(str,P.members)); r=lambda t:round((t-S)/1000,1) if t else None
    ev=[(t,ty,json.loads(p)) for t,ty,p in O.q(f"select t,type,payload from event_row where guid in ({gs}) and t between ? and ? and type in ('burst_window','burst_schedule','stand_pack','chain') order by t",S,S+110000)]
    pr=[(r(t),json.loads(p)["entry"],json.loads(p).get("stack")) for t,p in O.q("select t,payload from event_row where type='priority_enemy' and t between ? and ? and payload like ? order by t",S,S+110000,f'%"instance_id":{P.instance}%')]
    pk=[(t,d) for t,ty,d in ev if ty=="stand_pack"]
    print("##",k,"chain",c,"pack",e["pack"],"begin",r(e["begin"]),"stand",r(e["stand"]),"| priority",pr[:6])
    print("   chain:"," ".join(f"{r(t)}:{d['result']}{'#'+str(d.get('chain')) if d.get('chain')!=c else ''}" for t,ty,d in ev if ty=="chain" and d["result"] in("begin","draw","stand","end","collapsed","to_place","over","done","closed","wipe","tag","fight","stop","joined","gathered","party_back"))[:900])
    print("   results:",dict(__import__("collections").Counter(d["result"] for t,ty,d in ev if ty=="chain")))
    for t,ty,d in ev:
        if ty=="burst_window":
            q=[x for x in pk if x[0]<=t+700]; q=q[-1][1] if q else {}
            print("   window",r(t),d["result"],"w",d["window"],"id",d["anchor_id"],"open#",d["opening"],"| near",q.get("near"),"of",q.get("fighting"),"far",q.get("far_yd") and round(q["far_yd"]),"moving",q.get("tank_moving"))
    print("   near/fighting:"," ".join(f"{r(t):.0f}:{d['near']}/{d['fighting']}{'m' if d['tank_moving'] else ''}" for i,(t,d) in enumerate(pk) if i%4==0)[:700])
