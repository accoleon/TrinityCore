"""esc.py: every refused escape from Rotten Ground (spacing.step_back escape_too_far, the pool on the ground, not the announced throw) replayed on the navmesh: which of the asked orders finds a way out, how long its walk is"""
from lib import *; import nav,math,statistics as st
def cases():
    for s,k in KEYS:
        P=load(s,k); pools=[]; ticks=C.defaultdict(list)
        for e in P['ev']:
            d=e[4]
            if e[2]=='damage' and e[3]=='taken' and d.get('spell')==1297701: ticks[e[1]].append((e[0],d.get('health_removed',0)/max(1,d.get('max_hp',1))))
        for e in P['ev']:
            d=e[4]
            if e[2]=='avoid' and e[3]=='hazard' and d.get('spell_id')==1297701 and d.get('hazard_x'):
                if not any(math.hypot(p[1]-d['hazard_x'],p[2]-d['hazard_y'])<.5 and e[0]-p[0]<21 for p in pools): pools.append((e[0],d['hazard_x'],d['hazard_y']))
            if e[2]=='spacing' and e[3]=='step_back' and d.get('spell')=='Rotten Ground' and d['what']=='escape_too_far' and not d.get('point') and e[5] is not None:
                b=(e[5],e[6],d['bot_z']); act=[(p[1],p[2]) for p in pools if e[0]-20<=p[0]<=e[0]+.1]
                yield s,k,P['lv'],e[0],P['mem'][e[1]],b,act,[x for x in ticks[e[1]] if e[0]-.5<=x[0]<=e[0]+8],d
if __name__=='__main__':
    R=C.defaultdict(C.Counter); W=C.defaultdict(list); n=C.Counter()
    for s,k,lv,t,m,b,act,tk,d in cases():
        near=min((math.hypot(b[0]-x,b[1]-y) for x,y in act),default=99); c='no pool known' if near>5.2 else 'inside' if near<=4 else 'edge'
        hit='ticked' if tk else 'no tick'; n[c,hit]+=1
        if c!='inside': continue
        sp=nav.ranked(b,act)
        V={'as is':sp,'spread':nav.spread(sp,6,0),'first 4, then spread':nav.spread(sp,6,4),'spread 4 yd':nav.spread(sp,4,0)}
        for v,o in V.items():
            i,q,l,w=nav.ask(b,o,12); R[hit][v]+=l is not None
            if l is not None: W[hit,v].append(l)
        i,q,l,w=nav.ask(b,sp,400); R[hit]['any of all']+=l is not None; W[hit,'any of all']+=[l] if l is not None else []
        R[hit]['cases']+=1
        if len(tk)>1: print(s,k,round(t,1),m,'ticks',len(tk),round(sum(x[1] for x in tk),2),{v:(round(nav.ask(b,o,12)[2] or -1,1)) for v,o in V.items()},'z %.1f'%b[2])
    print(n)
    for h in R: print(h,dict(R[h]),{v:round(st.median(x),1) for (a,v),x in W.items() if a==h and x})
