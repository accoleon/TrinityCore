_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
from collections import Counter
O=m.Ours("/tmp/nf/win.sqlite")
for k,a,b in (("aj",42,57),("ag",52,68),("ak",43,59)):
    P=O.parties(20,{k})[0]; S=P.start; g=[x for x,mm in P.members.items() if mm["spec_id"]==261][0]
    print("==",k); last=None
    for t,ty,p in O.q("select t,type,payload from event_row where guid=? and t between ? and ? and type in ('order','target','hold','not_cast','cast','holder_queued','stunned','aura') order by t",g,S+a*1000,S+b*1000):
        d=json.loads(p); 
        if ty=="order" and d.get("state") in("issued","held","expired","refused","fired") : s=f"{d.get('kind')} {d['state']} {d.get('spell_name') or d.get('action') or ''} {d.get('reason','')} held={d.get('held','')} tgt={d.get('target_entry')} why={d.get('why','')}"
        elif ty in("hold",): s="hold "+p[:140]
        else: continue
        if s!=last: print(" ",round((t-S)/1000,1),s[:210])
        last=s
