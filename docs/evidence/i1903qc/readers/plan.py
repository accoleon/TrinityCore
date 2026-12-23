"""Hoardmonger bellows: rows of the raid cooldown plan and the state of each member's own defensive, both sets."""
import sys,collections as C;sys.path.insert(0,sys.argv[1]+'/readers')
from mj import load
B=(1234681,1235125)
for d in('no','po'):
    for lv in(20,24):
        plan=C.Counter();raid=C.Counter();st=C.Counter();died=0;b=0
        for P in load(d):
            if P['lv']!=lv: continue
            casts=[e[0] for e in P['ev'] if e[3]=='enemy_cast' and e[4].get('spell') in B]; b+=len(casts)
            gc=[e[0] for e in P['ev'] if e[3]=='group_cooldown']
            raid['with a group cooldown -4..+2 s']+=sum(any(-4<=t-c<=2 for t in gc) for c in casts)
            for e in P['ev']:
                q=e[4]
                if e[3]=='cooldown_plan' and q.get('driver') in B: plan[q['what']]+=1
                if e[3]=='taken' and q['spell'] in B and q['kind']=='spell' and q.get('killed'): died+=1
                if e[3]=='defensive_hit' and q['driver_spell'] in B and P['mem'].get(e[1])!='Blood':
                    st['answered' if q['covered'] or q['own_standing'] or q['order_state']=='landed' else 'unanswered']+=1
        print(d,'+%d'%lv,'bellows',b,'plan rows',dict(plan),dict(raid),'predicted deadly hits on the four others',dict(st),'killed by the bellow',died)
