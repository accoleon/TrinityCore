"""rates.py NAME=ARCHIVE ...: per boss, the hits of the announced strikes on members (a hit with a health share, no tick after the first within 1.5 s) and Rotten Ground's ticks; the last archive against the others by Fisher's exact test over fights."""
import sqlite3,sys,math
S={1235795:'Shattering Frostspike',1235635:'Raging Squall',1247030:'Poison Spear Volley',1297701:'Rotten Ground'}
def fisher(a,n,b,m):
    k=a+b; P=lambda x: math.comb(n,x)*math.comb(m,k-x)/math.comb(n+m,k); return sum(P(x) for x in range(max(0,k-m),min(k,n)+1) if P(x)<=P(a)*1.0000001)
R={}; A=[x.split('=') for x in sys.argv[1:]]
for n,f in A:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True)
    for boss,sp in (('The Hoardmonger',(1297701,)),('Sentinel of Winter',(1235795,1235635))):
        F=c.execute("select k.id,c.begin_ms,c.end_ms from creature_combat c join unit u on u.id=c.unit join keystone_run k on k.run_id=c.run_id and k.instance_id=c.instance_id where u.name=? and c.begin_ms>=k.started_ms and c.end_by='killed'",(boss,)).fetchall()
        for s in sp:
            h=[c.execute('select count(*) from damage_taken where spell=? and damage>0 and t between ? and ? and guid in (select guid from keystone_member where keystone_run=?)',(s,b,e+3000,k)).fetchone()[0] for k,b,e in F]
            R[n,S[s]]=(len(F),sum(h),sum(x>0 for x in h))
for s in ('Rotten Ground','Shattering Frostspike','Raging Squall'):
    print(s,' | '.join(f'{n}: {R[n,s][1]} hits in {R[n,s][2]} of {R[n,s][0]} fights' for n,_ in A))
    l=A[-1][0]; o=[R[n,s] for n,_ in A[:-1]]; print('   fights with a hit against the archives p =',round(fisher(R[l,s][2],R[l,s][0],sum(x[2] for x in o),sum(x[0] for x in o)),3))
