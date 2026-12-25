# the stretch per key over its log: seconds, share, deaths, the Avatar's tries. usage: waves.py DB RUN
import sys,sqlite3,pickle,statistics as S,collections as C
from parts import *
refs={r['run']:r for r in pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903nm-spirit/work/refs.pkl','rb'))}
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); by=C.defaultdict(list); clean=0; n=0
for inst,route,st in d.execute("select instance_id,route,started_ms from keystone_run where run_id=? order by route,instance_id",(run,)).fetchall():
    L=log(route,refs)['b']; x=ours(d,run,inst,route,st)
    if not x: print(route,inst,'no stretch'); continue
    b=x['b']; end=b[4]; sec=(end or x['now'])-b[0]; ls=L[4]-L[0]; al=0
    # members dead at once: deaths within 30 s of each other
    m=max([sum(t<=q<t+30 for q in x['dead']) for t in x['dead']] or [0]); n+=1; clean+=end is not None and not x['dead']
    if end: by[route].append(sec/ls)
    print(f"{route} key {inst}: {'Avatar dead' if end else 'NOT DONE'} {sec:.0f} s log {ls:.0f} = {sec/ls:.2f} deaths {len(x['dead'])} most in 30 s {m} parts",[None if v is None else round(v['sec']) for v in rows(x)])
print({k:(len(v),round(S.median(v),2)) for k,v in by.items()},'keys done without a death',clean,'of',n)
