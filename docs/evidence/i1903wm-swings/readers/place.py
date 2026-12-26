"""place.py JSON...: Echoing Maul 1242887: yards from its victim to the creature that struck it and to the nearest other member as it lands; Raging Squall 1235641: hits a boss fight, the time and yards between two hits
of one fight within 6 s, members struck by two."""
import sys,json,math,collections,statistics as st
G=collections.defaultdict(list)
for f in sys.argv[1:]:
    K=json.load(open(f)); G['logs' if K['side']=='log' else 'now' if K['key'].startswith('wm') else 'before'].append(K)
def at(P,i,t,w=1.5):
    for q in (str(i),f'{i}.0',str(i).split('.')[0]):
        v=P.get(q)
        if v:
            x=min(v,key=lambda x:abs(x[0]-t)); return x[1:3] if abs(x[0]-t)<=w else None
q=lambda v,p: sorted(v)[int(p*(len(v)-1))]
for side,Ks in G.items():
    D=[];N=[];S=[];n=0;tw=0;C=collections.Counter()
    for K in Ks:
        P=K['pos']; E=P if side=='logs' else K['cpos']
        for h in K['hits']:
            if h[3]!=1242887: continue
            C[K['players'][str(h[4])][0].split('-')[1]]+=1
            m=at(P,h[4],h[0]); s=at(E,h[2],h[0])
            if m and s: D.append(math.dist(m,s))
            o=[math.dist(m,x) for p in K['players'] if int(p)!=h[4] for x in [at(P,p,h[0])] if m and x]
            if o: N.append(min(o))
        v=[h for h in K['hits'] if h[3]==1235641]; n+=len(v)
        for i,a in enumerate(v):
            for b in v[i+1:]:
                if b[0]-a[0]<=6:
                    x,y=at(P,a[4],a[0]),at(P,b[4],b[0]); S.append((K['key'],round(b[0]-a[0],2),a[4]==b[4],round(math.dist(x,y),1) if x and y else None)); tw+=a[4]==b[4]
    if not C and not n: continue
    print(side,len(Ks),'keys; Echoing Maul',sum(C.values()),dict(C)); 
    for nm,v in (('to its caster',D),('to the nearest member',N)):
        if v: print(f'   yards {nm}: n {len(v)} p10 {q(v,.1):.0f} median {st.median(v):.0f} p90 {q(v,.9):.0f} max {max(v):.0f}')
    print('   Raging Squall hits',n,'pairs within 6 s [key, seconds apart, same member, yards]',S)
