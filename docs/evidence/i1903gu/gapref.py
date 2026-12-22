"""All stored references: a Tender's place at one Earth Bolt's start and the next, both over 10 yd from the tank, after a finished cast and after an interrupt."""
import sys; sys.path.insert(0,'/home/accoleon/.claude-personal/jobs/807c6d2c/tmp/sp')
from lib import *
import math,bisect,statistics as st
Z=[]
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    try: r=ref(x)
    except BaseException as ex: print(x,lv,'no log',ex); continue
    act,ab=r.master(); pl=r.players(); gid={a:v.get('gameID') for a,v in act.items()}; tank=[p for p,i in pl.items() if i['role']=='tank'][0]
    pos=defaultdict(list); casts=defaultdict(list); ints=defaultdict(list); stun=defaultdict(list)
    try:
      for q in (("Casts","Enemies"),("DamageTaken","Enemies"),("DamageTaken","Friendlies"),("Casts","Friendlies")):
        for e in r.events(*q,check=False):
            if q==("Casts","Enemies") and gid.get(e['sourceID'])==241814: casts[(e['sourceID'],e.get('sourceInstance') or 1)].append((r.fs(e['timestamp']),e['type'],e['abilityGameID']))
            if 'x' in e:
                k=(e['sourceID'],e.get('sourceInstance') or 1) if e.get('resourceActor')==1 else (e.get('targetID'),e.get('targetInstance') or 1)
                if gid.get(k[0])==241814 or k[0]==tank: pos[k].append((r.fs(e['timestamp']),e['x']/100,e['y']/100))
      for e in r.events("Interrupts","Friendlies",check=False): ints[(e.get('targetID'),e.get('targetInstance') or 1)].append(r.fs(e['timestamp']))
    except BaseException as ex: print(x,lv,'skipped',ex); continue
    for v in pos.values(): v.sort()
    def at(k,t,w=1.0):
        v=pos.get(k,[]); i=bisect.bisect(v,(t,)); c=[v[j] for j in(i-1,i) if 0<=j<len(v) and abs(v[j][0]-t)<=w]; return min(c,key=lambda a:abs(a[0]-t)) if c else None
    for k,cs in casts.items():
        B=[t for t,y,a in cs if y=='begincast']; F=[t for t,y,a in cs if y=='cast' and a==1241214]
        for a,b in zip(B,B[1:]):
            p,q,ta,tb=at(k,a),at(k,b),at((tank,1),a,3),at((tank,1),b,3)
            if not all((p,q,ta,tb)) or b-a>14: continue
            if min(math.hypot(p[1]-ta[1],p[2]-ta[2]),math.hypot(q[1]-tb[1],q[2]-tb[2]))<10: continue
            f=[t for t in F if a<t<a+3]; i=[t for t in ints[k] if a<=t<=a+2.7]
            if f or i: Z.append(('interrupted' if i else 'finished',round(b-a,1),round(math.hypot(q[1]-p[1],q[2]-p[2]),1),round(b-(i or f)[0],1),lv))
for w in('finished','interrupted'):
    z=[a for a in Z if a[0]==w]; print(w,'n',len(z),'start to start',st.median(a[1] for a in z),'free',st.median(a[3] for a in z),'walked',st.median(a[2] for a in z),sorted((a[3],a[2]) for a in z))
