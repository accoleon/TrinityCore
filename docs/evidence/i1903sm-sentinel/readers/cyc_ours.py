"""cyc_ours.py DB[,DB] [ROUTE]: the table of cyc_log.py for our fights"""
import sys,sqlite3,math,json,collections as C,statistics as S
from dl import fights
from cyc_log import at,ds,fm,n1,MOVE
SP={62:'Mag-Arca',65:'Pal-Holy',71:'War-Arms',257:'Pri-Holy',261:'Rog-Subt',262:'Sha-Elem',264:'Sha-Rest',266:'War-Demo',268:'Mon-Brew',104:'Dru-Guar',250:'Dea-Bloo',263:'Sha-Enha'}
ALL=C.defaultdict(list); RD=C.Counter(); 
for db in sys.argv[1].split(','):
    d=sqlite3.connect(f'file:../db/{db}.sqlite?mode=ro',uri=True)
    d.execute('pragma temp_store=memory')
    rlast=d.execute('select max(run_id) from encounter where encounter_id=3208').fetchone()[0]
    for eid,run,inst,a,e,res,ks in list(fights(d,3208)):
        if len(sys.argv)>2 and sys.argv[2] not in ks[2]: continue
        M={g:(SP.get(s,s),r) for g,s,r in d.execute('select guid,spec,role from keystone_member where keystone_run=?',(ks[0],))}
        P=C.defaultdict(list)
        for t,g,x,y in d.execute('select t,guid,x/100.0,y/100.0 from member_sample where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,a-3000,e+1000)): P[g].append((t/1000,x,y))
        for t,u,en,x,y in d.execute('select cs.t,cs.unit,u.entry,cs.x/100.0,cs.y/100.0 from creature_sample cs join unit u on u.id=cs.unit where cs.run_id=? and cs.instance_id=? and cs.t between ? and ? and u.entry in(244100,244759) order by cs.t',(run,inst,a-3000,e+1000)): P[('b' if en==244100 else 'c',u if en!=244100 else 0)].append((t/1000,x,y))
        tank=next((g for g in M if M[g][1]=='tank'),None); B=P.get(('b',0),[])
        cs=d.execute('select u.id,c.begin_ms/1000.0,c.end_ms/1000.0,c.end_by,c.begin_x,c.begin_y from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=244759 and begin_ms between ? and ? order by begin_ms',(run,inst,a,e)).fetchall()
        print('##',db,'i%d'%inst,ks[2],'+%d'%ks[1],res,'%.0f s'%((e-a)/1000),'tank',M.get(tank,'?')[0]); a/=1000.
        cyc=[]
        for c in cs:
            if not cyc or c[1]-cyc[-1][0]>20: cyc.append((c[1],[]))
            cyc[-1][1].append(c)
        for ci,(s,cc) in enumerate(cyc):
            s0=s-1.0
            print(' cycle',ci,'at %.1f'%(s0-a),'boss',' '.join('%+d%s'%(q,fm(at(B,s0+q))) for q in(-12,-6,0,5,10,20)),'tank',' '.join('%+d%s'%(q,fm(at(P[tank],s0+q))) for q in(-6,0,5,10,20)))
            for u,b,en,by,x,y in cc:
                en=en or e/1000; pos=(x,y); tot=C.Counter()
                for g,am in d.execute('select guid,sum(amount) from damage_done where target=? and run_id=? group by guid',(u,run)): tot[M.get(g,(str(g),))[0]]+=am or 0
                T=sum(tot.values()) or 1
                pl=sorted((n1(ds(at(P[g],s0+1.5),pos)),M[g][0]) for g in M)
                ban=[round((t/1000-s0),1) for t, in d.execute("select t from event_row where run_id=? and instance_id=? and type='order' and payload like '%\"boss_add\"%' and payload like '%\"landed\"%' and t between ? and ?",(run,inst,s0*1000,(s0+20)*1000))]
                print('   core %s dead %+.1f %s boss yd at +2 %s, at death %s; dmg %s; players yd at spawn %s banish %s'%(fm(pos),en-s0,by,n1(ds(at(B,s0+2),pos)),n1(ds(at(B,en),pos)),{k:'%d%%'%(100*v/T) for k,v in tot.most_common(5)},pl,ban[:1]))
                if by=='killed': ALL[ks[2],ks[1]].append((db,inst,run,ci,en-s0,ds(at(B,en),pos)))
            for t,g,sp,x,y,k in d.execute('select t/1000.0,guid,spell,x/100.0,y/100.0,killed from damage_taken where run_id=? and instance_id=? and spell in(1263590,1263597) and t between ? and ? order by t',(run,inst,s0*1000,(s0+62)*1000)):
                if g not in M: continue
                mv=[('%.1f'%(tt/1000-t),MOVE.get(q,q)) for tt,q in d.execute("select t,json_extract(payload,'$.spell') from event_row where guid=? and run_id=? and type='cast_verified' and t between ? and ?",(g,run,(t-6.2)*1000,t*1000)) if q in MOVE]
                print('   %s %+.1f %s at %s, yd from there 6..1 s before %s, move casts %s%s'%('RIMESHATTER' if sp==1263590 else 'RIME DETONATION',t-s0,M[g][0],fm((x,y)),[n1(ds(at(P[g],t+k2),(x,y))) for k2 in(-6,-5,-4,-3,-2,-1)],mv,' KILLED' if k else ''))
                if sp==1263597: RD[db,inst,run,ks[2],ci]+=1
for k,v in sorted(ALL.items()):
    by=C.defaultdict(list)
    for db,i,run,c,dd,bd in v: by[db,i,run,c].append((dd,bd))
    f=[min(x)[0] for x in by.values()]; s=[max(x) for x in by.values() if len(x)>1]
    if s: print(k,'cycles',len(by),'first dead med %.1f max %.1f; second med %.1f p90 %.1f max %.1f; boss yd at second death med %s'%(S.median(f),max(f),S.median(x[0] for x in s),sorted(x[0] for x in s)[int(.9*len(s))],max(x[0] for x in s),S.median([x[1] for x in s if x[1] is not None] or [-1])))
print('Rime Detonation waves',dict(RD))
