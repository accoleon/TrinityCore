"""The six stored references at +20 to +25, first 260 s: the same series as dist.py, with the Tenders' casts, interrupts and stops."""
import sys; sys.path.insert(0,'/home/accoleon/.claude-personal/jobs/807c6d2c/tmp/sp')
from lib import *
import math,bisect,pickle
W={245855:'Spirit',245567:'Effigy',241814:'Tender'}; R=[]
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    if lv<20: continue
    r=ref(x); act,ab=r.master(); pl=r.players(); gid={a:v.get('gameID') for a,v in act.items()}
    tank=[p for p,i in pl.items() if i['role']=='tank'][0]; heal=[p for p,i in pl.items() if i['role']=='healer'][0]
    E={}
    for n,a in dict(de=("DamageTaken","Enemies"),ca=("Casts","Enemies"),dth=("Deaths","Enemies"),df=("DamageTaken","Friendlies"),cf=("Casts","Friendlies"),db=("Debuffs","Enemies"),ir=("Interrupts","Friendlies")).items():
        try: E[n]=r.events(*a,check=False)
        except Exception as ex: E[n]=[]; print(x,n,ex)
    pos=C_=defaultdict(list)
    for n in('df','cf','de','ca'):
        for e in E[n]:
            if 'x' in e:
                k=(e['sourceID'],e.get('sourceInstance') or 1) if e.get('resourceActor')==1 else (e.get('targetID'),e.get('targetInstance') or 1)
                pos[k].append((r.fs(e['timestamp']),e['x']/100,e['y']/100))
    # swings: a creature striking a player stands beside it
    for v in pos.values(): v.sort()
    T={k:[a[0] for a in v] for k,v in pos.items()}
    def at(k,t,w=2.5):
        if k not in pos: return None
        i=bisect.bisect(T[k],t); c=[pos[k][j] for j in(i-1,i) if 0<=j<len(pos[k]) and abs(pos[k][j][0]-t)<=w]
        return min(c,key=lambda a:abs(a[0]-t)) if c else None
    key=lambda e,w:(e.get(w+'ID'),e.get(w+'Instance') or 1)
    first={};last={}
    for e in E['de']:
        k=key(e,'target')
        if gid.get(k[0]) in W: t=r.fs(e['timestamp']); first.setdefault(k,t); first[k]=min(first[k],t); last[k]=max(last.get(k,0),t)
    dead={key(e,'target'):r.fs(e['timestamp']) for e in E['dth']}
    for k,f in first.items():
        if f>260: continue
        d=dead.get(k,last[k]); ser=[]
        for s in range(int(d-f)+1):
            a,b=at(k,f+s),at((tank,1),f+s); ser.append((math.hypot(a[1]-b[1],a[2]-b[2]),a[1],a[2],b[1],b[2],'log') if a and b else None)
        casts=[(r.fs(e['timestamp']),e['type'],e['abilityGameID']) for e in E['ca'] if key(e,'source')==k]
        ints=[(r.fs(e['timestamp']),pl.get(e['sourceID'],{}).get('spec'),ab.get(e['abilityGameID']),e.get('extraAbilityGameID')) for e in E['ir'] if key(e,'target')==k]
        deb=[(r.fs(e['timestamp']),e['type'],ab.get(e['abilityGameID'])) for e in E['db'] if key(e,'target')==k and e['type'] in('applydebuff','removedebuff')]
        on=[(r.fs(e['timestamp']),pl[e['sourceID']]['spec'],ab.get(e['abilityGameID'])) for e in E['cf'] if e['type']=='cast' and key(e,'target')==k and e.get('sourceID') in pl]
        R.append(dict(p=x,lv=lv,e=gid[k[0]],g=k,first=f,dead=dead.get(k),end=d,ser=ser,casts=casts,ints=ints,deb=deb,on=on,pos=[a for a in pos[k] if f-15<=a[0]<=d+1],tank=[a for a in pos[(tank,1)] if f-15<=a[0]<=d+1],heal=[a for a in pos[(heal,1)] if f-15<=a[0]<=d+1]))
    print(x,lv,len(R),{n:len(v) for n,v in E.items()})
pickle.dump(R,open('/tmp/gu/refs.pkl','wb'))
