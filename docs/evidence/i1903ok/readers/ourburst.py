# ours, first gather, as logburst.py reads the logs: the stand, the window, the first burst cooldown of a damage dealer, the creatures the dealers strike in the 1.5 s from it,
# 5 s later, and the creatures in the fight; `route` limits it
import sqlite3,json,sys,statistics as S,re
CD=eval(re.search(r'^CD=(\{.*?\})',open('logburst.py').read(),re.M)[1])
db=sys.argv[1]; d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]; print('#',sys.argv[2])
TH={268,250,66,73,104,581,65,105,264,256,257,270,1468}; q=lambda v:[round(x,2) for x in S.quantiles(v,n=4)] if len(v)>1 else v
for rt, in d.execute('select distinct route from keystone_run where run_id=? order by 1',(run,)).fetchall():
    R=[]
    for ki,inst,st in d.execute('select id,instance_id,started_ms from keystone_run where run_id=? and route=? order by 2',(run,rt)).fetchall():
        M=dict(d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,)).fetchall()); dl=[g for g,s in M.items() if s not in TH]; G=','.join(map(str,dl))
        W=[(t,json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='burst_window' and t>=? order by t",(run,inst,st))]
        stood=next((t for t,j in W if j['result']=='stood'),None)
        if not stood: print(' key',inst,'no stand'); continue
        op,oj=next(((t,j) for t,j in W if j['result']=='opened' and t>=stood),(None,{}))
        pr=next(((t,json.loads(p)) for t,p in d.execute(f"select t,payload from event_row where run_id=? and instance_id=? and guid in({G}) and type='order' and payload like '%\"burst\"%' and payload like '%\"fired\"%' and t>=? order by t",(run,inst,stood-3000)) if json.loads(p)['spell'] in CD),(None,None))
        if not pr[0]: print(' key',inst,'no press'); continue
        t=pr[0]; hit=lambda a:len({x for x, in d.execute(f'select distinct target from damage_done where run_id=? and instance_id=? and guid in({G}) and t>=? and t<?',(run,inst,a,a+1500))})
        fight=len({x for x, in d.execute('select unit from creature_combat where run_id=? and instance_id=? and begin_ms between ? and ? and (end_ms is null or end_ms>?)',(run,inst,st,t+6000,t))})
        a,b=hit(t),hit(t+5000); R.append(((t-stood)/1000,a/max(1,fight),a/max(1,b),(t-st)/1000))
        print(f" key {inst}: stand {(stood-st)/1000:.1f} window +{((op or t)-stood)/1000:.1f} ({oj.get('at_tank')}/{oj.get('fighting')} soon {oj.get('soon')}) press +{(t-stood)/1000:.1f} {pr[1]['spell_name']} struck {a} +5 s {b} fight {fight}")
    if R: print('==',rt,'median: press after the stand',round(S.median(r[0] for r in R),1),q([r[0] for r in R]),'struck/fight',round(S.median(r[1] for r in R),2),'struck/+5 s',round(S.median(r[2] for r in R),2),'key second',round(S.median(r[3] for r in R),1))
