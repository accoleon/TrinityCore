# healers.py NAME=archive ...: route log-24460440, whom the healer's blow heals go to in the last 6 s of a tank that died, and at any moment the tank is under 60 % (sample within 1 s)
import sqlite3,json,sys,bisect,collections as C
for arg in sys.argv[1:]:
    n,db=arg.split('=',1); d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; tot=C.Counter(); low={'died':C.Counter(),'alive':C.Counter()}
    print('#####',n)
    for ki,inst,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='log-24460440' order by 2",(run,)).fetchall():
        M={s:g for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,))}; tk,h=M[268],M[65]
        ex=d.execute('select min(t) from damage_taken where run_id=? and guid=? and killed=1 and t between ? and ?',(run,tk,st,st+130000)).fetchone()[0]; end=ex or st+130000
        P=d.execute('select t,100.0*hp/max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(run,tk,st,end)).fetchall(); T=[p[0] for p in P]; row=[]
        for t,p in d.execute("select t,payload from event_row where run_id=? and guid=? and type='blow_heal' and t between ? and ? order by t",(run,h,st,end)):
            j=json.loads(p)
            if j.get('what') not in('cast','tank_first'): continue
            who='tank' if str(j.get('target','')).startswith('Keinu') else 'other'; pct=P[max(0,bisect.bisect(T,t)-1)][1]
            if pct<60: low['died' if ex else 'alive'][who]+=1
            if ex and t>=ex-6000: tot[who]+=1; row.append((round((t-ex)/1000,1),who,round(pct),round(j.get('land_in_ms') or 0)))
        if ex: print(' key',inst,'dead',round((ex-st)/1000),'(s before death, healed, tank %, blow lands in ms)',row)
    print(' last 6 s:',dict(tot),'| tank under 60 %:',{k:dict(v) for k,v in low.items()})
