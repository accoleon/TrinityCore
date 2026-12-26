"""handed.py ARCHIVE...: the Holy Paladin's own forecast (defensive_forecast, damage ahead in 3 s as a share of its health) while its Blessing of Sacrifice stands on another member and otherwise, and
its Divine Shields and Divine Protections pressed while it stands; the staged windows of the whole keys only: first 205 s and the snow field pull."""
import sys,subprocess
if len(sys.argv)>2:
    for a in sys.argv[1:]: subprocess.run([sys.executable,__file__,a])
    sys.exit()
from common import *
import statistics as st
A=[];B=[];ds=0;sa=0
for k,(l,run,inst,s,e) in KEYS.items():
    h=guids(k,65)[0]; names={i for i,n in c.execute("select id,name from unit where guid like 'Player%'") if n==MEMBERS[h][1]}
    iv=[]
    for g in guids(k):
        if g==h: continue
        o=None
        for t,w,ca in c.execute("select t,what,caster from member_aura where guid=? and run_id=? and spell=6940 and t between ? and ? order by t",(g,run,s,e)):
            if w==0: o=t
            elif w==2 and o: iv.append((o,t)); o=None
    sa+=len(iv)
    for t,_,p in rows(k,'controller','defensive_forecast',guid=h): (A if any(a+200<=t<=b for a,b in iv) else B).append(p['ahead_3s_pct'])
    ds+=sum(any(a<=t<=b for a,b in iv) for t, in c.execute("select t from member_aura where guid=? and run_id=? and what=0 and spell in (642,498)",(h,run)))
f=lambda v: f"n {len(v)} mean {st.mean(v):.1f} above 0 {100*sum(x>0 for x in v)/len(v):.0f} %" if v else 'none'
print(sys.argv[1].split('/')[-2],len(KEYS),'plays, Sacrifices',sa,'| while it stands:',f(A),'| otherwise:',f(B),'| own shields pressed while it stands',ds)
