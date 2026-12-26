"""trigger.py FILE.sqlite...: what the wearer did in the 0.35 s before a strike of the two item procs: whether a blow of its own (another ability, periodic ones among them) landed on one of
the struck creatures then, and which cast stands before a strike at new creatures without one. Logs beside ours, up to The Hoardmonger. A strike's own time counts, both at the same moment among them."""
from dives import *
from lows import nm
PROC=(1310088,1310209)
def row(n,L):
    tot=C.Counter();none=C.Counter();by=C.Counter();new=C.Counter()
    for K in L:
        own=C.defaultdict(list);cs=C.defaultdict(list);seen={};last={};P=C.defaultdict(list)
        for x in sorted([(x[0],x[2]) for x in K['taken']+K['dealt']],key=lambda x:x[0]): seen.setdefault(x[1],x[0])
        for x in K['dealt']:
            if x[4] not in PROC: own[x[1]].append((x[0],x[2]))
            else: P[x[1],x[4]].append(x)
        for x in K.get('casts',()): cs[x[1]].append((x[0],x[2]))
        for e in K.get('ev',()):
            if e[2]=='rotation' and e[3]=='cast' and e[4].get('spell') and str(e[4]['spell']).split()[0].isdigit(): cs[e[1]].append((e[0],int(str(e[4]['spell']).split()[0])))
            if e[2]=='pull' and e[4].get('result')=='draw' and str(e[4].get('spell','')).isdigit(): cs[e[1]].append((e[0],int(e[4]['spell'])))
        for x in sorted((x for x in K['dealt'] if x[4] in PROC and x[0]<=K['end']),key=lambda x:x[0]):
            t,g,u,_,s,_=x
            if t-last.get((g,s),-9)<.06: continue
            last[g,s]=t;tot[s]+=1;struck={y[2] for y in P[g,s] if t-.01<=y[0]<=t+.06}
            if not any(t-.35<=o<=t+.06 and v in struck for o,v in own[g]):
                none[s]+=1;c=[y for y in cs[g] if t-.6<=y[0]<=t+.1];q=all(seen[v]>=t-.02 for v in struck);new[s]+=q
                if q: by[nm(K,c[-1][1]) if c else 'no cast']+=1
    print(f"{n}: "+'; '.join(f"{nm(L[0],s)} {tot[s]} strikes, {none[s]} without a blow of the wearer at one of the struck ({none[s]/max(1,tot[s]):.1%}), {new[s]} of these at new creatures only" for s in PROC)+' | before those at new ones only the wearer cast: '+', '.join(f'{k} {v}' for k,v in by.most_common(9)))
A=[log(r) for r in RUNS if r not in('22759760','27702609')];row('logs, all',A)
for f in sys.argv[1:]: row(pathlib.Path(f).stem,keys(f))
