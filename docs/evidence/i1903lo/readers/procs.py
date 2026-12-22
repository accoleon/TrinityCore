"""procs.py DB..: inside Bladestorm on the dummies, last round: Unhinged's Mortal Strikes, Slayer's Strikes, Slam upgrades and Winding Up; attack power, haste and idle time of the first 20 s"""
import sqlite3,json,sys,statistics as st,collections as C
for db in sys.argv[1:]:
    c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); r=c.execute("select max(run_id) from event where type='dummies'").fetchone()[0]
    W=c.execute("select guid,t from event where run_id=? and type='dummies'",(r,)).fetchall(); m=max(t for g,t in W); W=[w for w in W if w[1]>m-30000]
    T=C.Counter(); ap=[]; crit=[0,0]; gap=[]; press=[]; every=C.Counter()
    for g,t0 in W:
        e=[(t,f,y,json.loads(p)) for t,f,y,p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? order by t",(r,g,t0,t0+62000))]
        ap+=[d['ap'] for t,f,y,d in e if y=='white' and d.get('ap')]
        for t,f,y,d in e:
            if y=='done' and d.get('amount') and d.get('spell') in(12294,50622,260798,1269383,7384,446005,445579): crit[0]+=bool(d['crit']); crit[1]+=1
            if y=='done' and d.get('spell')==1286716: every['1286716']+=1
        on=[t for t,f,y,d in e if y=='aura' and d['spell']==446035 and d['what']=='apply']; off=[t for t,f,y,d in e if y=='aura' and d['spell']==446035 and d['what']=='remove']
        for a in on:
            z=next((x for x in off if x>a),None)
            if not z: continue
            T['Bladestorms']+=1
            for t,f,y,d in e:
                if not a<=t<=z: continue
                if y=='done' and d['spell']==12294: T["Mortal Strikes"]+=1
                if y=='done' and d['spell']==445579: T["Slayer's Strikes"]+=1
                if y=='aura' and d['what']=='apply' and d['spell'] in(1269391,1300670,52437): T[{1269391:'Slam upgraded',1300670:'Winding Up begun',52437:'Sudden Death begun'}[d['spell']]]+=1
        p=sorted(t-(d.get('read_ms') or 0) for t,f,y,d in e if y in('cast_verified','cast_unverified') and d['spell'] in(845,167105,281000,446035,12294,7384,1269383,1464,260708)); b=[t for t in on]
        a0=p[0]; q=[x for x in p if x<a0+20000]; press.append(len(q)); gap.append(sum(max(0,y-x-1300) for x,y in zip(q,q[1:]) if not any(abs(x-k)<150 for k in b))/1000)
    print(db.split('/')[-1],dict(T),f'attack power {st.mean(ap):.0f}, strikes critical {crit[0]/crit[1]:.2f} of {crit[1]}, presses in 20 s {st.mean(press):.1f}, seconds over 1.3 s between two presses {st.mean(gap):.1f}',dict(every))
