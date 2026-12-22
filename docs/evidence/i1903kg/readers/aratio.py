"""aratio.py PKL..: Arms: median base (non-critical) hit of each ability over the warrior's median swing within 6 s: median and range of the logs with an Arms warrior, ours by wave; first target hit only"""
from common import *
from lib import *
import bisect
NAMES={12294:'Mortal Strike',7384:'Overpower',260798:'Execute',1464:'Slam',1269383:'Heroic Strike',845:'Cleave',445579:"Slayer's Strike",446005:'Reap the Storm',50622:'Bladestorm',388539:'Rend',262115:'Deep Wounds',315961:'Dreadnaught',1300660:'Concussive Slam',167105:'Colossus Smash',1306624:'Perfected Guillotine'}
def tab(H):
    H.sort(); n=[(t,v) for t,s,v in H if s in(0,1)]; T=[t for t,_ in n]; D=C.defaultdict(list); last={}
    for t,s,v in H:
        if s not in NAMES or t-last.get(s,-9)<.05: continue
        last[s]=t; w=[x for _,x in n[bisect.bisect(T,t-6):bisect.bisect(T,t+6)]]
        if len(w)>=2: D[s].append(v/med(w))
    return {s:sum(v)/len(v) for s,v in D.items() if len(v)>5}
L=C.defaultdict(list)
for x in sorted(RUNS):
    try: r=ref(x); pl=r.players()
    except Exception: continue
    try:
        A={e['sourceID'] for e in r.events('Casts','Friendlies',check=False) if e['type']=='cast' and e.get('sourceID') in pl and e['abilityGameID']==12294}
        if not A: continue
        H=C.defaultdict(list)
        for e in r.events('DamageDone','Friendlies',check=False):
            if e['type']=='damage' and e.get('sourceID') in A and e['amount']>0: H[e['sourceID']].append((e['timestamp']/1000,e['abilityGameID'],(e['amount']+e.get('absorbed',0))/(2 if e.get('hitType')==2 else 1)))
    except BaseException: continue
    for h in H.values():
        for s,v in tab(h).items(): L[s].append(v)
W=[C.defaultdict(list) for _ in sys.argv[1:]]
for w,f in zip(W,sys.argv[1:]):
    a=C.defaultdict(list)
    for P in pickle.load(open(f,'rb')).values():
        for s,v in tab([(h[0],h[2] if h[2] else 1,h[3]/(2 if h[4] else 1)) for h in P['hits'] if h[1]=='Arms' and h[3]>0]).items(): a[s].append(v)
    w.update(a)
for s,n in NAMES.items():
    if L[s]: print(f"{n:22} logs {med(L[s]):.2f} ({min(L[s]):.2f}-{max(L[s]):.2f}, {len(L[s])})",*[f"| {f[:2]} {med(w[s]):.2f} x{med(w[s])/med(L[s]):.2f}" for w,f in zip(W,sys.argv[1:]) if w[s]])
