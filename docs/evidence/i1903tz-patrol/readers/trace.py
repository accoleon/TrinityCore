"""trace.py DB KEY SEC SPAWN [BACK]: the BACK seconds before a creature's entry: every cast of the members with their place, the refusals of the
summon gates, the summons' samples if any, the creature's place and the distance of the members' places to it."""
import sqlite3,sys,json,math
from ours import read
db,key,sec,spawn=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),int(sys.argv[4]); back=float(sys.argv[5]) if len(sys.argv)>5 else 25
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
run,inst,st=c.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(key,)).fetchone()
M={g:s for g,s in c.execute('select guid,spec from keystone_member where keystone_run=?',(key,))}
r=next(r for r in read(db) if r['key']==key and r['spawn']==spawn and abs(r['s']-sec)<1)
x,y=r['p'][0],r['p'][1]; print('enters',r['s'],r['name'],(round(x),round(y)),'first target',r['target'],'near',r['near'],'mates',r['mates'],'callers',r['callers'],'blow',r['blow'],'next hit',r['next_hit'],'engaged',r['engaged'])
t0=st+(sec-back)*1000; t1=st+sec*1000+1500; gs=','.join(map(str,M))
for t,g,f,ty,p,px,py in c.execute(f"select t,guid,feature,type,payload,x,y from event_row where run_id=? and guid in ({gs}) and t between ? and ? and (type in ('cast','cast_verified','cast_unverified','cast_refused','chain','errand') or payload like '%put_down%' or payload like '%only_tank_opens%' or feature='way') order by t",(run,t0,t1)):
    m=c.execute('select x,y from member_sample where run_id=? and guid=? and t between ? and ? order by abs(t-?) limit 1',(run,g,t-900,t+900,t)).fetchone()
    j=json.loads(p); [j.pop(k,None) for k in('group','instance_id')]
    print(f"{(t-st)/1000:7.1f} {M[g]} {math.hypot(m[0]/100-x,m[1]/100-y) if m else -1:4.0f} yd {f}.{ty} {json.dumps(j)[:210]}")
