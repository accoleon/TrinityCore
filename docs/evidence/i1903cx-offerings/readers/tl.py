import sqlite3,json,sys
db=sys.argv[1]; R=int(sys.argv[2]); keys=[int(x) for x in sys.argv[3].split(',')] if len(sys.argv)>3 else range(1,9)
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
cls={1:'War',2:'Pal',4:'Rog',6:'DK',7:'Sha'}
nm={244941:'bushK',245638:'salm638',245698:'salm698',245716:'barrel',245750:'berry',245821:'URN'}
for n,(kid,inst,st) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(R,)).fetchall(),1):
    if n not in keys: continue
    mem={g:cls.get(k,k) for g,k in c.execute("select guid,class from keystone_member where keystone_run=?",(kid,))}
    b=c.execute("select min(t) from damage_done where run_id=? and instance_id=? and target in (select id from unit where entry=241812) and amount+absorbed>0",(R,inst)).fetchone()[0]
    print('=== key',n,'inst',inst,'blow',b and (b-st)/1000)
    for t,g,x,y,f,ty,p in c.execute("select t,guid,x,y,feature,type,payload from event_row where run_id=? and instance_id=? and t<? and (feature='gate' or type in('chain','carry','leftover','walk_plan')) order by t",(R,inst,(b or st+420000)+3000)):
        d=json.loads(p); r=d.get('result')
        if ty=='chain' and r not in('target','draw','stand','gathered','ended','broken_off','done','regroup'): continue
        if ty=='leftover' and '-v' not in sys.argv and r not in('overlap','boss_joined','fight_death'): continue
        k='%6.1f %-3s (%5.0f,%5.0f) %-8s %-10s'%((t-st)/1000,mem.get(g,'-'),x or 0,y or 0,f,ty)
        keep={a:(round(v,2) if isinstance(v,float) else v) for a,v in d.items() if a in('result','reason','spawn','entry','yd','detour_yd','leads','puller_yd','gathers_left','spends_left','fighting','near','seconds','value','needed','why','creatures','chance','wakes_ms','drawing','left_yd','errand','cost','trips','named','summary','fails','combat_entry','combat_yd','hold_spell')}
        if 'use_entry' in d: keep['u']=nm.get(d['use_entry'],d['use_entry'])
        print(k,' '.join(f'{a}={v}' for a,v in keep.items()))
