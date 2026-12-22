"""split.py DB LETTER...: per first pull up to 234 s or its first death, the healer's mana spent and regained by spell, thousands a minute, and the median mana left."""
import sqlite3,json,sys,collections,statistics as st
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True)
for L in sys.argv[2:]:
    G=collections.defaultdict(float);S=collections.defaultdict(float);M=0;seen=set();n=0;left=[]
    for i,run,a,b in c.execute("select id,run_id,opened_ms,ended_ms from encounter where name='The Hoardmonger' and ended_ms is not null order by opened_ms").fetchall():
        nm=dict(c.execute("select guid,name from encounter_player where encounter=?",(i,)));sf=next(iter(nm.values()))[-2:]
        if sf[0]!=L or sf in seen or sf in('cm','cn','co'): continue
        seen.add(sf);n+=1;K=next(g for g,x in nm.items() if x.startswith('Kuko'));e=min(b,a+234000)
        d=[t for t,p in c.execute("select t,payload from event indexed by event_guid_t where run_id=? and guid=? and t between ? and ? and feature='damage' and type='taken'",(run,K,a,e)) if json.loads(p).get('killed')]
        if d:e=min(d)
        M+=(e-a)/60000;last=None
        for t,ty,p in c.execute("select t,type,payload from event indexed by event_guid_t where run_id=? and guid=? and t between ? and ? and feature='metrics' and type in('energize','spend') order by t",(run,K,a,e)):
            p=json.loads(p)
            if p.get('power')!=0: continue
            if ty=='energize': G[p['spell']]+=p.get('amount',0)
            else: S[p['spell']]+=abs(p.get('change',0))
            last=p.get('after',last)
        left.append(last)
    f=lambda D:{k:round(v/M/1000,1) for k,v in sorted(D.items(),key=lambda x:-x[1])[:7]}
    print(L,n,'pulls',round(M,1),'min; gained k/min',f(G),'| spent k/min',f(S),round(sum(S.values())/M/1000,1),'| median left',st.median([x for x in left if x is not None]) if any(left) else left)
