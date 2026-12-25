"""i1903nd's recorded gather decisions before 260 s through the spare rule: python3 nd_replay.py (needs /tmp/ne: nd archive unpacked, spawns.tsv, inc.tsv of docs/evidence/i1903nc-spare/replay.py)."""
import re,collections,json,sys,os
T='/home/accoleon/wowmidnight/stacks/active/i1903ne/tree'
R=collections.defaultdict(lambda:collections.defaultdict(list))
for p,o,s,r in re.findall(r"^\(2825, 8, (\d+), (\d+), (\d+), \d+, \d+, \d+, \d+, \d+, (\d+)\)",open(T+'/sql/updates/characters/bots/bots_2_data_bot_encounters.sql').read(),re.M): R[int(r)][int(p)].append(s)
NM={9:'log-24953478',10:'log-23351536',11:'log-24460440',12:'log-23320902',15:'log-27677950'}
open('/tmp/ne/routes.txt','w').write('\n'.join(f"{NM[r]} {p} {','.join(s)}" for r in NM for p,s in R[r].items()))
import loadlib
K=[k for k in loadlib.keys('i1903nd') if k['route'] in NM.values()]
json.dump(K,open('/tmp/ne/keys.json','w')); json.dump([],open('/tmp/ne/gathers.json','w'))
import replaylib as rl
rl.RID.update({v:k for k,v in NM.items()})
lim=float(sys.argv[1]) if len(sys.argv)>1 else 260
for k in K:
    run=rl.con['i1903nd'].execute("select name from keystone_member m join keystone_run r on r.id=m.keystone_run where r.instance_id=? limit 1",(k['inst'],)).fetchone()[0][-2:]
    for t,d in k['decide']:
        if t>lim or not (d['beside'] or d['proj_death_chance']>.2): continue
        r=dict(t=t,pulls=d['route_pulls'],n=d['chosen'],beside=d['beside'],c=min(d['proj_death_chance'],.99),died=0,key=[run,k['inst']])
        x=rl.evaluate(k,r,0.)
        if x: print(run,round(t),'n',d['chosen'],'beside',d['beside'],'logged',round(d['proj_death_chance'],2),'spare',round(x['spare']),'share',round(x['share']),x['kind'],x['sizes'],'worst after',round(x['worst'],2),'extra s',round(x['extra']))
        else: print(run,round(t),'n',d['chosen'],'beside',d['beside'],'-')
