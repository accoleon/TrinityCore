"""sd.py PKL..: Arms: Sudden Death 52437 gains (apply, stack, refresh) and Executes a minute of fighting (gaps between casts under 5 s), Bladestorms a minute, Executioner stacks at an Execute, and for Unhinged Mortal Strikes (within 4.5 s of a Bladestorm) the share on the target of the last single-target cast: every log, ours"""
from common import *
from lib import *
SD=52437; EXN=445584; BS={227847,446035}; EX={260798}; ST={12294,7384,163201,281000,1464}
def show(name,casts,auras,hits):
    T=sorted(t for t,_,_ in casts); f=sum(min(b-a,5) for a,b in zip(T,T[1:]) if b-a<5)/60
    if f<1: return None
    g=[t for t,s,w in auras if s==SD and w!='remove']; b=[t for t,s,_ in casts if s in BS]; b=[t for i,t in enumerate(b) if not i or t-b[i-1]>1]
    ex=len({round(t,1) for t,s,_ in hits if s in EX})
    ts=sorted((t,x) for t,s,x in casts if s in ST); k=n=0
    for u in b:
        l=[x for t,x in ts if t<u]
        l=l[-1] if l else None
        for t,s,x in hits:
            if s==12294 and 0<t-u<3.3 and l is not None and any(y==l for v,_,y in hits if abs(v-t)<.8): n+=1; k+=x==l
    return (len(g)/f,ex/f,len(b)/f,k/n if n else None,n)
Z=[]
for x in sorted(RUNS):
    try: r=ref(x); pl=r.players()
    except Exception: continue
    ca=C.defaultdict(list); au=C.defaultdict(list); hi=C.defaultdict(list)
    try:
        for e in r.events('Casts','Friendlies',check=False):
            if e['type']=='cast' and e.get('sourceID') in pl: ca[e['sourceID']].append((e['timestamp']/1000,e['abilityGameID'],(e.get('targetID'),e.get('targetInstance'))))
        A=[p for p,c in ca.items() if any(s==12294 for _,s,_ in c)]
        if not A: continue
        for e in r.events('Buffs','Friendlies',check=False):
            if e.get('abilityGameID')==SD and e.get('targetID') in A: au[e['targetID']].append((e['timestamp']/1000,SD,'remove' if e['type'].startswith('remove') else 'gain'))
        for e in r.events('DamageDone','Friendlies',check=False):
            if e['type']=='damage' and e.get('sourceID') in A and not e.get('tick'): hi[e['sourceID']].append((e['timestamp']/1000,e['abilityGameID'],(e.get('targetID'),e.get('targetInstance'))))
    except BaseException as q: print(x,'skipped',type(q).__name__,flush=True); continue
    for p in A:
        o=show(x,ca[p],au[p],hi[p])
        if o: Z.append(o); print(x,RUNS[x],[round(v,2) if v is not None else None for v in o],flush=True)
print('logs, median: gains, Executes, Bladestorms a minute, Unhinged share',[round(med([z[i] for z in Z if z[i] is not None]),2) for i in range(4)])
for f in sys.argv[1:]:
    Y=[]
    for P in pickle.load(open(f,'rb')).values():
        o=show('',[(c[0],c[2],c[3]) for c in P['casts'] if c[1]=='Arms' and c[0]<90],[(t,s,w) for t,m,s,w,*_ in P['auras'] if m=='Arms' and t<90],[(h[0],h[2],h[5]) for h in P['hits'] if h[1]=='Arms' and h[0]<90])
        if o: Y.append(o)
    print(f,[round(med([z[i] for z in Y if z[i] is not None]),2) for i in range(4)])
