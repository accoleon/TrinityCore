"""otherv.py ARCHIVE...: hits of a damage dealer's area spell on a creature the tank had not struck (under 0.5 % of its health) by whom that creature attacked in the last sample before (tank, the dealer, healer or
another), and how many of these creatures swung at the dealer within 2.5 s, with the dealer's deaths in 3 s."""
import sys,subprocess
if len(sys.argv)>2:
    for a in sys.argv[1:]: print(a,flush=True); subprocess.run([sys.executable,__file__,a])
    sys.exit()
from common import *
import collections,bisect
tot=collections.Counter()
for k,(l,run,inst,s,e) in KEYS.items():
    t=guids(k,250)[0]; h=guids(k,65)[0]; low={c.execute("select guid from member_sample where guid=? limit 1",(g,)).fetchone()[0]:g for g in guids(k)}
    U={i:g for i,g in c.execute("select id,guid from unit where guid like 'Player%'")}
    nm={i:n for i,n in c.execute("select id,name from unit where guid like 'Player%'")}; who={i:SPEC[MEMBERS[g][2]] for i,n in nm.items() for g in guids(k) if MEMBERS[g][1]==n}
    mh=dict(c.execute("select unit,max(max_hp) from creature_sample where run_id=? and instance_id=? and t between ? and ? group by 1",(run,inst,s,e)))
    vt=collections.defaultdict(list)
    for x,un,tg in c.execute("select t,unit,target from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t",(run,inst,s,e)): vt[un].append((x,tg))
    by=collections.defaultdict(float); died=[(x,g) for x,g,_ in rows(k,'death','died')]; seen=set()
    G=",".join(map(str,guids(k)))
    for x,g,sp,tg,a in c.execute(f"select t,guid,spell,target,amount from damage_done where run_id=? and guid in ({G}) and t between ? and ? order by t",(run,s,e)).fetchall():
        if g==t: by[tg]+=a or 0; continue
        if g==h or tg not in mh or sp not in (845,446005,50622,260798,1464) or by[tg]*8>=.005*mh[tg] or (tg,g) in seen: continue
        seen.add((tg,g)); v=vt[tg]; i=bisect.bisect_left(v,(x,-1))-1
        w=who.get(v[i][1],'none') if i>=0 and x-v[i][0]<1600 else 'none'; w='tank' if w=='Blood' else 'healer' if w=='Holy' else 'itself' if w==SPEC[MEMBERS[g][2]] else w if w=='none' else 'other'
        sw=c.execute("select count(*) from damage_taken where guid=? and run_id=? and source=? and kind='melee' and t between ? and ?",(g,run,tg,x,x+2500)).fetchone()[0]
        tot[w]+=1; tot[w+' swung at it']+=sw>0; tot[w+' died']+=any(gg==g and 0<=d-x<=3000 for d,gg in died) and sw>0
print(len(KEYS),'plays',dict(sorted(tot.items())))
