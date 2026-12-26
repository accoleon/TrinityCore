"""The checks of the set, by key: Spectral Slash hits, Rimeshatter circles that ended empty, Pulverize hits on a member in its prison, immunities cast for a
far circle, offerings given in a running fight and deaths of those members on the way. checks.py DB RUN SERVER.LOG"""
import json,re,sqlite3,sys,math
from collections import Counter
db,run,log=sys.argv[1],int(sys.argv[2]),sys.argv[3]; c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
empty=Counter(); circles=Counter()
for l in open(log,errors='replace'):
    q=re.search(r'Sentinel of Winter \S+ instance (\d+): Rimeshatter at \S+ \S+ ends with (\d+) players',l)
    if q: circles[int(q[1])]+=1; empty[int(q[1])]+=q[2]=='0'
def near(i,g,t):
    r=c.execute('select x/100.0,y/100.0 from member_sample where run_id=? and instance_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1',(run,i,g,t-1500,t+1500,t)).fetchone(); return r
for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by id',(run,)).fetchall():
    M={g:(n,sp,r) for g,n,sp,r in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,))}
    suf=next(iter(M.values()))[0][-2:]; tank=next(g for g,v in M.items() if v[2]=='tank')
    slash=[(round((t-s)/1000),M[g][1]) for t,g in c.execute('select t,guid from damage_taken where run_id=? and instance_id=? and spell=1255577',(run,i)) if g in M]
    ev=c.execute("select t,guid,type,payload from event_row where run_id=? and instance_id=? and type in ('soak_shell','errand','death','turned_back','use') order by t",(run,i)).fetchall()
    shells=[(round((t-s)/1000,1),json.loads(p).get('outside_yd'),json.loads(p).get('result')) for t,g,ty,p in ev if ty=='soak_shell']
    fight=[(round((t-s)/1000,1),M[g][1],round(json.loads(p)['yd']),round(json.loads(p)['fight_left_s'],1)) for t,g,ty,p in ev if ty=='errand' and g in M and json.loads(p).get('fight_left_s',-1)>=0]
    back=[(round((t-s)/1000,1),M[g][1],round(json.loads(p)['yd']),round(json.loads(p)['puller_yd'])) for t,g,ty,p in ev if ty=='turned_back' and g in M]
    pul=[]
    for t,g,d,killed in c.execute('select t,guid,damage,killed from damage_taken where run_id=? and instance_id=? and spell=1240280',(run,i)):
        if g not in M: continue
        held=c.execute('select count(*) from damage_taken where run_id=? and instance_id=? and guid=? and spell=1241464 and t between ? and ?',(run,i,g,t-2300,t+2300)).fetchone()[0]
        pul.append((round((t-s)/1000,1),M[g][1],f'{d//1000}k','held' if held else 'free','killed' if killed else ''))
    print(f'{suf} {rt}: slash {len(slash)} {slash[:6]} | circles {circles[i]} empty {empty[i]} | shells {shells} | Pulverize {pul} | in a fight {fight} | back {back}')
print('empty circles',sum(empty.values()),'of',sum(circles.values()))
