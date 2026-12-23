"""outcomes.py PICKLES LEVEL: each gather decided (`Group.pull` capacity decide) and its outcome row: creatures taken of the largest candidate, why no more, the projected chance of
a death, the projected and measured kill seconds, the tank's lowest health, and the refused candidates."""
import sys,re,collections as C,statistics as S
sys.path.insert(0,'/tmp/qt/docs/evidence/i1903qf/readers'); import mj
rat=[];kr=[];why=C.Counter();ref=[]
for P in mj.load(sys.argv[1]):
    if P['lv']!=int(sys.argv[2]): continue
    D={}
    for e in P['ev']:
        d=e[4]
        if e[2]!='pull' or e[3]!='capacity': continue
        if d.get('result')=='decide':
            D[d['seq']]=(e[0],d); why[d['reason']]+=1
        if d.get('result')=='outcome' and d['seq'] in D:
            t,q=D.pop(d['seq']); c=q['candidates'].split(); no=[x for x in c if x.endswith('-')]
            dead=sum(1 for x in P['ev'] if t<=x[0]<=e[0] and x[1] in P['mem'] and x[2] in('death','deaths','combat') and x[3] in('death','died'))
            inf=d.get('inflow'); pi=d.get('proj_inflow')
            if inf and pi and d['outcome']=='kill': rat.append(pi/inf); kr.append(q['proj_kill_s']/d['fight_s'])
            print(P['s'],round(t),'pulls',q['route_pulls'],'taken',q['chosen'],'+',q['beside'],q['reason'],f"chance {q['proj_death_chance']:.2f} of {q['max_death_chance']:.2f} | kill s {q['proj_kill_s']:.0f} -> {d['fight_s']:.0f} {d['outcome']} | tank lowest {d['tank_min_pct']:.0f} % | refused",' '.join(no) or '-')
print('reasons',dict(why)); print('projected / measured kill seconds, median',round(S.median(kr),2),'n',len(kr))
