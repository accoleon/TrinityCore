"""stand.py: every gather of the 16 keys: seconds from `chain stand` to `collapsed`/`collapse_bound`, the row's stand_ms, and the beside fight"""
from lib import *
for s,k in KEYS:
    P=load(s,k); st=None; out=[]; lo=None; begun=None
    for e in P['ev']:
        if e[2]!='pull': continue
        d=e[4]
        if e[3]=='leftover' and d.get('result')=='overlap': lo=e[0]
        if e[3]=='chain':
            r=d.get('result')
            if r=='begin': begun=e[0]
            if r=='stand': st=e[0]; beside=lo is not None and begun is not None and abs(lo-begun)<3
            if r in('collapsed','collapse_bound') and st: 
                if e[0]-st>9: out.append((round(st),round(e[0]-st,1),'beside' if beside else '',r[:12],d.get('near'),d.get('fighting')))
                st=None
    print(s,k,P['lv'],out)
