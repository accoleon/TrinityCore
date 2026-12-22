"""The defensive plan of the logged Brewmasters: every Fortifying Brew, Niuzao, Black Ox Brew, potion with the pack on the tank, health and intake; brews per fight; swing uptime per creature; dodge by stack."""
from norm import *
def near(r,t,a=5,b=0): return [h for h in r['hits'] if t-a<=h['t']<=t+b]
def hpat(r,t):
    L=[(h['t'],h['hp']/h['mx']) for h in near(r,t,4) if h['hp']]+[(x[0],x[2]/x[3]) for x in r['ticks'] if t-4<=x[0]<=t and x[2]]; return max(L)[1] if L else None
def rep(r,name,sp=(115203,)):
    out=[]
    for t,s in r['casts'] if r['ref'] else [(t,115203) for t in r['fbc']]:
        if s in sp:
            w=near(r,t); m=[h['mx'] for h in w if h['mx']]
            out.append((round(t),len({h['key'] for h in w if h['sp']==0}),round(hpat(r,t) or -1,2),round(sum(h['net'] for h in w)/5/(m[-1] if m else 1e9),2),collections.Counter(h['src'] for h in near(r,t,3,8)).most_common(1)[0][0] if near(r,t,3,8) else '-'))
    return out
if __name__=='__main__':
    for c,n in REFS:
        r=ref(c); print(n); 
        for nm,sp in(('Fortifying Brew',115203),('Niuzao',132578)): print('  ',nm,'(s, attackers, health, intake in max hp/s over 5 s, pack)',rep(r,n,(sp,)))
        fb=[t for t,s in r['casts'] if s==115203]; print('   gaps',[round(b-a) for a,b in zip(fb,fb[1:])])
    X=[y for r in load(['dd','df','dg','dn']) for y in rep(r,'')]
    q=lambda i:[round(z,2) for z in st.quantiles([x[i] for x in X if x[i]>=0],n=4)]
    print('ours Fortifying Brew',len(X),'attackers',q(1),'health',q(2),'intake',q(3))
    # attackers against intake and seconds
    def load_(L,nm):
        T=collections.Counter(); I=collections.Counter()
        for r in L:
            H=r['hits']; i=0
            if not H: continue
            for s in range(int(H[0]['t']),int(H[-1]['t']),3):
                w=[]
                while i<len(H) and H[i]['t']<s+3: w.append(H[i]); i+=1
                if not w: continue
                k=len({h['key'] for h in w if h['sp']==0}); b='0' if k==0 else '1-2' if k<3 else '3-5' if k<6 else '6-9' if k<10 else '10+'
                T[b]+=3; I[b]+=sum(h['net'] for h in w)
        tot=sum(T.values()); print(nm,{b:(f'{100*T[b]/tot:.0f}% of time',f'{I[b]/T[b]/1e3:.0f}k/s') for b in('0','1-2','3-5','6-9','10+') if T[b]})
    for c,n in REFS: load_([ref(c)],n)
    for s in('dd','df','dg','dn','dj'): load_(load([s]),s)
    # swing uptime of a creature between its first and last swing
    def up(L,nm):
        d=collections.defaultdict(list)
        for r in L:
            k=collections.defaultdict(list)
            for h in r['hits']:
                if h['sp']==0: k[(h['src'],h['key'])].append(h['t'])
            for (s,_),v in k.items(): d[s]+=[b-a for a,b in zip(v,v[1:]) if .2<b-a<12]
        print(nm,{s:(round(st.median(v),2),f'{100*sum(x>1.5*st.median(v) for x in v)/len(v):.0f}% late',round(st.mean(v),2)) for s,v in d.items() if len(v)>150})
    for c,n in REFS: up([ref(c)],n)
    for s in('dd','df','dg'): up(load([s]),s)
