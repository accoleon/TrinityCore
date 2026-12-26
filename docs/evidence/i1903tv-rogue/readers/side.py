"""side.py: beside The Hoardmonger, seconds 1 to 11: creatures within 10 yd behind him (away from the tank) and the most at a place 60 degrees or more off his front."""
from geo import *
import statistics as st
d=sqlite3.connect('file:tf.sqlite?mode=ro',uri=True);rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
for S in oload('tf.sqlite'):
    for t0,n in oanchors(S):
        if n!='The Hoardmonger': continue
        cs=tracks(S,t0,(d,rn,None));life={}
        for t,g,u,e,sp,am in S['dmg']:
            if t0-15<t<t0+40 and am>0: a=life.get(u);life[u]=(a[0] if a else t,t,e)
        out=[]
        for s in range(1,12):
            q=t0+s;K=near(S['pos'][S['tank']],q);al={u:near(cs.get(u,[]),q,4) for u,(a,b,e) in life.items() if a-3<=q<=b};al={u:x for u,x in al.items() if x}
            B=next((x for u,x in al.items() if life[u][2]==BOSS['x'] ),None) if 'x' in BOSS else next((x for u,x in al.items() if life[u][2]==241812),None)
            if not B or not K: continue
            f=math.atan2(K[2]-B[2],K[1]-B[1]);c=lambda r:sum(math.dist((B[1]+5*math.cos(f+r),B[2]+5*math.sin(f+r)),x[1:])<=10 for x in al.values())
            out.append((c(math.pi),max(c(z*math.pi/18) for z in range(6,31))))
        print(S['run'],out)
