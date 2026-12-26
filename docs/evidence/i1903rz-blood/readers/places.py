"""The deaths, the damage a fight second and the hunger auras by stretch of the way on route blood: opening (to 330 s), the rest to The Hoardmonger's death and to Sentinel of
Winter's pull. Starvation Effigies: how long each stood. places.py ARCHIVE..."""
import sqlite3,sys,statistics as st,collections as C
for a in sys.argv[1:]:
    c=sqlite3.connect(f'file:{a}?mode=ro',uri=True);run=c.execute('select max(run_id) from keystone_run').fetchone()[0];Z=C.defaultdict(lambda:C.defaultdict(list))
    eff=[i for i,n in c.execute("select id,name from unit where name='Starvation Effigy'")]
    for kid,ins,lv,s,rt in c.execute('select id,instance_id,level,started_ms,route from keystone_run where run_id=? order by id',(run,)).fetchall():
        if rt!='blood': continue
        M=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(kid,)));G=','.join(map(str,M))
        E=c.execute('select name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms',(run,ins,s)).fetchall()
        h=[e for e in E if 'Hoard' in e[0]];w=[e for e in E if 'Sentinel' in e[0]]
        F=c.execute('select begin_ms,coalesce(end_ms,begin_ms) from creature_combat where run_id=? and instance_id=? and begin_ms>=? order by 1',(run,ins,s)).fetchall()
        def fight(lo,hi):
            L=[]
            for x,y in F:
                x,y=max(x,lo),min(y,hi)
                if y<=x: continue
                if L and x<=L[-1][1]: L[-1][1]=max(L[-1][1],y)
                else: L.append([x,y])
            sec=sum(y-x for x,y in L)/1000;d=c.execute(f'select sum(amount+coalesce(absorbed,0)) from damage_done where run_id=? and guid in ({G}) and t between ? and ?',(run,lo,hi)).fetchone()[0] or 0
            return d/1e6,sec
        cuts=[('0-60 s',s,s+60000),('60-200 s',s+60000,s+200000)]
        if h: cuts.append(('to The Hoardmonger dead',s,h[-1][2]))
        if h and w: cuts.append(('Hoardmonger dead to Sentinel pull',h[-1][2],w[0][1]))
        if w and w[-1][3]=='kill': cuts.append(('Sentinel fight',w[-1][1],w[-1][2]))
        for n,lo,hi in cuts:
            d,sec=fight(lo,hi);Z[lv][n].append((d/sec if sec else 0,sec,(hi-lo)/1000,d))
        for b,e in c.execute(f"select begin_ms,end_ms from creature_combat where run_id=? and instance_id=? and begin_ms>=? and unit in ({','.join(map(str,eff))}) and end_ms is not null",(run,ins,s)): Z[lv]['Effigy'].append((0,(e-b)/1000,0,0))
    for lv in Z:
        for n,v in Z[lv].items():
            if n=='Effigy': print(a.split('/')[-1],lv,n,len(v),'stood median %.1f p90 %.1f s'%(st.median(x[1] for x in v),sorted(x[1] for x in v)[int(.9*len(v))]));continue
            print(a.split('/')[-1],f'+{lv}',f'{n:36} keys {len(v)} | M a fight second median {st.median(x[0] for x in v):.3f} ({min(x[0] for x in v):.3f} to {max(x[0] for x in v):.3f}) | fight seconds {st.median(x[1] for x in v):.0f} | seconds {st.median(x[2] for x in v):.0f} | damage M {st.median(x[3] for x in v):.0f}')
