_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
from collections import Counter,defaultdict
for sid,rid,sets in ((268,"24460440",(("nd","nd.sqlite","ac ah am"),("burst","nf.sqlite","ac ag ak"),("window","win.sqlite","ac ag ak"))),(264,"23351536",(("nd","nd.sqlite","ab ag al"),("burst","nf.sqlite","ab af aj"),("window","win.sqlite","ab af aj")))):
    for n,db,ks in sets:
        O=m.Ours("/tmp/nf/"+db)
        for k in ks.split():
            P=O.parties(20,{k})[0]; g=[x for x,mm in P.members.items() if mm["spec_id"]==sid][0]; e=P.chains()[m.our_gather_chains(P,8)[0]]; s=e["stand"]
            C=Counter(); N=set()
            for sp,am,tg in O.q("select spell,amount,target from damage_done where guid=? and run_id=? and t between ? and ? and target in (select id from unit where entry>0)",g,P.run,s,s+60000): C[sp]+=am/6e4
            cs=m.dedupe_casts(m.our_casts(P,g,s,s+60000,m.ALL_SOURCES)); cc=Counter(d.get("spell_name") or sp for t,sp,src,d in cs)
            o=[f"{(t-s)/1000:.0f}:{d['action'] if d['action']!='spell' else d['spell_name']} {d['state']}{'/'+d['reason'] if d['reason'] else ''}" for t,p in O.q("select t,payload from event_row where guid=? and type='order' and payload like '%\"kind\":\"burst\"%' and t between ? and ? order by t",g,s-15000,s+60000) for d in [json.loads(p)] if d["state"] not in("issued","accepted")]
            dead=[round((x-s)/1000) for x in P.deaths[g] if x<s+60000]
            print(n,k,sid,"total",round(sum(C.values())),"k | dmg",[(a,round(b)) for a,b in C.most_common(7)],"| casts",sum(cc.values()),cc.most_common(8),"| burst",o,"dead",dead)
