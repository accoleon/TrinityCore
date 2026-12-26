"""rootlog.py: every cast of the logged and our members between a Glacial Tomb's root and Pulverize's landing: the own casts that end the root of a held member with
their second before the landing, everything a held member presses, and what others cast at a held member."""
from ev import *
from sec import at
from pair import pairs
import math,sys
END={1044:'Blessing of Freedom',116841:"Tiger's Lust",58875:'Spirit Walk',212552:'Wraith Walk',20589:'Escape Artist',100:'Charge',227847:'Bladestorm',446035:'Bladestorm',768:'Cat Form',5487:'Bear Form',1953:'Blink',781:'Disengage',1856:'Vanish',31224:'Cloak of Shadows',642:'Divine Shield',45438:'Ice Block',47585:'Dispersion',53271:"Master's Call",1022:'Blessing of Protection',6940:'Blessing of Sacrifice',186265:'Turtle',36554:'Shadowstep',185313:'Shadow Dance'}
L,O=allsets();O=[(f"{d}-{S['label']}",S) for d in('wc','wd') for S in base.keys(d)]
sp=lambda S,g:str(S['members'][g][1])
for nm,X in(('LOGS',L),('OURS',O)):
    held=C.Counter();inn=C.Counter();own=C.defaultdict(list);oth=C.defaultdict(list);allc=C.defaultdict(C.Counter);hit=C.Counter();still=C.Counter();n=0
    for name,S in X:
        nam=lambda s:END.get(s) or (S['names'].get(s,S['names'].get(str(s),s)) if S['names'] else s)
        if 'casts' not in S:
            S['casts']=[(t,g,p.get('spell'),p.get('target_guid')) for t,g,f,ty,p in S['ev'] if ty=='root_free']
        for w,ms,b,land,A in pairs(S):
            n+=1
            for g,(f,l,k,d) in ms.items():
                if g==S['tank'] or f>land+.5: continue
                s=sp(S,g);held[s]+=1;p,a=at(S,g,f),at(S,A,f)
                near=bool(p and a and math.dist(p,a)<=13.5);inn[s]+=near
                still[s]+=l>land-1;hit[s]+=any(r[4]==1240280 and r[1]==g and abs(r[0]-land)<1 for r in S['taken'])
                for t,c,x,tg in S['casts']:
                    if not f-1.2<=t<=land+.3: continue
                    if c==g and tg in(g,None,'None.0','-1.0') or c==g and x in END:
                        allc[s][nam(x)]+=1
                        if x in END: own[(s,END[x])].append((round(land-t,1),'in' if near else 'out',round(l-t,1),name[3:11],round(land),len(ms)))
                    elif tg==g and c!=g: oth[(sp(S,c),nam(x))].append(round(land-t,1))
    print(nm,'waves',n);print(' held off the tank',dict(held));print(' of them within the strike',dict(inn));print(' ticks still in the last second',dict(still),'hit',dict(hit))
    print(' OWN root enders: (seconds before the landing, in the strike, last tick after the cast, log, landing, members held)')
    for k,v in sorted(own.items()): print('  ',k,len(v),v[:14])
    print(' BY OTHERS at a held member: seconds before the landing')
    for k,v in sorted(oth.items(),key=lambda x:-len(x[1])): print('  ',k,len(v),sorted(v)[:12])
    print(' ALL self casts of held members')
    for s,c in allc.items(): print('  ',s,c.most_common(14))
