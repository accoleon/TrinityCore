"""dths.py ARCHIVE: every member death: second, member, killer, health % each second over 6 s, yards to healer and tank, hits over 40000 of its last 3 s (seconds before, source, spell, removed and absorbed in thousands)."""
import sys
from common import *
ent={i:(n,e) for i,n,e in c.execute("select id,name,entry from unit")}
for k,v in KEYS.items():
    for t,g,p in rows(k,'death','died'):
        end=v[4]
        H=[round(100*h/max(m,1)) for h,m in c.execute("select hp,max_hp from member_sample where guid=? and t between ? and ? order by t",(g,t-6000,t))][::2]
        D=[(round((x-t)/1000,2),ent.get(s,('?',0))[0],sp,h//1000,(a or 0)//1000) for x,s,sp,h,a in c.execute("select t,source,spell,health_removed,absorbed from damage_taken where guid=? and t between ? and ? order by t",(g,t-3000,t+50)) if h>40000 or (a or 0)>40000]
        q=lambda x:c.execute("select x/100.,y/100. from member_sample where guid=? and t<=? order by t desc limit 1",(x,t)).fetchone()
        a=q(g); d=[(r,round(math.dist(a,q(guids(k,r)[0])),1)) for r in('healer','tank') if guids(k,r)[0]!=g]
        print(v[0],f'{sec(k,t):.1f}',who(g),'by',p.get('killer_name'),'hp',H,'yd',d,'\n     ',D)
