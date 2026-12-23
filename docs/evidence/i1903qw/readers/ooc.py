"""ooc.py PICKLES [LV]: every second out of combat of a whole key (walk or wait, not recover), by what held the tank then, from its own rows.
wind = the Harsh Winter blows; wind_first = calm, held in the shelter since the next place is not reached before the wind; the others by row."""
import sys,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj,keys
LV=int(sys.argv[2]) if len(sys.argv)>2 else 20
T=C.defaultdict(lambda:C.defaultdict(float)); ST=[]
for P in mj.load(sys.argv[1]):
    if P['lv']!=LV: continue
    o=keys.build(P); cls=o['cls']; mem=P['mem']; tk=next(g for g in mem if mj.role(mem[g])=='tank'); n=len(cls); lab=[set() for _ in range(n)]
    def put(a,b,l):
        for i in range(max(0,int(a)),min(n,int(b)+1)): lab[i].add(l)
    op={}; ps=None; hold=None; pw=None; pp=None
    for e in P['ev']:
        d=e[4]; t=e[0]
        if e[2]=='shelter' and 'ms_until_calm' in d and d.get('phase')=='wind': put(t,t+d['ms_until_calm']/1000,'wind')
        if e[1]==tk and e[2]=='shelter' and e[3]=='leave':
            if d.get('result')=='hold': hold=hold or (t,d.get('why'))
            elif hold: put(hold[0],t,'shelter_'+str(hold[1])); hold=None
        if e[2]=='shelter' and d.get('phase')=='wind' and hold: put(hold[0],t,'shelter_'+str(hold[1])); hold=None
        if e[1]==tk and e[2]=='pull' and e[3]=='patrol_wait':
            if d.get('result')=='begin': pw=t
            elif pw: put(pw,t,'patrol'); pw=None
        if e[1]==tk and e[2]=='pull' and e[3]=='patrol_pass':
            if d.get('result')=='holds': pp=t
            elif pp: put(pp,t,'patrol'); pp=None
        if e[2]=='controller' and d.get('kind')=='passage' and d.get('state')=='issued' and ps is None: ps=t
        if e[2]=='passage' and e[3]=='result' and ps: put(ps,t,'passage'); ps=None
        if e[1]==tk and e[2]=='controller' and e[3]=='order' and d.get('kind')=='prep' and d.get('step')=='hold' and d.get('state') in('landed','cancelled','missed','expired','failed') and d['age_ms']>1000: put(t-d['age_ms']/1000,t-1,'party_'+d['detail'])
        if e[2] in('gate','boon') and e[3] in('errand','pick','use'): put(t-1,t+2,'gate')
    i=0
    while i<n:
        if cls[i] not in('walk','wait'): i+=1; continue
        j=i
        while j<n and cls[j] in('walk','wait'): j+=1
        k=C.Counter()
        for s in range(i,j):
            l=lab[s]; w=cls[s]
            r=('wind' if 'wind' in l else next((x for x in l if x.startswith('shelter_')),None) or ('passage' if 'passage' in l else 'patrol' if 'patrol' in l else next((x for x in l if x.startswith('party_')),None) or ('gate' if 'gate' in l else 'other')))
            k[w,r]+=1; T[r][P['s'],w]+=1
        ST.append((P['s'],i,j-i,dict(k))); i=j
S=sorted({s for r in T.values() for s,_ in r})
print('cause | '+' | '.join(f'{s} wait+walk' for s in S)+' | mean wait, walk')
for r,v in sorted(T.items(),key=lambda x:-sum(q for (s,w),q in x[1].items() if w=='wait')): print(r,'|',' | '.join(f"{v[s,'wait']:.0f}+{v[s,'walk']:.0f}" for s in S),'|',f"{sum(v[s,'wait'] for s in S)/len(S):.0f}, {sum(v[s,'walk'] for s in S)/len(S):.0f}")
print()
for x in ST:
    if x[2]>4: print(x[0],x[1],x[2],{' '.join(k):v for k,v in x[3].items()})
