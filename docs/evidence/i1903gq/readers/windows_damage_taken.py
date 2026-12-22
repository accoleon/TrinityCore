"""heavy windows: shields from DamageTaken.absorbed (covered in every log), the barrier from the hit's own aura list; ours from the hit's absorbs field."""
from a3 import *
ABS=set(); NM={}
for k in KS:
    d=load(k); NM.update(d['names']); ABS|={e['abilityGameID'] for e in d['buffs']}|{e['abilityGameID'] for e in d['abs']}
ABS-={115069}
def ref_rows(k):
    r=ref(KS[k]); d=load(k); uses=[t for t,s,a in d['casts'] if a==1291894]; T=collections.defaultdict(list)
    for e in d['taken']: T[e['targetID']].append(e)
    for w in windows(r):
        g,t=w[0],w[1]
        if len(alive(r,t))<7: continue
        ev=[e for e in T[g] if t<=e['t']<t+3]; mx=max(e.get('maxHitPoints') or 1 for e in ev)
        s=collections.Counter(); up=False
        for e in ev:
            a=e.get('absorbed') or 0; b={int(x) for x in (e.get('buffs') or '').split('.') if x}&ABS
            up|=1307578 in b
            if a: s[tuple(sorted(b)) or ('none',)]+=a
        yield dict(k=k,spec=r.role[g],t=t,up=up,abs=sum(s.values()),mx=mx,s=s,since=min((t-u for u in uses if u<=t+3),default=999),nm=len(alive(r,t)))
def our_rows(n):
    r=ours(n); uses=[e[0] for e in r.d['ev'] if e[2]=='trinket/used' and e[5]['spell']==1291894 and e[5]['result']==0]
    for w in windows(r):
        g,t=w[0],w[1]
        if len(alive(r,t))<7: continue
        s=collections.Counter(); mx=1; a=0
        for e in r.d['ev']:
            if e[2]=='damage/taken' and e[1]==g and t<=e[0]<t+3:
                a+=e[5]['absorbed']; mx=max(mx,e[5]['max_hp'])
                for x,b in re.findall(r'(\d+):(\d+)',e[5].get('absorbs') or ''): s[int(x)]+=int(b)
        yield dict(k=n,spec=r.role[g],t=t,up=s[1307578]>0,abs=a,mx=mx,s=s,since=min((t-u for u in uses if u<=t+3),default=999),nm=len(alive(r,t)))
def sh(lab,R):
    if not R: return
    u=[x for x in R if x['up']]; v=[x for x in R if not x['up']]; m=lambda q:st.mean([x['abs']/x['mx'] for x in q] or [0])
    print(f"{lab:14s} n {len(R):3d} shields {m(R):.2f} max hp | barrier on the member {len(u)/len(R):.0%}: {m(u):.2f} there, {m(v):.2f} without | window begins within 22 s of a use {sum(x['since']<=20 for x in R)/len(R):.0%}")
if __name__=='__main__':
    A={k:list(ref_rows(k)) for k in KS}; O={n:list(our_rows(n)) for n in P24+P20}
    for k in KS: sh(f'log +{k}',A[k])
    a=A[25]+A[24]+A[23]; b=sum(A.values(),[]); o=sum((O[n] for n in P24),[]); p=sum((O[n] for n in P20),[])
    sh('logs 23-25',a); sh('logs 21-25',b); sh('ours +24',o); sh('ours +20',p)
    for sp in sorted({x['spec'] for x in b}): sh('L '+sp[:12],[x for x in b if x['spec']==sp])
    for sp in sorted({x['spec'] for x in o}): sh('O '+sp,[x for x in o if x['spec']==sp])
    for lab,R in (('logs 21-25',b),):
        for up in (1,0):
            c=collections.Counter()
            for x in R:
                if x['up']==bool(up): c.update(x['s'])
            print(lab,'barrier up' if up else 'no barrier',[('+'.join(str(NM.get(i,i)) for i in k),round(v/1e3)) for k,v in c.most_common(12)])
