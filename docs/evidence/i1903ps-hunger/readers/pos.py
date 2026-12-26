import re,collections as C,sqlite3
# log: x,y belong to the actor whose resources are shown: source for casts/damage done with resourceActor=1; for DamageTaken/Healing the target
P=C.defaultdict(dict)
for l in open('/tmp/ps_log.txt'):
    f=l.rstrip('\n').split('|')
    if len(f)<8: continue
    m=re.search(r' x=(-?\d+) y=(-?\d+)',f[7])
    if not m: continue
    t=float(f[0]); 
    who=f[3] if f[1]=='CastsF' else f[6] if f[1] in('DamagF','HealiF') else None
    if who in('Guardi','Restor','Arcane','Arms','Subtle'): P[who].setdefault(int(t),(int(m[1])/100,int(m[2])/100))
print('LOG'); 
for s in range(95,178,3):
    print(s,{w:next((P[w][q] for q in (s,s+1,s+2) if q in P[w]),None) for w in('Guardi','Restor','Arcane','Arms','Subtle')})
N={264:'RSham',62:'Arcane',261:'Sub',104:'Guard',71:'Arms'}
for db,k in (('pd',9),('pd',10),('pg',9),('pd',6),('oy',11)):
    d=sqlite3.connect(f'file:/home/accoleon/.claude-personal/jobs/dfafac33/tmp/{db}.sqlite?mode=ro',uri=True)
    rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
    M={N[s]:g for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
    print(db,k)
    for s in range(86,190,4):
        o={}
        for w in('Guard','RSham','Arcane','Arms','Sub'):
            r=d.execute('select x/100.0,y/100.0,100*hp/max_hp from member_sample where run_id=? and guid=? and t<=? and t>? order by t desc limit 1',(rn,M[w],st+s*1000,st+s*1000-6000)).fetchone()
            o[w]=r and (round(r[0]),round(r[1]),r[2])
        print(s,o)
