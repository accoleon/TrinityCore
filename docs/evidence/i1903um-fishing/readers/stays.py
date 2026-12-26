"""stays.py LOG...: every stand of a member within 12 yd of a salmon pool: positions that stay within 1.2 yd for 4 s or more with no own cast.
start and end are intervals (last seen elsewhere .. first seen there; last seen there .. next seen elsewhere or next own cast), hits = damage taken inside,
alive = the party's damage events to creatures inside (others fight on), need = the placement (k-th needs k offerings) the catch had to precede."""
from track import *
from collections import defaultdict
rows=[]
for rid in sys.argv[1:]:
    try: r=ref(rid); act,sp=r.master(); pl=r.players(); tr=m.cor.tracks(r)
    except Exception as e: print(rid,'ERR',str(e)[:90]); continue
    DD=[(r.fs(e['timestamp']),e) for e in r.events('DamageDone','Friendlies',check=False)]
    boss=min((t for t,e in DD if act.get(e.get('targetID'),{}).get('name')=='The Hoardmonger'),default=0)
    own=defaultdict(list); place=[]
    for e in r.events('Casts','Friendlies',check=False):
        t=r.fs(e['timestamp']); w=e.get('sourceID')
        if w in pl and e.get('abilityGameID')!=1: own[w].append((t,sp.get(e['abilityGameID'])))
        if e.get('abilityGameID')==1239490 and e['type']=='cast' and t<boss+5: place.append(t)
    place.sort(); dt=defaultdict(list)
    for e in r.events('DamageTaken','Friendlies',check=False):
        if e.get('targetID') in pl: dt[e['targetID']].append(r.fs(e['timestamp']))
    for pool in('salmon458','salmon498'):
        x,y=O[pool]
        for p,s in tr.items():
            s=sorted((q[0],q[1],q[2]) for q in s if 20<q[0]<boss); i=0
            while i<len(s):
                j=i
                while j+1<len(s) and math.hypot(s[j+1][1]-s[i][1],s[j+1][2]-s[i][2])<1.2: j+=1
                a,b=s[i][0],s[j][0]; d=math.hypot(s[i][1]-x,s[i][2]-y)
                if d<12 and b-a>=4:
                    c=sorted(t for t,_ in own[p] if t<=a+1); nx=[(t,n) for t,n in own[p] if t>a+1]
                    ncast=min(nx) if nx else (999,'')
                    lo=max([s[i-1][0] if i else 0]+c[-1:]); hi=min(s[j+1][0] if j+1<len(s) else 999,ncast[0])
                    ct=[n for t,n in own[p] if a+1<t<b-.3]
                    oth=sum(1 for t,e in DD if a<=t<=b and e.get('sourceID') in pl and e.get('sourceID')!=p); me=sum(1 for t,e in DD if a<=t<=b and e.get('sourceID')==p)
                    k=next((k+1 for k,t in enumerate(place) if t>b),None)
                    print(f"{rid} {pool} {pl[p]['spec'][:14]:14} {d:4.0f}yd start {lo:.1f}..{a:.1f} end {b:.1f}..{hi:.1f} = {b-a:.0f}-{hi-lo:.0f}s hits {sum(a<t<b for t in dt[p])} casts-in {len(ct)} own-dmg {me} others-dmg {oth} next cast {ncast[1]} | placed {' '.join(f'{t:.0f}' for t in place)} boss {boss:.0f}")
                i=j+1
