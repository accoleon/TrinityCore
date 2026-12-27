"""before.py ARCHIVE...: overlaps (90-200 s) that take a member under 35 %: its long defensive's last press in the 60 s before, and whether that press was on a loss that was over; ... and gifts of its own by the healer."""
import sys,sqlite3,json,subprocess
from collections import Counter
D,F=1238439,1238725; BIG={262:[108271],65:[498,642],71:[118038],261:[5277,31224]}
C=Counter();n=0
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True)
    for k,run,st in c.execute('select id,run_id,started_ms from keystone_run').fetchall():
        for g,nme,s in c.execute('select guid,name,spec from keystone_member where keystone_run=? and spec<>250',(k,)).fetchall():
            sec={}
            for t,sp in c.execute(f'select t,spell from damage_taken where guid=? and spell in ({D},{F}) and t between ? and ?',(g,st+90000,st+200000)): sec.setdefault((t-st)//1000,set()).add(sp)
            b=sorted(t for t,v in sec.items() if len(v)==2)
            if not b: continue
            runs=[[b[0],b[0]]]
            for t in b[1:]:
                if t-runs[-1][1]<=2: runs[-1][1]=t
                else: runs.append([t,t])
            for a,e in runs:
                lo=c.execute('select min(100.0*hp/max_hp) from damage_taken where guid=? and max_hp>0 and t between ? and ?',(g,st+a*1000,st+e*1000+2500)).fetchone()[0]
                if lo is None or lo>=35: continue
                n+=1; txt=[]
                P=c.execute(f"select t,spell from member_aura where guid=? and what=0 and spell in ({','.join(map(str,BIG[s]))}) and t between ? and ?",(g,st+a*1000-60000,st+e*1000+1500)).fetchall()
                kind='none pressed in 60 s'
                for t,sp in P:
                    w=c.execute("select payload from event_row where guid=? and type='defensive_worth' and t between ? and ? order by t desc limit 1",(g,t-2500,t+100)).fetchone()
                    d=json.loads(w[0]) if w else {}
                    past=d and d['spell']==sp and d['endangered'] and d['ahead_pct']<25
                    q=c.execute('select sum(coalesce(damage,0)+coalesce(absorbed,0)),max(max_hp) from damage_taken where guid=? and t between ? and ?',(g,t,t+8000)).fetchone(); land=100*(q[0] or 0)/(q[1] or 1e9)
                    kind='in the overlap' if t>=st+a*1000-6000 else 'before, on a loss that was over' if past else f"before, {'little' if land<40 else 'much'} landed"
                    txt.append(f"{(t-st)/1000-a:.1f}:{sp} {kind} landed {land:.0f}")
                gift=s==65 and c.execute(f"select count(*) from member_aura where spell=6940 and what=0 and caster=? and guid<>? and t between ? and ?",(g,g,st+a*1000-10000,st+e*1000+1000)).fetchone()[0]
                C[s,kind,'gave BoSac' if gift else '']+=1
print('overlaps under 35 %:',n)
for x,v in C.most_common(): print(v,x)
