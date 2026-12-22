"""Insatiable Hunger's stacks at each Feast's first tick (read from the member's maximum health: 15 percent a stack, 5 at most), and
replayed under dispel policies on the logged Effigy casts. A finished cast puts one stack on every living member and restarts the 25 s;
a dispel takes every stack of its bearer; each dispeller has an 8 s cooldown and acts REACT ms after it could. `hold`: the Feral waits
until the need is 15 s old (the rule before the change: checks the model against the log). `share`: a need the healer cannot answer now
goes to the Feral at once. `stacks`: `share`, the bearer with the most stacks first."""
import sqlite3,json,collections,pickle
S=pickle.load(open('state.pkl','rb')); REACT=700; CD=8000
def stacks(m1):
    if m1 is None: return None
    b=min([(abs(m1-(1-.15*n)),n,1) for n in range(6)]+[(abs(m1-.909*(1-.15*n)),n,0) for n in range(6)])
    return (b[1],bool(b[2])) if b[0]<.015 else ((0,True) if m1>1.015 else None)
def load(d):
    c=sqlite3.connect(f'{d}.sqlite'); par={(x['run'],x['party']) for x in S if x['set']==d}; q=f"run_id in ({','.join(map(str,{r for r,p in par}))})"
    who={}; C=collections.defaultdict(list)
    for r,t,ty,p in c.execute(f"select run_id,t,type,payload from event where {q} and feature='timeline' and type in('enemy_cast_begin','enemy_cast') and payload like '%:1238801,%' order by t"):
        p=json.loads(p); k=(r,p['instance_id'],p['caster_guid'])
        if ty=='enemy_cast_begin': who[k]=(p.get('nearest') or '')[-2:]
        elif k in who and (r,who[k]) in par: C[(r,who[k])].append(t)
    dead=collections.defaultdict(list)
    for r,g,t in c.execute(f"select run_id,b.name,t from event e join bot b using(guid) where {q} and feature='damage' and type='taken' and payload like '%\"killed\":true%'"): dead[(r,g)].append(t)
    names={g:n for g,n in c.execute("select guid,name from bot")}
    return C,dead,names
GONE=60000
def sim(casts,ms,pol,healer,feral,dead,at):
    """{(t0,member): stacks} at the times in \a at"""
    isdead=lambda who,t: any(x<=t<=x+GONE for x in dead.get(who,[]))
    A={}; free={healer:0,feral:0}; n=collections.Counter(); out={}
    if not casts: return {(t,m):0 for t,m in at},n
    ev=sorted(casts); i=0; q=sorted(at); j=0; t=min(ev[0],q[0][0]) if q else ev[0]; end=max(q[-1][0],ev[0])
    while t<=end+200:
        while i<len(ev) and ev[i]<=t:
            for m in ms:
                if not isdead(m,t):
                    a=A.get(m) or [0,ev[i],0]; A[m]=[min(5,a[0]+1),a[1],ev[i]+25000]
            i+=1
        for m in list(A):
            if A[m][2]<=t or isdead(m,t): del A[m]
        while j<len(q) and q[j][0]<=t: out[q[j]]=A[q[j][1]][0] if q[j][1] in A else 0; j+=1
        L=[m for m in A if A[m][1]+REACT<=t]
        order=sorted(L,key=lambda m:((-A[m][0] if pol=='stacks' and A[m][0]>1 else 0),A[m][1])); taken=None
        if order and free[healer]<=t and not isdead(healer,t): taken=order[0]; del A[taken]; free[healer]=t+CD; n['healer']+=1
        if free[feral]<=t and not isdead(feral,t):
            for m in order:
                if m!=taken and (pol!='hold' or t-A[m][1]>=15000): del A[m]; free[feral]=t+CD; n['feral']+=1; break
        t+=200
    return out,n
def replay(pols=('hold','share','stacks')):
    R=[]
    for d in('dd','df','dn'):
        C,dead,names=load(d); T=collections.defaultdict(set)
        for z in S:
            if z['set']==d: T[(z['run'],z['party'])].add((z['t0'],names[z['g']]))
        for k,at in T.items():
            ms=sorted({n for n in names.values() if n[-2:]==k[1]}); H=[n for n in ms if n.startswith('Kuk')][0]; F=[n for n in ms if n.startswith('Tuf')][0]
            dd={n:v for (rr,n),v in dead.items() if rr==k[0]}; r={p:sim(C.get(k,[]),ms,p,H,F,dd,at) for p in pols}
            for z in S:
                if z['set']==d and (z['run'],z['party'])==k: R.append((z,{p:r[p][0].get((z['t0'],names[z['g']]),0) for p in pols},{p:r[p][1] for p in pols}))
    return R
if __name__=='__main__':
    R=replay()
    for d in('dd','df','dn'):
        L=[(z,s) for z,s,_ in R if z['set']==d and stacks(z['m1'])]
        f=lambda v:(lambda c:f"1: {c[1]:3} 2: {c[2]:3} 3+: {sum(x for k,x in c.items() if k>2):3} cursed {100*(1-c[0]/len(v)):.1f}%")(collections.Counter(v))
        print(d,'n',len(L)); print('  logged ',f([stacks(z['m1'])[0] for z,_ in L]))
        seen={}
        for z,_,n in R:
            if z['set']==d: seen[(z['run'],z['party'])]=n
        for p in('hold','share','stacks'): print(f'  {p:7}',f([s[p] for _,s in L]),dict(sum((n[p] for n in seen.values()),collections.Counter())))
