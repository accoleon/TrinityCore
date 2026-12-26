import pickle,collections as C,statistics as S,math,bisect
from log import q,key,REFS
A=C.defaultdict(list)
import sys
CUT=float(sys.argv[1]) if len(sys.argv)>1 else 1e9
REFS=sys.argv[2].split(',') if len(sys.argv)>2 else REFS
for x in REFS:
    d=pickle.load(open(f'log-{x}.pkl','rb')); T={k:[e for e in v if (e['timestamp']-d['zero'])/1000<=CUT] for k,v in d['T'].items()}; act=d['act']; pl=d['pl']; fs=lambda e:(e['timestamp']-d['zero'])/1000
    P=d['pos']
    def near(i,t,tol=1.0):
        L=P.get(f'{i}.0') or []; k=bisect.bisect(L,[t]); b=[z for z in L[max(0,k-1):k+1] if abs(z[0]-t)<=tol]
        return min(b,key=lambda z:abs(z[0]-t)) if b else None
    dt=T['DamageTaken','Friendlies']; dd=T['DamageDone','Friendlies']
    G=(241813,); gid=lambda i:(act.get(i) or {}).get('gameID')
    first={}; last={}; dead={}
    for e in dd:
        if gid(e.get('targetID')) in G: k=key(e,'target'); first.setdefault(k,fs(e)); last[k]=fs(e)
    for e in T['Deaths','Enemies']:
        if gid(e.get('targetID')) in G: dead[key(e,'target')]=fs(e)
    casts=[(fs(e),key(e,'source')) for e in T['Casts','Enemies'] if e.get('abilityGameID')==1297699 and e['type']=='cast']
    sup=[(fs(e),e['targetID'],key(e,'source'),e.get('x'),e.get('y')) for e in dt if e.get('abilityGameID')==1297699 and e.get('targetID') in pl]
    tick=[(fs(e),e['targetID'],(e.get('amount')or 0)+(e.get('absorbed')or 0),e.get('hitPoints'),e.get('maxHitPoints'),key(e,'source')) for e in dt if e.get('abilityGameID')==1297701 and e.get('targetID') in pl]
    aur=[(fs(e),e['type'],e.get('targetID')) for e in T['Debuffs','Friendlies'] if e.get('abilityGameID')==1297701]
    ap=[a for a in aur if a[1]=='applydebuff']; rm=[a for a in aur if a[1]=='removedebuff']
    life=[dead.get(k,last[k])-first[k] for k in first]
    C1=C.Counter(k for _,k in casts)
    print(x,'gatherers',len(first),'life',q(life),'throws',len(casts),'hits',len(sup),'ticks',len(tick),'applied',len(ap),'first at %.0f'%min(first.values()), 'gatherers alive-s %.0f'%sum(life),'tick times',sorted({int(t[0]//10*10) for t in tick}))
    A['ticks per throw'].append(len(tick)/max(1,len(casts))); A['applied per throw'].append(len(ap)/max(1,len(casts))); A['casts/min']+= [60*C1[k]/l for k,l in zip(first,life) if l>5]
    A['throws per key'].append(len(casts)); A['gatherer-seconds'].append(sum(life)); A['life']+=life
    for a in ap:
        r=[z[0] for z in rm if z[2]==a[2] and z[0]>=a[0]]
        dur=(min(r)-a[0]) if r else 20
        A['stay s'].append(dur); n=sum(1 for t in tick if t[1]==a[2] and a[0]<=t[0]<=a[0]+dur+.05); A['ticks per stay'].append(n)
        own=[s for s in sup if s[1]==a[2] and .8<=a[0]-s[0]<=1.3]; A['own pool at opening' ].append(1 if own else 0)
        A['role '+pl[a[2]]['role']].append(n)
    for s in sup:
        p=near(s[1],s[0]); z=near(s[1],s[0]+1.0,.6); z2=near(s[1],s[0]+2.0,.6)
        if p and z: A['moved in 1 s after hit'].append(math.hypot(z[1]-p[1],z[2]-p[2]))
        if p and z2: A['moved in 2 s after hit'].append(math.hypot(z2[1]-p[1],z2[2]-p[2]))
        # members within 4 yd of pool at 1.0
        if p:
            m=[near(i,s[0]+1.0) for i in pl]; A['members in pool at opening'].append(sum(1 for w in m if w and math.hypot(w[1]-p[1],w[2]-p[2])<=4))
    for t in tick: A['health pct at tick'].append(100*(t[3] or 0)/(t[4] or 1))
for k,v in A.items(): print(k,q(v),'sum %.0f mean %.2f'%(sum(v),sum(v)/max(1,len(v))))
