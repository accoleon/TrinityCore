"""pools.py ARCHIVE...: pool uses by the least distance to the puller during the use and whether creatures struck the party meanwhile: landed and missed"""
import os,sys,subprocess
if len(sys.argv)>2:
    for a in sys.argv[1:]: subprocess.run([sys.executable,__file__,a])
    sys.exit()
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from common import *
from collections import Counter
N=Counter()
for k,(lab,run,inst,start,end) in KEYS.items():
    tank=[x for x in guids(k) if MEMBERS[x][2]==250][0]
    for t,g,p in rows(k,'gate','use_end'):
        if p.get('use_entry') not in(245638,245698) or g==tank: continue
        b=t-(p.get('ms') or 0); P=lambda w:c.execute("select t/500,x/100.0,y/100.0 from member_sample where guid=? and t between ? and ?",(w,b,t)).fetchall()
        T={s:(x,y) for s,x,y in P(tank)}; d=[((x-T[s][0])**2+(y-T[s][1])**2)**.5 for s,x,y in P(g) if s in T]
        fight=c.execute(f"select count(*) from damage_taken where guid=? and source is not null and t between ? and ?",(tank,b,t)).fetchone()[0]>0
        N['landed' if p['result']=='landed' else 'missed','puller struck within 25 yd' if fight and d and min(d)<=25 else 'other']+=1
print(sys.argv[1],dict(N))
