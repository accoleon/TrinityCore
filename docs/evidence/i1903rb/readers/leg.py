"""leg.py: each pull brought beside a fight (route pulls 16-27, both sets): way of the puller until its first strike or spell takes a creature of that pull: seconds, yards straight, speed; and then to its next stand"""
from lib import *; import math,re,statistics as S
R={}
for l in open('/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide'):
    m=re.match(r'route keystone/blood (\d+) spawn ([\d,]+)',l)
    if m: R[int(m[1])]=[int(x) for x in m[2].split(',')]
out=[]
for s,k in KEYS:
    P=load(s,k); ev=P['ev']; tk=[g for g,x in P['mem'].items() if x=='Blood'][0]; pos=[(e[0],e[5],e[6]) for e in ev if e[1]==tk and e[5]]
    for e in ev:
        d=e[4]
        if not(e[2]=='pull' and e[3]=='leftover' and d.get('result')=='overlap' and 16<=(d.get('route_pull') or 0)<=27): continue
        t=e[0]; r=d['route_pull']; en=[(q[0],q[4]) for q in ev if q[2]=='pull' and q[3]=='engaged' and q[4].get('spawn_id') in R[r] and t<q[0]<t+40]
        if not en: continue
        c=en[0][0]; a=min(pos,key=lambda q:abs(q[0]-t)); b=min(pos,key=lambda q:abs(q[0]-c)); cr=(en[0][1]['x'],en[0][1]['y'])
        path=0;w=[q for q in pos if t<=q[0]<=c]; 
        for u,v in zip(w,w[1:]): path+=math.dist(u[1:],v[1:])
        st=next((q[0] for q in ev if q[2]=='pull' and q[3]=='chain' and q[4].get('result')=='stand' and q[0]>c),0)
        out.append((d.get('beside_yd') or 0,c-t,math.dist(a[1:],b[1:]),path,math.dist(b[1:],cr),st-c,s,k,P['lv'],r))
for o in sorted(out): print('%.0f yd to it: contact %.1f s, puller moved %.0f yd (path %.0f, %.1f yd/s), creature then %.0f yd off, stand %.1f s later'%(*o[:4],o[3]/max(.1,o[1]),*o[4:6]),*o[6:])
g=[o for o in out if o[0]>50]; print('over 50 yd n',len(g),'contact s median %.1f max %.1f; rule (yd*1.15/7) median %.1f'%(S.median(o[1] for o in g),max(o[1] for o in g),S.median(o[0]*1.15/7 for o in g)),'speed median %.1f'%S.median(o[3]/o[1] for o in g))
