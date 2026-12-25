_s=open("/tmp/nf/tl.py").read(); exec(_s[:_s.rindex('if __name__')])
from collections import Counter
for db,ks in (("win.sqlite","aa ae ai"),("nd.sqlite","aa af ak"),("nf.sqlite","aa ae ai")):
    O=m.Ours("/tmp/nf/"+db)
    for k in ks.split():
        P=O.parties(20,{k})[0]; g=[x for x,mm in P.members.items() if mm["spec_id"]==263][0]; S=P.start
        for t,sp,src,d in m.our_casts(P,g,S,S+70000,m.ALL_SOURCES):
            if sp==114051: print(db,k,round((t-S)/1000,1),src,json.dumps(d)[:330])
        if db=="win.sqlite":
            print("  casts to 16 s:",[(round((t-S)/1000,1),d.get("spell_name",sp),src) for t,sp,src,d in m.our_casts(P,g,S,S+16500,m.ALL_SOURCES)][-9:])
            for t,p in O.q("select t,payload from event_row where guid=? and type='order' and payload like '%114051%' and t between ? and ? order by t",g,S,S+70000): d=json.loads(p); print("  order",round((t-S)/1000,1),d["state"],d.get("reason"),d.get("held"),d.get("own"))
