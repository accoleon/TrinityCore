"""The first 15 s of the second gather over the log's best 15 s inside its own second gather (gathertime.py's seconds), and over the health the gathered creatures had: a party cannot deal more
than stands there. python3 own15.py <archive> <run> [...]"""
from base import *
W={'24953478':(89,170),'24460440':(129,191),'23320902':(119,190),'23351536':(97,175),'27677950':(73,144)}
for f,run in zip(sys.argv[1::2],map(int,sys.argv[2::2])):
    c=open_db(f); R=C.defaultdict(list); print('##',f)
    for n,i,s,rt,M in keys(c,run):
        r=rt[4:]
        if r not in ROUTES: continue
        G=gathered(c,run,M)
        if len(G)<2: R[r].append((n,None,0,0)); continue
        t=G[1]; ms=','.join(map(str,M))
        d=c.execute("select coalesce(sum(amount),0) from damage_done where run_id=? and guid in (%s) and t between ? and ?"%ms,(run,t,t+15000)).fetchone()[0]
        h=c.execute("select count(*),sum(m) from (select max(hp) m from creature_sample where run_id=? and instance_id=? and t between ? and ? group by unit)",(run,i,t-600,t+6000)).fetchone()
        R[r].append((n,d,h[0],h[1] or 0))
    for r in ROUTES:
        L=logbest(r)[0]; O=logbest(r,15,W[r][0],W[r][1]+15)[0]; v=[x[1]/L for x in R[r] if x[1] is not None]; o=[x[1]/O for x in R[r] if x[1] is not None]
        print(r,'log %.0fM (own second gather %.0fM) |'%(L/1e6,O/1e6),' '.join('%s %.2f(%d cr %.0fM)'%(n,d/L,k,h/1e6) if d is not None else n+' none' for n,d,k,h in R[r]),'| median %.2f, of the own second gather %.2f'%(st.median(v) if v else 0,st.median(o) if o else 0))
