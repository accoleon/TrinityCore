"""errours.py OUT.json ARCHIVE [errand]: what errlog.py reads of a log, for every gathering use of every key of an archive up to The Hoardmonger; with `errand` for every errand at its order instead"""
import os,sys,bisect
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode=True
out=sys.argv[1]; mode=sys.argv[3] if len(sys.argv)>3 else 'use'; sys.argv=[sys.argv[0],sys.argv[2]]
from common import *
import math
from collections import defaultdict
G={245698:"pool",245638:"pool",245750:"berry",244941:"berry",245716:"barrel",245821:"urn"}
U=[]; CRIT={'Snake','Timid Treehopper'}
for k,(lab,run,inst,start,end) in KEYS.items():
    try: boss=boss_at(k) or end
    except Exception: boss=end
    gs=guids(k); gl=",".join(map(str,gs))
    pos={g:[(t,x/100,y/100) for t,x,y in c.execute("select t,x,y from member_sample where guid=? and run_id=? and t between ? and ? order by t",(g,run,start,boss+5000))] for g in gs}
    def at(g,t):
        s=pos[g]; i=bisect.bisect(s,(t,)); z=s[max(0,i-1):i+1]; return min(z,key=lambda q:abs(q[0]-t),default=None)
    mine=defaultdict(list); hitme=defaultdict(list); first={}
    for t,g,tg,kind,sp_ in c.execute(f"select t,guid,target,kind,spell from damage_done where run_id=? and t between ? and ? and guid in ({gl}) order by t",(run,start,boss)):
        if tg is None: continue
        first.setdefault(tg,(t,g)); 
        if kind!=2: mine[g].append((t,tg,sp_))
    for t,g,s,kind in c.execute(f"select t,guid,source,kind from damage_taken where run_id=? and t between ? and ? and guid in ({gl}) and source is not null order by t",(run,start,boss)):
        if s in first and first[s][0]<=t: pass
        else: first[s]=(t,None)
        hitme[g].append((t,s,'periodic' in str(kind).lower()))
    names={i:(n,low) for i,n,low in c.execute("select id,name,low from unit")}
    tank=next((g for g in gs if MEMBERS[g][2] in(250,104)),None); heal=next((g for g in gs if MEMBERS[g][2] in(65,264)),None)
    if mode=='use': L=[(t,g,G[p['use_entry']],p) for t,g,p in rows(k,'gate','use') if p.get('result')=='used' and p.get('use_entry') in G]
    else: L=[(t,g,G[p['use_entry']],p) for t,g,p in rows(k,'gate','errand') if p.get('use_entry') in G]
    H=sorted([u for g in gs for u,_,_ in mine[g]]+[u for g in gs for u,_,x in hitme[g] if not x])
    def left(t):
        i=bisect.bisect_right(H,t); e=t
        while i<len(H) and H[i]-e<=5000: e=H[i]; i+=1
        return (e-t)/1000
    for t,g,what,p in L:
        if t>boss: continue
        me=at(g,t); d=lambda o:0 if o==g else (lambda q:math.hypot(q[1]-me[1],q[2]-me[2]) if q and me else None)(at(o,t))
        def far(u):
            a,b=at(g,u),at(tank,u); return a and b and math.hypot(a[1]-b[1],a[2]-b[2])>30
        a,b=(t-12000,t+15000) if mode=='use' else (t,t+20000)
        trip=[(u,x,s) for u,x,s in mine[g] if a<=u<=b and far(u)]
        foll={s for u,s,_ in hitme[g] if a<=u<=b and far(u)}
        wake={names[x][0] for u,x,s in trip if first[x][1]==g and first[x][0]==u and names[x][0] not in CRIT}
        U.append(dict(left=left(t),log=lab,t=round(sec(k,t)),spec=SPEC.get(MEMBERS[g][2],'?'),what=what,party_fighting=sum(1 for h in gs if any(t-5000<=u<=t for u,_,_ in mine[h])),own_strikes=any(t-5000<=u<=t for u,_,_ in mine[g]),
            struck=any(t-5000<=u<=t and not z for u,_,z in hitme[g]),tank=d(tank),heal=d(heal),trip_hits=len(trip),trip_targets=len({x for _,x,_ in trip}),followers=len(foll),wakes=sorted(wake),leads=p.get('leads'),yd=p.get('yd')))
json.dump(U,open(out,'w'))
