"""putrid.py ARCHIVE...: per The Hoardmonger fight: Putrid Burst 1245593 and Hearty Bellow 1235125 hits on members (share of maximum health taken off, absorbs apart), and the bursts within 3 s of a bellow on the same member"""
import sqlite3,sys,statistics as S
from collections import Counter,defaultdict
SPEC={250:"Blood",65:"Holy",71:"Arms",262:"Elemental",261:"Subtlety"}
P=[];B=[];both=[];fights=0;hitcasts=Counter()
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); sp=dict(c.execute("select guid,spec from keystone_member"))
    fights+=c.execute("select count(*) from encounter where name='The Hoardmonger'").fetchone()[0]
    H=defaultdict(list)
    for t,g,s,r,m,a,h,i in c.execute("select t,guid,spell,health_removed,max_hp,absorbed,hp,instance_id from damage_taken where spell in(1245593,1235125) and kind not like '%periodic%' order by t"):
        (P if s==1245593 else B).append(((r or 0)/(m or 1),SPEC.get(sp.get(g),'?'),(a or 0)/(m or 1))); H[g].append((t,s,r/(m or 1),i))
        if s==1245593: hitcasts[f,i,t//200]+=1
    for g,v in H.items():
        for t,s,r,i in v:
            if s==1245593:
                for u,q,z,_ in v:
                    if q==1235125 and abs(u-t)<=3000: both.append((f[:2],i,SPEC.get(sp.get(g)),round((t-u)/1000,1),round(r,2),round(z,2)))
q=lambda v:f"n {len(v)} median {S.median(v):.2f} max {max(v):.2f}" if v else 'none'
print('fights',fights,'putrid hits',q([x[0] for x in P]),'bursts',len(hitcasts),'hearty direct',q([x[0] for x in B]))
for s in ("Blood","Holy","Arms","Elemental","Subtlety"): print(' ',s,'putrid',q([x[0] for x in P if x[1]==s]),'| hearty',q([x[0] for x in B if x[1]==s]))
print('both within 3 s on a member (key, member, s after the bellow, burst, bellow):',both)
