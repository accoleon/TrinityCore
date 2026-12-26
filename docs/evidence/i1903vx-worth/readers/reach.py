#!/usr/bin/env python3
"""reach.py FILE.sqlite...: at each death the seconds since the healer last cast each of its externals and Aura Mastery (READY: longer than the shortest time between two casts in the file),
whether Forbearance (25771) barred the member, the healer's distance in yards and life."""
import sys,os,sqlite3,collections as C
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import press
E={6940:'Sacrifice',1022:'Protection',633:'Lay on Hands',471195:'Lay on Hands',31821:'Aura Mastery'}
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); K=list(press.ours(f)); rec=C.defaultdict(list); P={}
    for k in K:
        for t,m,b,to in sorted(k.casts):
            if b in E: P.setdefault((k.name,E[b]),[]).append((t,to))
    for (n,e),v in P.items(): rec[e]+=[b[0]-a[0] for a,b in zip(v,v[1:]) if b[0]-a[0]>5]
    rec={e:min(v) for e,v in rec.items() if v}
    print(os.path.basename(f),'shortest recovery s',{e:round(v) for e,v in rec.items()})
    for k in K:
        i=k.name.split('-')[-1]; q,z=c.execute('select id,started_ms from keystone_run where instance_id=?',(int(i),)).fetchone(); M={g:(r,n) for g,r,n in c.execute('select guid,role,name from keystone_member where keystone_run=?',(q,))}
        h=[g for g,(r,_) in M.items() if r=='healer'][0]
        for t,m,sp,src in sorted(k.deaths):
            out=[]
            for e in ('Lay on Hands','Protection','Sacrifice','Aura Mastery'):
                v=[x for x,_ in P.get((k.name,e),[]) if x<t]; out.append(f"{e} {'never cast READY' if not v else f'{t-v[-1]:.0f} s ago'+(' READY' if t-v[-1]>=rec.get(e,1e9) else '')}")
            r=c.execute('select what from member_aura where guid=? and spell=25771 and t<=? order by t desc limit 1',(m,z+t*1000-50)).fetchone()
            a,b=(c.execute('select x,y,hp from member_sample where guid=? and t<=? order by t desc limit 1',(x,z+t*1000)).fetchone() for x in (m,h))
            print(' ',k.name,round(t),M[m][1],'|',', '.join(out),'|','Forbearance' if r and r[0]!=2 else 'no Forbearance','| healer',f'{(((a[0]-b[0])**2+(a[1]-b[1])**2)**.5)/100:.1f} yd','alive' if b[2] else 'dead')
