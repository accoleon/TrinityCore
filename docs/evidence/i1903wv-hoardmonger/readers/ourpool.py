"""ourpool.py ARCHIVE...: every pool use of a member: pool, landed or broken, distance to the puller, seconds from the use's begin to the pack's opening order and to the first blow on the puller, what struck the user, what else was still to be gathered"""
import sys,os,subprocess,json
if len(sys.argv)>2:
    for a in sys.argv[1:]: subprocess.run([sys.executable,__file__,a])
    sys.exit()
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode=True
from common import *
for k,(lab,run,inst,start,end) in KEYS.items():
    tank=[x for x in guids(k) if MEMBERS[x][2]==250][0]; b0=boss_at(k)
    car=[(t,p['result']) for t,g,p in rows(k,'pull','carry') if p.get('boss')==241812]
    op=[t for t,r in car if r=='boss_opening']; ga=[t for t,r in car if r=='gather']; left=[t for t,r in car if r=='opening_left']
    eng=[(t,p.get('name')) for t,g,p in rows(k,'pull','engaged')]
    ends=[(t,p) for t,g,p in rows(k,'gate','use_end')]
    for t,g,p in rows(k,'gate','use_end'):
        if p.get('use_entry') not in(245638,245698): continue
        b=t-(p.get('ms') or 0); P=lambda w,a,z:c.execute("select t/500,x/100.0,y/100.0 from member_sample where guid=? and t between ? and ?",(w,a,z)).fetchall()
        T={s:(x,y) for s,x,y in P(tank,b,t)}; d=[((x-T[s][0])**2+(y-T[s][1])**2)**.5 for s,x,y in P(g,b,t) if s in T]
        tk=[(u-b)/1000 for u, in c.execute("select t from damage_taken where guid=? and source is not null and t between ? and ? order by t",(tank,b,t))]
        me=[((u-b)/1000,s) for u,s in c.execute("select t,spell from damage_taken where guid=? and source is not null and t between ? and ? order by t",(g,b,t+500))]
        r=lambda v:[round((u-b)/1000,1) for u in v if b-60000<u<t+30000]
        print(lab,p['spawn'],MEMBERS[g][1][:6],'puller' if g==tank else '',p['result'],'ms',p.get('ms'),'at',round(sec(k,b)),'boss',round(sec(k,b0)) if b0 else None,'puller yd',(round(min(d)),round(max(d))) if d else None,'puller struck from',tk[:1],'user struck',[(round(a,1),s) for a,s in me[:3]],'opening',r(op),'gather',r(ga),'left',r(left),'engaged',[(round((u-b)/1000,1),n) for u,n in eng if b-3000<u<t][:4])
