"""broken.py ARCHIVE: every pool use that ended without a fish: its length, what struck the user in the last second, and when the puller opened the carried pack"""
import os,sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from common import *
for k,(lab,run,inst,start,end) in KEYS.items():
    for t,g,p in rows(k,'gate','use_end'):
        if p.get('result')=='landed' or p.get('use_entry') not in(245638,245698): continue
        hit=c.execute("select u.name,d.spell from damage_taken d left join unit u on u.id=d.source where d.guid=? and d.t between ? and ?",(g,t-1000,t+200)).fetchall()
        tank=[x for x in guids(k) if MEMBERS[x][2]==250][0]
        eng=[round(sec(k,u)) for u,_,q in rows(k,'pull','engaged') if t-25000<=u<=t]
        pos=lambda w:c.execute("select x/100.0,y/100.0 from member_sample where guid=? and t between ? and ? order by abs(t-?) limit 1",(w,t-2000,t+2000,t)).fetchone()
        a,b=pos(g),pos(tank); print(lab,round(sec(k,t)),SPEC.get(MEMBERS[g][2]),'use ms',p.get('ms'),'hit',sorted(set(hit),key=str)[:3],'tank yd',round(((a[0]-b[0])**2+(a[1]-b[1])**2)**.5) if a and b else '-','creatures engaged at',sorted(set(eng)))
