"""The puller's waits for its healer (`healer_wait` rows) of each key: begin second, distance, what the two part by, the wait's length, and whether
it still begins once a wait needs its healer over 27.5 yd away (BotPullLead::BEGIN_YD; the wave ran without that).
python3 waits.py <archive> <run>"""
import sys,json
from common import *
c=open_db(sys.argv[1]); run=int(sys.argv[2]); n0=n1=0; kept=[]; gone=[]
for n,i,s,rt,M in keys(c,run):
    b=None
    for t,p in c.execute("select t,payload from event_row where run_id=? and guid in (%s) and t between ? and ? and type='chain' and payload like '%%healer_wait%%' order by t,id"%','.join(map(str,M)),(run,s,s+300000)).fetchall():
        p=json.loads(p)
        if p['result']=='healer_wait': b=(t,p); continue
        if not b: continue
        q=b[1]; ms=t-b[0]; now=q['healer_yd']>27.5
        (kept if now else gone).append(ms)
        print(f"{n} {rt:13} {(b[0]-s)/1000:6.1f} s at {q['healer_yd']:4.1f} yd apart {q['apart_yd_s']:5.1f} yd/s hurt {int(q['hurt'])} waited {ms/1000:4.1f} s, ends at {p['healer_yd']:4.1f} yd | {'begins' if now else 'does not begin'}"); b=None
for tag,v in (('begin',kept),('do not begin',gone)): print(tag,len(v),'under half a second',sum(x<500 for x in v),'seconds',round(sum(v)/1000,1))
