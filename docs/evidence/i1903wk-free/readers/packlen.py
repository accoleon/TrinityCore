"""packlen.py SET...: from the Avatar's first blow to the last kill of the ridge pack's creatures (creature_combat), with and without the Terra Rumbler (241911); the Avatar's life; deaths. Then Mann-Whitney p of each SET group against the first."""
import sys,sqlite3,statistics as st,math
import base
from ev import *
def rows(d):
    c=sqlite3.connect(f'file:{base.W}{d}/{d}.sqlite?mode=ro',uri=True);out=[]
    for S in base.keys(d):
        lo,hi,end=fight(S);u0={r[2] for r in S['dealt'] if lo-8<=r[0]<=hi};m={}
        for u,t,by,e in c.execute("select unit,end_ms,end_by,(select entry from unit where id=unit) from creature_combat where run_id=? and instance_id=? order by begin_ms",(S['run'],S['instance'])):
            if u in u0 and t: m[u]=((t-S['start'])/1000-lo,by,e)
        k=[(t,e) for t,by,e in m.values() if by=='killed' and t>0]
        out.append((hi-lo,max((t for t,e in k),default=0),max((t for t,e in k if e!=241911),default=0),sum(lo-8<=t<=end+3 for t,g in S['dead']),len({g for t,g in S['dead']}),S['label']))
    return out
def mw(a,b):
    n,m=len(a),len(b);u=sum((x>y)+.5*(x==y) for x in a for y in b);z=(u-n*m/2)/math.sqrt(n*m*(n+m+1)/12);return math.erfc(abs(z)/2**.5)
G=[[r for d in g.split(',') for r in rows(d)] for g in sys.argv[1:]]
for g,r in zip(sys.argv[1:],G):
    print(g,'fights',len(r),'| Avatar life %.1f'%st.mean(x[0] for x in r),'| pack %.1f median %.1f'%(st.mean(x[1] for x in r),st.median(x[1] for x in r)),'| without the Rumbler %.1f'%st.mean(x[2] for x in r),'| deaths',sum(x[3] for x in r),'| members dead at any time of the key',sum(x[4] for x in r),'| p against the first',[round(mw([x[i] for x in r],[x[i] for x in G[0]]),3) for i in(0,1,2)])
