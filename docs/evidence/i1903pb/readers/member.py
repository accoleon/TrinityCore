"""Per member percent of health a key by role, `blood` keys against the +20 logs: member.py < taken.txt"""
import re,sys
from collections import defaultdict as D
from statistics import mean
R={'Blood':'tank','Guardi':'tank','Brewma':'tank','Vengea':'tank','Protec':'tank','Holy':'healer','Restor':'healer','250':'tank','104':'tank','65':'healer','257':'healer','264':'healer'}
A=D(list); side=route=None
for l in sys.stdin:
    if l.startswith('LOGS'): side='log'; continue
    if l.startswith('OURS'): side='ours'; continue
    m=re.match(r'(\S+) (\S+)\s*$',l)
    if m: route='logs' if side=='log' and m[2]=='+20' else m[2] if side=='ours' else None; continue
    m=re.match(r'\s+(\w+): ticks \d+ pct \d+\s+(.*)',l)
    if m and route:
        for x in m[2].split():
            s,v=x.split(':'); A[m[1],R.get(s,'dealer'),route].append(int(v.split('/')[1]))
for sp in ('Ward','Harsh','Cryo'):
    for ro in ('tank','healer','dealer'):
        b=mean(A[sp,ro,'logs']); print(sp,ro,'logs %.0f'%b,*('%s %.0f (%.2f)'%(r,mean(A[sp,ro,r]),mean(A[sp,ro,r])/b) for r in ('blood','log-23320902','log-23351536','log-24953478')))
