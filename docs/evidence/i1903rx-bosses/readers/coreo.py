import sqlite3,sys,collections as C,json,statistics as S
from dl import fights
SP={62:'Arcane',65:'HPal',71:'Arms',257:'HPri',261:'Subtl',262:'Elem',264:'RSham',266:'Demo',268:'Brew',104:'Guard',250:'Blood',263:'Enh'}
sm=C.defaultdict(list)
for db in sys.argv[1].split(','):
    d=sqlite3.connect(f'../db/{db}.sqlite')
    for eid,run,inst,a,e,res,ks in list(fights(d,3208)):
        M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(ks[0],)))
        nd=d.execute('select count(*) from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ?',(run,inst,a,e)).fetchone()[0]
        if len(sys.argv)>2: print(db,'i%d'%inst,ks[2],ks[1],res,'deaths',nd)
        cs=d.execute('select u.id,u.guid,u.low,begin_ms,end_ms,end_by,c.max_hp,begin_x,begin_y from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.entry=244759 and begin_ms between ? and ? order by begin_ms',(run,inst,a,e)).fetchall()
        for u,gu,low,b,en,by,mx,x,y in cs:
            dm=C.Counter(); f=None
            for t,g,am in d.execute('select t,guid,amount from damage_done where target=? and run_id=? order by t',(u,run)): dm[SP.get(M.get(g),g)]+=am; f=f or t
            tot=sum(dm.values()) or 1
            io=[(round((t-b)/1000,1),SP.get(M.get(g)),json.loads(p).get('result')) for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and type='interrupt_outcome' and t between ? and ? and payload like ?",(run,inst,b,(en or e)+100,'%'+str(low)+'%')).fetchall()]
            land=sorted({round((t-b)/1000,1) for t, in d.execute('select t from damage_taken where source=? and spell=1235829 and run_id=?',(u,run))})
            life=((en or e)-b)/1000; sm[ks[2],ks[1]].append((life,len(land),(( (f or b)-b)/1000)))
            if len(sys.argv)>2: print('   core %.1f born, first hit +%.1f dead +%.1f %s max %dk'%((b-a)/1000,((f or b)-b)/1000,life,by,(mx or 0)/1000),'kicks',io,'LANDED %s'%land if land else '',{k:'%d%%'%(100*v/tot) for k,v in dm.most_common(6)})
for k,v in sorted(sm.items()): print(k,'cores',len(v),'life med %.1f p75 %.1f p90 %.1f max %.1f'%(S.median(x[0] for x in v),*[sorted(x[0] for x in v)[int(len(v)*q)] for q in (.75,.9)],max(x[0] for x in v)),'shroud landed',sum(x[1] for x in v))
