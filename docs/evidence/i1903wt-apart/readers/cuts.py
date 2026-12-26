"""cuts.py SET...: every group of two and more cancel_cast rows of a party healer within 2 s of each other, in a fight or out of it: what began the casts, what else stopped it
(stop_to_cast), the places refused, the hazard, the health and whether it died within 5 s after."""
import sqlite3,json,sys,collections as C
for db in sys.argv[1:]:
    c=sqlite3.connect(f'file:{db}/{db}.sqlite?mode=ro',uri=True);n=k1=0;tot=C.Counter();groups=0
    for kid,ins,s,run in c.execute('select id,instance_id,started_ms,run_id from keystone_run').fetchall():
        M={g:(nm,sp,ro) for g,nm,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))}
        if not M: continue
        n+=1;lab=next(iter(M.values()))[0][-2:];h=next(g for g in M if M[g][2]=='healer')
        R=[((t-s)/1000,f,ty,json.loads(p)) for t,f,ty,p in c.execute("select t,feature,type,payload from event_row where run_id=? and instance_id=? and guid=? and t>=? and feature in ('avoid','rotation','death') and type in ('hazard','resurrect','blow_heal','aftercare','full_heal','died','cast') order by t",(run,ins,h,s))]
        cut=[(t,p) for t,f,ty,p in R if ty=='hazard' and p.get('what')=='cancel_cast'];tot['cuts']+=len(cut)
        G=[]
        for t,p in cut:
            if G and t-G[-1][-1][0]<=2 and p.get('source')==G[-1][-1][1].get('source'): G[-1].append((t,p))
            else: G.append([(t,p)])
        for g in G:
            if len(g)<2: continue
            groups+=1
            a,b=g[0][0],g[-1][0];W=[x for x in R if a-1.5<=x[0]<=b+.3]
            beg=C.Counter((x[1]+'/'+x[2] if x[2]!='blow_heal' else 'blow_heal/'+x[3].get('what',''))+' '+str(x[3].get('spell','')) for x in W if x[2] in('blow_heal','aftercare','full_heal') )
            st=sum(x[2]=='resurrect' and x[3].get('what')=='stop_to_cast' for x in W);bl=sum(x[2]=='hazard' and x[3].get('what')=='spot_blocked' for x in W)
            d=next((round(x[0],1) for x in R if x[2]=='died' and a<=x[0]<=b+5),None)
            tot['stop' if st else 'no stop']+=1;tot['4+' if len(g)>3 else '2-3']+=1;tot['died']+=d is not None
            print(f"{db}-{lab} {a:.1f} +{b-a:.1f}s cuts {len(g)} stops {st} blocked {bl} hp {[round(x[1]['hp_pct']) if 'hp_pct' in x[1] else None for x in g]} strike {[x[1].get('strike_ms') for x in g][:4]} {g[0][1].get('source')} casts {[x[1].get('spell') for x in g][:5]} begun {dict(beg)} died {d}")
    print('=====',db,'keys',n,dict(tot),'groups',groups)
