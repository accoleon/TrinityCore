"""gates.py: +20 snow field, pull 22 beside the fight of pulls 16-21: the first second every gate is open, by rule variant. chance = 22 and the Avatar's pull 24 beside what lives (recorded healths), limit 0.20; wind: way there and back + 3 s, 'whole' to the creature itself, 'reach' to where the puller's 30 yd spell reaches it and from there to the nearest shelter
(way = straight yards x 1.15, 7 yd/s, tank where it was recorded)"""
from gproj import *
R=ROUTE['blood']; P22=[(4474.9,-5443.9),(4471.0,-5443.0)]
K={'qr':dict(aa=(689,51,76,97),ab=(597,41,79,96),ac=(590,44,79,53),ad=(590,56,82,100)),'qf':dict(aa=(552,52,73,85),ab=(563,58,77,146),ac=(649,79,108,128),ad=(575,40,69,81))}
K2={'qr':dict(aa=74,ab=63,ac=52,ad=77),'qf':dict(aa=71,ab=72,ac=105,ad=64)}
for S_ in('qr','qf'):
  for P in (Q if S_=='qr' else list(mj.load('/tmp/qw/qf/p'))):
    s=P['s']
    if s not in K[S_]: continue
    A,st,wind,was=K[S_][s]; ser=C.defaultdict(list); dead=set(); eng={}
    for e in P['ev']:
        d=e[4]
        if e[2]=='damage' and e[3]=='done' and d.get('target_entry'):
            ser[d['target_guid']].append((e[0],d['amount'])); 
            if d.get('killed'): dead.add(d['target_guid'])
        if e[2]=='pull' and e[3]=='engaged' and d.get('spawn_id'): eng[d['guid']]=(d['spawn_id'],d['entry'],e[0])
    tk=[g for g,x in P['mem'].items() if x=='Blood'][0]; pos=[(e[0],e[5],e[6]) for e in P['ev'] if e[1]==tk and e[5]]
    dec=[(e[0],e[4]) for e in P['ev'] if e[2]=='pull' and e[3]=='capacity' and e[4].get('result')=='decide']; rowd=min(dec,key=lambda x:abs(x[0]-A-st))[1]
    if 'tank_reach_slope' not in rowd: rowd=F['DEC'][s][0][1]
    n=[T(20,ENT[x],4.,0.,None,1) for r in(22,24) for x in R[r] if x in ENT]
    def liv(u): return [T(20,en,0,1.,l,0) for g,(sp,en,t0) in eng.items() if t0<=u and u-t0<200 and sp not in R[22]+R[24] and g in dead for l in [sum(a for x,a in ser[g] if x>u)] if l>0]
    ch={t:project(L,s,rowd,liv(A+t)+n,4.)['x'] for t in range(st,st+25)}; way={}; turn={}; SH=[(4400,-5530),(4419,-5509),(4495,-5536),(4519,-5534),(4465,-5396),(4453,-5461)]
    for t in ch:
        x=min(pos,key=lambda q:abs(q[0]-A-t)); a=min(P22,key=lambda a:math.dist(x[1:],a)); D_=math.dist(x[1:],a); way[t]=1.15*D_; f=max(0,1-30/1.15/D_); c=(x[1]+(a[0]-x[1])*f,x[2]+(a[1]-x[2])*f); turn[t]=1.15*min(math.dist(c,v) for v in SH)
    whole=lambda t: way[t]/7+min(37,way[t])/7+3; reach=lambda t:(way[t]-30)/7+min(turn[t],way[t]-30)/7+3
    first=lambda b,need: next((t for t in ch if t>=st+b and ch[t]<=.2 and need(t)<=wind-t),None)
    print(S_,s,f'stand +{st}, wind +{wind}, 22 decided +{was};','chance at the stand %.2f, +4 s %.2f, +8 s %.2f;'%(ch[st],ch[st+4],ch[st+8]),'way %.0f/%.0f yd;'%(way[st],way[st+8]),'| first open second: stand bound 8 s whole',first(8,whole),'reach',first(8,reach),'chance there',round(ch.get(first(8,reach),-1),2),'| seconds sooner',was-(first(8,reach) or was),'| living then',len(liv(A+(first(8,reach) or was))),'| stand not shortened, reach alone',next((t for t in ch if t>=K2[S_][s] and ch[t]<=.2 and reach(t)<=wind-t),None))
