"""The logged keys: share of member seconds beyond 40 yd from the healer by place of the healer, the deaths and how far off the healer was, and the
healer's casts in the seconds round its arrival in a shelter. usage: uv run --with click python3 logplaces.py RUN..."""
import sys,math,os,collections as C,statistics as S,importlib.machinery,importlib.util
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare',os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../i1903qt-shelter/readers')]
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); M=importlib.util.module_from_spec(s); sys.modules['mc']=M; l.exec_module(M)
from windlib import patch
cache=M.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
def place(p):
    x,y=p
    return 'ridge and wind' if x>4395 and y<-5280 else 'snow field' if y<-5250 else 'last boss' if x>4395 else 'opening to the first boss'
N=C.Counter(); dead=[]; arr=C.Counter(); arrn=0; swap=lambda q:(q[2],-q[1])
for run in sys.argv[1:]:
    try: R=M.resolve_ref(run,cache); pl=R.players(); H=R.by_role('healer')[0]; R.positions(); casts=R.events('Casts','Friendlies',check=False); act,ab=R.master(); deb=R.events('Debuffs','Friendlies',check=False); taken=R.events('DamageTaken','Friendlies',check=False)
    except Exception as x: print(run,'left out:',repr(x)[:90]); continue
    fight=set()
    for e in taken:
        if e.get('targetID') in pl and (act.get(e.get('sourceID')) or {}).get('type')=='NPC':
            t=int(R.fs(e['timestamp'])); fight.update(range(t-2,t+3))
    for t in fight:
        h=R.near(f'{H}.0',t,1.5)
        if not h or h[4]<=0: continue
        for g in pl:
            m=R.near(f'{g}.0',t,1.5) if g!=H else None
            if m and m[4]>0: d=math.dist(m[1:3],h[1:3]); w=place(swap(h)); N[w]+=1; N[w,1]+=40<d<200
    try: D=R.events('Deaths','Friendlies',check=False)
    except Exception as x: D=[]; print(run,'no death events:',repr(x)[:80])
    for e in D:
        g=e.get('targetID'); t=R.fs(e['timestamp'])
        if g in pl and g!=H:
            m,h=R.near(f'{g}.0',t-1,3),R.near(f'{H}.0',t-1,3); dead.append((run,round(t),pl[g]['spec'],round(math.dist(m[1:3],h[1:3])) if m and h else None))
    winds=[]
    for t in sorted(R.fs(e['timestamp']) for e in deb if e.get('abilityGameID') in(1252825,1233904) and e['type']=='applydebuff'):
        if not winds or t-winds[-1]>25: winds.append(t)
    done=[(R.fs(e['timestamp'])) for e in casts if e['type']=='cast' and e.get('sourceID')==H]
    for w in winds:
        a=next((s/2 for s in range(-30,24) if (q:=R.near(f'{H}.0',w+s/2,1.0)) and patch(swap(q)) is not None),None)
        if a is None: continue
        arrn+=1
        for t in done:
            if -10<=t-w-a<=5: arr[math.floor(t-w-a)]+=1
for w in [k for k in N if isinstance(k,str)]: print('%-26s %6d member seconds, beyond 40 yd %.2f%%'%(w,N[w],100*N[w,1]/N[w]))
print('deaths',len(dead),'beyond 40 yd from the healer',sum(1 for d in dead if d[3] and 40<d[3]<200),'unknown',sum(d[3] is None for d in dead)); print(*[' '.join(map(str,d)) for d in dead if d[3] and d[3]>40],sep='\n')
print('healer arrivals in a shelter',arrn,', casts a second by the second round the arrival',{k:round(arr[k]/max(1,arrn),2) for k in range(-10,6)})
