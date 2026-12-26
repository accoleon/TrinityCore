# unused.py <archive> <run> <deaths.txt>: what the archive holds in the 4 s before each death with a fitting defensive ready and unused
import sqlite3,json,sys,re,collections as C
from defs import *
d=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); rn=int(sys.argv[2]); st={r[0]:(r[1],r[2]) for r in d.execute('select id,started_ms,instance_id from keystone_run where run_id=?',(rn,))}
ID=C.defaultdict(set)
for s,v in D.items(): ID[v[0]].add(s)
for l in open(sys.argv[3]):
    m=re.match(r'key (\d+) (\S+) (\d+) s .*?\) (\S+) \| (.*?) \| (\d+)%.*ready, unused: (.*)',l)
    if not m or m[7].startswith('-'): continue
    k=int(m[1]); t=st[k][0]+int(m[3])*1000; names=re.findall(r'([A-Z][A-Za-z ]+?) \(',m[7]); ids={s for n in names for s in ID[n]}
    row=min(d.execute('select guid,t,hp,max_hp from damage_taken where run_id=? and instance_id=? and killed=1 and t between ? and ?',(rn,st[k][1],t-1500,t+1500)).fetchall(),key=lambda x:abs(x[1]-t)); g,t=row[:2]
    hp=[(a-t,round(100*h/m_)) for a,h,m_ in d.execute('select t,hp,max_hp from damage_taken where run_id=? and guid=? and t between ? and ? and max_hp>0 order by t',(rn,g,t-3500,t))]
    print('\n',m[1],m[2],m[3]+' s',m[4],names,'health before hits',hp[:1]+hp[len(hp)//2:len(hp)//2+1]+hp[-1:])
    c=C.Counter()
    for f,ty,a,p in d.execute("select feature,type,t,payload from event_row where run_id=? and guid=? and t between ? and ?",(rn,g,t-4000,t)):
        p=json.loads(p); s=str(p.get('spell',''))
        if any(str(i) in s for i in ids) or ty in('deadly','defensive_worth') or (f=='timeline' and ty=='defensive'): c[f,ty,s[:26],p.get('gate') or p.get('state') or p.get('what') or '',p.get('reason') or '']+=1
    print('   ',dict(c))
    au=[x[0] for x in d.execute("select distinct spell from member_aura where run_id=? and guid=? and t between ? and ?",(rn,g,t-4000,t))] if 'guid' in [z[1] for z in d.execute('pragma table_info(member_aura)')] and 't' in [z[1] for z in d.execute('pragma table_info(member_aura)')] else None
