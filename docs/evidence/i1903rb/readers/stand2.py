"""stand2.py: the long stands: how far the tank stood from the gather's wait point each second (rows with its x,y), what came next: the leftover answers and the next begin"""
from lib import *; import math
for s,k in KEYS:
    P=load(s,k); ev=P['ev']; tank=[g for g,x in P['mem'].items() if x=='Blood'][0]
    pos=[(e[0],e[5],e[6]) for e in ev if e[1]==tank and e[5]]
    ch=[(e[0],e[4]) for e in ev if e[2]=='pull' and e[3]=='chain']
    for i,(t,d) in enumerate(ch):
        if d.get('result')!='stand': continue
        end=next(((u,q) for u,q in ch[i:] if q.get('result') in('collapsed','collapse_bound')),None)
        if not end or end[0]-t<=9: continue
        w=(d['wait_x'],d['wait_y']); far=[(round(u-t),round(math.dist(w,(x,y)))) for u,x,y in pos if t<=u<=end[0]+.5]
        o=[];
        for a,b in far:
            if not o or o[-1][1]!=b: o.append((a,b))
        nxt=[(round(e[0]-t),e[3],e[4].get('result'),e[4].get('why') or e[4].get('route_pull') or '',round(e[4].get('chance') or 0,2)) for e in ev if e[2]=='pull' and (e[3]=='leftover' or e[3]=='chain' and e[4].get('result')=='begin') and end[0]-1<e[0]<end[0]+40]
        print(s,k,P['lv'],round(t),'stand %.0f s'%(end[0]-t),'yd from the wait point',o[::max(1,len(o)//9)],'\n    next',nxt[:9])
