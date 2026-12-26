"""logwinds.py LIBDIR RUN..: the logged parties at each wind of the ridge: shelter, the second each member is in it (0: the wind starts), seconds outside, healer to tank per second, creatures fought, heals under the wind"""
import sys,collections as C,os
sys.path[:0]=[sys.argv[1],os.path.dirname(__file__)]
from lib import mc
from windlib import *
W=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); tot=C.Counter()
for run in sys.argv[2:]:
    r=mc.resolve_ref(run,W); pl=r.players(); pos=C.defaultdict(dict); hits=C.defaultdict(set); heal=[]
    names={}
    for dt in('DamageDone','DamageTaken','Casts','Healing'):
        try: ev=r.events(dt,'Friendlies',check=False,resources=True)
        except TypeError: ev=r.events(dt,'Friendlies',check=False)
        for e in ev:
            t=r.fs(e['timestamp'])
            if dt=='DamageDone' and e.get('sourceID') in pl: hits[int(t)].add((e.get('targetID'),e.get('targetInstance',0)))
            if dt=='Healing' and e.get('sourceID') in pl: heal.append((t,e['sourceID'],e.get('targetID'),e['abilityGameID'],e.get('amount',0)))
            if 'x' in e:
                a=e['sourceID'] if e.get('resourceActor')==1 else e['targetID']
                if a in pl: pos[a][round(t)]=(e['y']/100,-e['x']/100)
    S=sorted(r.fs(e['timestamp']) for e in r.events('Debuffs','Friendlies',check=False) if e.get('abilityGameID') in(1252825,1233904) and e['type']=='applydebuff')
    winds=[]
    for t in S:
        if not winds or t-winds[-1]>25: winds.append(t)
    role={a:p['spec'].split('-')[1] for a,p in pl.items()}
    T=next(a for a in pl if role[a] in('Blood','Guardian','Protection','Brewmaster')); H=next(a for a in pl if pl[a]['role']=='healer')
    print('==',run,'winds',[round(w) for w in winds])
    for w in winds:
        P={a:{s-round(w):p for s,p in pos[a].items() if -25<=s-w<=14} for a in pl}
        D,far,bef,wh=cycle(P,T,H,run); tot['winds']+=1; tot['far']+=far; tot['winds far']+=far>0; tot['known s']+=sum(d is not None for s,d in D if s>=0)
        n=len(set().union(*[hits[int(w)+k] for k in range(0,12)]))
        same=wh[T][0] is not None and wh[H][0] is not None and PATCH[wh[T][0]][4]==PATCH[wh[H][0]][4]; tot['same']+=same; tot['both known']+=wh[T][0] is not None and wh[H][0] is not None
        hl=C.Counter()
        for t,s,g,a,am in heal:
            if w<=t<=w+11.2 and am: hl[(role.get(s,'?'),role.get(g,'?'))]+=am
        print(f'  {w:.0f}',' '.join(f'{role[a]}:{wh[a][0]}@{wh[a][1]}/out{wh[a][2]}' for a in sorted(pl,key=lambda a:(a!=T,a!=H))),'| creatures',n,'| far s under wind',far,'before',bef,'| yd',' '.join('-' if d is None else str(round(d)) for s,d in D))
        print('       heals M',{f'{a}>{b}':round(v/1e6,2) for (a,b),v in hl.most_common(5)})
print(dict(tot))
