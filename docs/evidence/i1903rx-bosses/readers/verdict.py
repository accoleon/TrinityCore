"""verdict.py DB [RUN]: per party of the wave its fights with the two bosses, then every death in them: second of the fight, member, killing hit, health before,
seconds under 40 percent, what the death record says stood ready (own defensives and externals of the others)."""
import sqlite3,sys,json,re
from dl import nm
d=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); d.execute('pragma busy_timeout=5000')
runs=[int(sys.argv[2])] if len(sys.argv)>2 else [d.execute('select max(run_id) from encounter').fetchone()[0]]
B={3207:'Hoardmonger',3208:'Sentinel'}; now=d.execute('select max(t) from member_sample where run_id=?',(runs[0],)).fetchone()[0]
kills=clean=0
for run in runs:
    for kid,inst,route,start in d.execute('select id,instance_id,route,started_ms from keystone_run where run_id=? order by started_ms',(run,)).fetchall():
        M={g:(n,s,r) for g,n,s,r in d.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(kid,))}
        if not M: continue
        tag=next(iter(M.values()))[0][-2:]; boss=3207 if tag[-1]<'h' else 3208
        F=d.execute('select opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and encounter_id=? and opened_ms>=? order by opened_ms',(run,inst,boss,start)).fetchall()
        dead0=[(t,g) for t,g in d.execute('select t,guid from damage_taken where run_id=? and instance_id=? and killed=1 and t>=?',(run,inst,start)) if g in M]
        a=F[0][0] if F else None
        res=[(r,'%.0f s'%(((e or now)-o)/1000)) for o,e,r in F]
        D=[x for x in dead0 if F and any(o-1000<=x[0]<=(e or now)+1000 for o,e,_ in F)]
        ok=bool(F) and F[0][2]=='kill'; kills+=ok; clean+=ok and not D
        print(tag,'i%d'%inst,route,B[boss],'pulled at %.0f s'%((a-start)/1000) if F else 'not pulled, %.0f s in'%((now-start)/1000),res,'deaths before',len([x for x in dead0 if not F or x[0]<a-1000]),'in the fight',len(D))
        for t,g in sorted(D):
            h=d.execute('select spell,original,health_removed,absorbed,hp,max_hp from damage_taken where run_id=? and guid=? and t=? and killed=1',(run,g,t)).fetchone()
            S=d.execute('select t,hp,max_hp from member_sample where guid=? and run_id=? and t between ? and ? order by t desc',(g,run,t-15000,t)).fetchall(); low=0
            for tt,hp,mx in S:
                if hp>=.4*mx: break
                low=t-tt
            r=[json.loads(p).get('ready') for p, in d.execute("select payload from event_row where run_id=? and guid=? and feature='death' and type='died' and t between ? and ?",(run,g,t-500,t+3000))][:1]
            o=next(o for o,e,_ in F if o-1000<=t<=(e or now)+1000)
            print('    %.1f s'%((t-o)/1000),M[g],nm(h[0]),'raw %dk took %d%%+%d%% absorbed, health %d%%'%(h[1]/1000,100*h[2]/h[5],100*h[3]/h[5],100*h[4]/h[5]),'under 40%% for %.1f s'%(low/1000),'ready',[nm(x[0]) for x in r[0]['own'] if not x[1]]+['%s of %s'%(nm(x[1]),M.get(x[0],('?',))[0]) for x in r[0]['externals'] if not x[2]] if r and r[0] else '-')
print('killed on the first try',kills,'of them without a death',clean)
