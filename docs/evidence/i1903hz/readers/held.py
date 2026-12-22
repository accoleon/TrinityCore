"""Per chain with a jail wait: seconds held, by hazard and party, legs left; and from tagtomb's lines the seconds from the gather's begin to its stand."""
import re,subprocess,statistics as S
from common import *
H=[]; left=0; n=0
for P in parties():
    chain={}
    for r in P.ev("feature='pull' and type='chain' and json_extract(payload,'$.result') in('jail_wait','jail_go','jail_leave')"):
        d=r[5]; chain.setdefault((d['chain'],round((r[0]-P.o)/1000/200)),[]).append(((r[0]-P.o)/1000,d))
    for (c,_),v in sorted(chain.items()):
        left_=sum(1 for t,d in v if d['result']=='jail_leave'); left+=left_; h=max(d['held_ms'] for t,d in v)/1000; H.append(h)
        print(P.set,P.suf,'chain',c,'from %d s'%v[0][0],'held %.1f s'%h,'hazard' if any(d['why']=='hazard' for t,d in v) else '','rows',len(v),'left',left_,[d['name'] for t,d in v if d['result']=='jail_leave'])
if H: print('chains',len(H),'held median %.1f max %.1f sum %.0f s'%(S.median(H),max(H),sum(H)),'left',left)
out=subprocess.run(['python3','tagtomb.py'],capture_output=True,text=True).stdout
L=[(float(a),float(b)) for a,b in re.findall(r'gather begin ([-+\d.]+), stand ([-+\d.]+)',out)]
if L: print('gathers with the Avatar',len(L),'begin to stand median %.0f s'%S.median(b-a for a,b in L),'max %.0f'%max(b-a for a,b in L))
